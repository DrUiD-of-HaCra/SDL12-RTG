/* SDL12-RTG, LGPL-2.1-or-later. Classic Intuition pointer confinement. */
#include "SDL_cgxwm_c.h"
#include "../../events/SDL_events_c.h"
#include <devices/input.h>
#include <devices/inputevent.h>
#include <exec/memory.h>

struct GrabMotion
{
    struct GrabMotion *next;
    struct InputEvent event;
    struct IEPointerPixel pixel;
};

struct CGX_Grab
{
    struct Window *window;
    struct ExecBase *exec;
    struct MsgPort *port;
    struct IOStdReq *request;
    struct Interrupt handler;
    struct GrabMotion first;
    volatile int relative;
    volatile int dx, dy;
    int last_x, last_y, have_position;
};

// Keep absolute tablet coordinates separate from the confined Intuition pointer.
static void collect_motion( struct CGX_Grab *grab, int relative, int x, int y )
{
    if ( relative )
    {
        grab->dx += x;
        grab->dy += y;
    }
    else
    {
        if ( grab->have_position )
        {
            grab->dx += x - grab->last_x;
            grab->dy += y - grab->last_y;
        }
        grab->last_x = x;
        grab->last_y = y;
        grab->have_position = 1;
    }
}

// Keep a screen coordinate within the inclusive client bounds.
static int bounded( int value, int low, int high )
{
    return value < low ? low : (value > high ? high : value);
}

// Map a tablet axis to screen pixels without calling the client runtime.
static int tablet_pixel( ULONG position, ULONG range, int extent )
{
    while ( range > 65535 )
    {
        position >>= 1;
        range >>= 1;
    }
    return position * (extent - 1) / range;
}

// Insert a pixel movement before its button or the rest of the input chain.
static void insert_motion( struct CGX_Grab *grab, struct GrabMotion **slot,
                           struct InputEvent **link, int x, int y )
{
    struct ExecBase *SysBase = grab->exec;
    struct GrabMotion *motion = *slot;
    if ( !motion )
    {
        return;
    }
    motion->pixel.iepp_Screen = grab->window->WScreen;
    motion->pixel.iepp_Position.X = x;
    motion->pixel.iepp_Position.Y = y;
    motion->event = **link;
    motion->event.ie_Class = IECLASS_NEWPOINTERPOS;
    motion->event.ie_SubClass = IESUBCLASS_PIXEL;
    motion->event.ie_Code = IECODE_NOBUTTON;
    motion->event.ie_Qualifier &= ~IEQUALIFIER_RELATIVEMOUSE;
    motion->event.ie_EventAddress = &motion->pixel;
    motion->event.ie_NextEvent = *link;
    *link = &motion->event;
    if ( !motion->next && motion->event.ie_NextEvent->ie_NextEvent )
    {
        motion->next = AllocMem( sizeof( *motion ), MEMF_PUBLIC | MEMF_CLEAR );
    }
    *slot = motion->next;
}

// Filter before Intuition processes clicks, including while SDL is between pumps.
static struct InputEvent *grab_events( register struct InputEvent *events __asm("a0"),
                                       register struct CGX_Grab *grab __asm("a1") )
{
    struct Window *window = grab->window;
    if ( !events || !(window->Flags & WFLG_WINDOWACTIVE) )
    {
        return events;
    }
    struct Screen *screen = window->WScreen;
    int left = window->LeftEdge + window->BorderLeft;
    int top = window->TopEdge + window->BorderTop;
    int right = window->LeftEdge + window->Width - window->BorderRight - 1;
    int bottom = window->TopEdge + window->Height - window->BorderBottom - 1;
    int x = screen->MouseX;
    int y = screen->MouseY;
    struct GrabMotion *slot = &grab->first;
    struct InputEvent *head = events;
    struct InputEvent **link = &head;
    while ( *link )
    {
        struct InputEvent *event = *link;
        int nx = x;
        int ny = y;
        int relative = event->ie_Qualifier & IEQUALIFIER_RELATIVEMOUSE;
        if ( event->ie_Class == IECLASS_RAWMOUSE || event->ie_Class == IECLASS_POINTERPOS ||
             (event->ie_Class == IECLASS_NEWPOINTERPOS && event->ie_SubClass == IESUBCLASS_COMPATIBLE) )
        {
            if ( grab->relative )
            {
                collect_motion( grab, relative, event->ie_X, event->ie_Y );
            }
            else
            {
                nx = (relative ? x : 0) + event->ie_X;
                ny = (relative ? y : 0) + event->ie_Y;
            }
            event->ie_X = 0;
            event->ie_Y = 0;
            event->ie_Qualifier |= IEQUALIFIER_RELATIVEMOUSE;
        }
        else if ( event->ie_Class == IECLASS_NEWPOINTERPOS && event->ie_EventAddress )
        {
            if ( event->ie_SubClass == IESUBCLASS_PIXEL )
            {
                struct IEPointerPixel *pixel = event->ie_EventAddress;
                if ( grab->relative )
                {
                    collect_motion( grab, relative, pixel->iepp_Position.X, pixel->iepp_Position.Y );
                }
                else
                {
                    x = (relative ? x : 0) + pixel->iepp_Position.X;
                    y = (relative ? y : 0) + pixel->iepp_Position.Y;
                }
                x = bounded( x, left, right );
                y = bounded( y, top, bottom );
                pixel->iepp_Screen = screen;
                pixel->iepp_Position.X = x;
                pixel->iepp_Position.Y = y;
                event->ie_Qualifier &= ~IEQUALIFIER_RELATIVEMOUSE;
                link = &event->ie_NextEvent;
                continue;
            }
            else if ( event->ie_SubClass == IESUBCLASS_TABLET )
            {
                struct IEPointerTablet *tablet = event->ie_EventAddress;
                if ( tablet->iept_Range.X && tablet->iept_Range.Y )
                {
                    nx = (ULONG)tablet->iept_Value.X * (screen->Width - 1) / tablet->iept_Range.X;
                    ny = (ULONG)tablet->iept_Value.Y * (screen->Height - 1) / tablet->iept_Range.Y;
                }
            }
            else if ( event->ie_SubClass == IESUBCLASS_NEWTABLET )
            {
                struct IENewTablet *tablet = event->ie_EventAddress;
                if ( tablet->ient_RangeX && tablet->ient_RangeY )
                {
                    nx = tablet_pixel( tablet->ient_TabletX, tablet->ient_RangeX, screen->Width );
                    ny = tablet_pixel( tablet->ient_TabletY, tablet->ient_RangeY, screen->Height );
                }
            }
            if ( grab->relative )
            {
                collect_motion( grab, 0, nx, ny );
                nx = x;
                ny = y;
            }
            event->ie_Class = IECLASS_RAWMOUSE;
            event->ie_X = 0;
            event->ie_Y = 0;
            event->ie_Qualifier |= IEQUALIFIER_RELATIVEMOUSE;
        }
        nx = bounded( nx, left, right );
        ny = bounded( ny, top, bottom );
        if ( nx != x || ny != y )
        {
            insert_motion( grab, &slot, link, nx, ny );
            x = nx;
            y = ny;
        }
        link = &event->ie_NextEvent;
    }
    return head;
}

// Reset pending input on focus loss or a change of cursor visibility.
void CGX_ResetMotion( _THIS )
{
    struct CGX_Grab *grab = this->hidden->grab;
    if ( grab )
    {
        int relative = SDL_ShowCursor( SDL_QUERY ) == SDL_DISABLE;
        Forbid( );
        grab->relative = relative;
        grab->dx = 0;
        grab->dy = 0;
        grab->have_position = 0;
        Permit( );
    }
}

// Suppress the native pointer's absolute IDCMP position during a hidden grab.
int CGX_RelativeMouse( _THIS )
{
    return this->hidden->grab && this->hidden->grab->relative;
}

// Take one snapshot from the input.device task and post it from SDL's own task.
void CGX_PumpMotion( _THIS )
{
    struct CGX_Grab *grab = this->hidden->grab;
    if ( !grab || !grab->relative )
    {
        return;
    }
    Forbid( );
    int dx = grab->dx;
    int dy = grab->dy;
    grab->dx = 0;
    grab->dy = 0;
    Permit( );
    while ( dx || dy )
    {
        int x = bounded( dx, -32768, 32767 );
        int y = bounded( dy, -32768, 32767 );
        SDL_PrivateMouseMotion( 0, 1, x, y );
        dx -= x;
        dy -= y;
    }
}

// Release input.device resources once the handler is off its input chain.
static void free_grab( struct CGX_Grab *grab )
{
    struct GrabMotion *motion = grab->first.next;
    while ( motion )
    {
        struct GrabMotion *next = motion->next;
        FreeMem( motion, sizeof( *motion ) );
        motion = next;
    }
    if ( grab->request )
    {
        if ( grab->request->io_Device )
        {
            CloseDevice( (struct IORequest *)grab->request );
        }
        DeleteIORequest( (struct IORequest *)grab->request );
    }
    if ( grab->port )
    {
        DeleteMsgPort( grab->port );
    }
    FreeMem( grab, sizeof( *grab ) );
}

// Install or remove the pointer handler for this client's window.
SDL_GrabMode CGX_GrabInput( _THIS, SDL_GrabMode mode )
{
    struct CGX_Grab *grab = this->hidden->grab;
    if ( mode == SDL_GRAB_OFF )
    {
        if ( grab )
        {
            grab->request->io_Command = IND_REMHANDLER;
            grab->request->io_Data = &grab->handler;
            DoIO( (struct IORequest *)grab->request );
            this->hidden->grab = NULL;
            free_grab( grab );
        }
        return SDL_GRAB_OFF;
    }
    if ( !SDL_Window || grab )
    {
        return grab ? mode : SDL_GRAB_OFF;
    }
    grab = AllocMem( sizeof( *grab ), MEMF_PUBLIC | MEMF_CLEAR );
    if ( grab )
    {
        grab->window = SDL_Window;
        grab->relative = SDL_ShowCursor( SDL_QUERY ) == SDL_DISABLE;
        grab->exec = SysBase;
        grab->port = CreateMsgPort( );
        if ( grab->port )
        {
            grab->request = CreateIORequest( grab->port, sizeof( *grab->request ) );
        }
        if ( grab->request && OpenDevice( "input.device", 0, (struct IORequest *)grab->request, 0 ) != 0 )
        {
            grab->request->io_Device = NULL;
        }
        if ( grab->request && grab->request->io_Device )
        {
            grab->handler.is_Node.ln_Type = NT_INTERRUPT;
            grab->handler.is_Node.ln_Pri = 51;
            grab->handler.is_Node.ln_Name = "SDL CGX input grab";
            grab->handler.is_Code = (void (*)(void))grab_events;
            grab->handler.is_Data = grab;
            grab->request->io_Command = IND_ADDHANDLER;
            grab->request->io_Data = &grab->handler;
            if ( DoIO( (struct IORequest *)grab->request ) == 0 )
            {
                struct InputEvent wake = { 0 };
                grab->request->io_Command = IND_WRITEEVENT;
                grab->request->io_Data = &wake;
                grab->request->io_Length = sizeof( wake );
                DoIO( (struct IORequest *)grab->request );
                this->hidden->grab = grab;
                return mode;
            }
        }
        free_grab( grab );
    }
    SDL_SetError( "Could not install CGX input grab" );
    return SDL_GRAB_OFF;
}
