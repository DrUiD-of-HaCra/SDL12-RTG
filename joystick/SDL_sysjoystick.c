/*
    SDL - Simple DirectMedia Layer
    Copyright (C) 1997, 1998, 1999, 2000, 2001  Sam Lantinga

    This library is free software; you can redistribute it and/or
    modify it under the terms of the GNU Library General Public
    License as published by the Free Software Foundation; either
    version 2 of the License, or (at your option) any later version.

    This library is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Library General Public License for more details.

    You should have received a copy of the GNU Library General Public
    License along with this library; if not, write to the Free
    Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

    Sam Lantinga
    slouken@libsdl.org
*/


#ifdef SAVE_RCSID
static char rcsid =
 "@(#) $Id: SDL_sysjoystick.c,v 1.2 2002/11/20 08:52:34 gabry Exp $";
#endif

/* This is the system specific header for the SDL joystick API */

#include <stdio.h>		/* For the definition of NULL */

#include <libraries/lowlevel.h>
#if defined(__SASC) || defined(WARPOS) || defined(AROS)
#include <proto/exec.h>
#include <proto/lowlevel.h>
#include <proto/graphics.h>
#else
#ifdef MORPHOS
#include <ppcinline/exec.h>
#include <ppcinline/lowlevel.h>
#include <ppcinline/graphics.h>
#else
#include <proto/dos.h>
#include <inline/dos.h>
#include <inline/exec.h>
#include <inline/lowlevel.h>
#include <inline/graphics.h>
#endif
#endif
#include "../mydebug.h"

extern struct ExecBase *SysBase;
extern struct GfxBase *GfxBase;

#include <stdlib.h>

#include "SDL_error.h"
#include "SDL_joystick.h"
#include "SDL_sysjoystick.h"
#include "SDL_joystick_c.h"
#include <SDL_events.h>

// SDL 1.2 keeps device indices and control counts fixed until the next init.
enum pad_source
{
    LOWLEVEL_PAD,
    UNIPAD,
    XBOX360W
};

struct joystick_hwdata
{
    enum pad_source source;
    int slot;
    ULONG type;
    char name[48];
};

struct pad_input
{
    Sint16 axes[6];
    ULONG buttons;
    Uint8 hat;
};

static struct joystick_hwdata devices[4];
struct Library *LowLevelBase = NULL;

static const ULONG cd32_buttons[] =
{
    JPF_BUTTON_RED, JPF_BUTTON_BLUE, JPF_BUTTON_PLAY, JPF_BUTTON_YELLOW,
    JPF_BUTTON_GREEN, JPF_BUTTON_FORWARD, JPF_BUTTON_REVERSE
};

#ifdef SDL_CLASSIC_RTG
#include <stddef.h>
#include <libraries/lowlevel_ext.h>
#include "amiga/unipad.h"
#include "amiga/xbox360w.h"

_Static_assert( sizeof( struct UniPadInfo ) == 28, "UniPad slot layout" );
_Static_assert( offsetof( struct UniPads, us_Pad ) == 54, "UniPad state layout" );
_Static_assert( sizeof( struct XB360WPad ) == 20, "Xbox slot layout" );
_Static_assert( offsetof( struct XB360WState, pad ) == 82, "Xbox state layout" );

// Match the first seven CD32 buttons, then Back, L3, R3, Guide and Share.
static const ULONG usb_buttons[] =
{
    UNIPADB_A, UNIPADB_B, UNIPADB_MENU, UNIPADB_Y, UNIPADB_X, UNIPADB_RB,
    UNIPADB_LB, UNIPADB_VIEW, UNIPADB_LTHUMB, UNIPADB_RTHUMB, UNIPADB_GUIDE, UNIPADB_SHARE
};

// Never retain a pointer into a class after dropping its shared lock.
static void *lock_pads( const char *name )
{
    Forbid( );
    struct SignalSemaphore *sem = FindSemaphore( (STRPTR)name );
    if ( sem )
    {
        ObtainSemaphoreShared( sem );
    }
    Permit( );
    return sem;
}

// Convert positive-up sticks without wrapping the negative endpoint.
static Sint16 invert_y( WORD value )
{
    if ( value == -32768 )
    {
        return 32767;
    }
    return value == 32767 ? -32768 : -value;
}

// Map the XInput d-pad to SDL's hat bits and cancel opposing directions.
static Uint8 pad_hat( UWORD buttons )
{
    Uint8 hat = SDL_HAT_CENTERED;
    UWORD vertical = buttons & (UNIPADB_DPAD_UP|UNIPADB_DPAD_DOWN);
    UWORD horizontal = buttons & (UNIPADB_DPAD_LEFT|UNIPADB_DPAD_RIGHT);
    if ( vertical == UNIPADB_DPAD_UP || vertical == UNIPADB_DPAD_DOWN )
    {
        hat |= vertical == UNIPADB_DPAD_UP ? SDL_HAT_UP : SDL_HAT_DOWN;
    }
    if ( horizontal == UNIPADB_DPAD_LEFT || horizontal == UNIPADB_DPAD_RIGHT )
    {
        hat |= horizontal == UNIPADB_DPAD_LEFT ? SDL_HAT_LEFT : SDL_HAT_RIGHT;
    }
    return hat;
}

// Read only fields common to all UniPad state revisions.
static int read_unipad( int slot, struct pad_input *input )
{
    struct UniPads *state = lock_pads( UNIPADSTATE_NAME );
    if ( !state )
    {
        return -1;
    }
    if ( !state->us_Version || state->us_PadSize != sizeof( struct UniPadInfo ) ||
         state->us_NumPads > UNIPADSTATE_PADS || slot >= state->us_NumPads )
    {
        ReleaseSemaphore( &state->us_Sem );
        return -1;
    }
    struct UniPadInfo pad = state->us_Pad[slot];
    ReleaseSemaphore( &state->us_Sem );
    if ( !pad.up_Connected )
    {
        return -1;
    }
    input->buttons = pad.up_Buttons;
    input->axes[0] = pad.up_LX;
    input->axes[1] = invert_y( pad.up_LY );
    input->axes[2] = pad.up_RX;
    input->axes[3] = invert_y( pad.up_RY );
    // Replicate the high bits to span 0..32767 without losing 10-bit steps.
    input->axes[4] = ((pad.up_LT10&1023)<<5) | ((pad.up_LT10&1023)>>5);
    input->axes[5] = ((pad.up_RT10&1023)<<5) | ((pad.up_RT10&1023)>>5);
    return pad.up_Port;
}

// Read the Xbox state and expand its eight-bit triggers to the same range.
static int read_xbox( int slot, struct pad_input *input )
{
    struct XB360WState *state = lock_pads( XB360W_SEMNAME );
    if ( !state )
    {
        return -1;
    }
    if ( state->version < XB360W_VERSION || state->numpads > XB360W_NUMPADS ||
         slot >= state->numpads )
    {
        ReleaseSemaphore( &state->sem );
        return -1;
    }
    struct XB360WPad pad = state->pad[slot];
    ReleaseSemaphore( &state->sem );
    if ( !pad.connected )
    {
        return -1;
    }
    input->buttons = pad.buttons;
    input->axes[0] = pad.lx;
    input->axes[1] = invert_y( pad.ly );
    input->axes[2] = pad.rx;
    input->axes[3] = invert_y( pad.ry );
    input->axes[4] = (pad.lt<<7) | (pad.lt>>1);
    input->axes[5] = (pad.rt<<7) | (pad.rt>>1);
    return pad.port;
}

// Return the mapped port, 255 for an unmapped pad, or -1 for an empty slot.
static int read_usb( enum pad_source source, int slot, struct pad_input *input )
{
    return source == UNIPAD ? read_unipad( slot, input ) : read_xbox( slot, input );
}

// Probe the HID extension without changing the global lowlevel port mode.
static ULONG read_analog( int port )
{
    ULONG data = ReadJoyPort( port | JP_ANALOGUE_PORT_MAGIC );
    return (data&JP_TYPE_MASK) == (ULONG)JP_TYPE_ANALOGUE ? data : 0;
}

// Keep the centre at zero and reach both signed SDL endpoints.
static Sint16 analog_axis( int value )
{
    int delta = value - 128;
    return delta > 0 ? (delta*32767) / 127 : delta * 256;
}
#endif

// Set a stable device name using the physical port number printed by SDL.
static void set_port_type( struct joystick_hwdata *device, ULONG type )
{
    const char *name = type == JP_TYPE_GAMECTLR ? "CD32 Joypad" : "Amiga Joystick";
#ifdef SDL_CLASSIC_RTG
    if ( type == (ULONG)JP_TYPE_ANALOGUE )
    {
        name = "Analog Joypad";
    }
#endif
    device->type = type;
    SDL_snprintf( device->name, sizeof( device->name ), "Port %d %s", device->slot + 1, name );
}

// List full USB pads first and suppress only their mapped lowlevel copies.
int SDL_SYS_JoystickInit( void )
{
    int count = 0;
    int mapped = 0;
    int digital = 0;
    char ports[8] = { 0 };
    ULONG types[4] = { 0 };
    int limit = 2;
#ifdef SDL_CLASSIC_RTG
    limit = 4;
    if ( FindTask( NULL )->tc_Node.ln_Type == NT_PROCESS )
    {
        char mode[16];
        digital = GetVar( "SDL_AMIGA_JOYSTICK", mode, sizeof( mode ), 0 ) > 0 &&
                  !SDL_strcasecmp( mode, "cd32" );
        if ( GetVar( "SDL_AMIGA_JOYPORTS", ports, sizeof( ports ), 0 ) <= 0 )
        {
            ports[0] = 0;
        }
    }
    for ( int source = UNIPAD; source <= XBOX360W; ++source )
    {
        for ( int slot = 0; slot < 4 && count < 4; ++slot )
        {
            struct pad_input input;
            int port = read_usb( source, slot, &input );
            if ( port < 0 )
            {
                continue;
            }
            if ( port < 4 )
            {
                mapped |= 1 << port;
            }
            if ( !digital )
            {
                struct joystick_hwdata *device = &devices[count++];
                device->source = source;
                device->slot = slot;
                SDL_snprintf( device->name, sizeof( device->name ), "%s #%d",
                              source == UNIPAD ? "UniPad" : "Xbox360w", slot + 1 );
            }
        }
    }
#endif
    if ( count == 4 )
    {
        return count;
    }
    if ( !LowLevelBase )
    {
        LowLevelBase = OpenLibrary( "lowlevel.library", 40 );
    }
    if ( !LowLevelBase )
    {
        return count;
    }
    for ( int port = 0; port < limit; ++port )
    {
        types[port] = ReadJoyPort( port ) & JP_TYPE_MASK;
    }
    // Preserve the usual game port first and the existing mouse-port fallback.
    static const int order[] = { 1, 0, 2, 3 };
    for ( int i = 0; i < limit && count < 4; ++i )
    {
        int port = order[i];
        int assigned = mapped & (1<<port);
        if ( (!digital && assigned) || (ports[0] && !SDL_strchr( ports, '0' + port )) )
        {
            continue;
        }
        ULONG type = types[port];
#ifdef SDL_CLASSIC_RTG
        if ( !digital && type != (ULONG)JP_TYPE_ANALOGUE && read_analog( port ) )
        {
            type = (ULONG)JP_TYPE_ANALOGUE;
        }
        if ( type != (ULONG)JP_TYPE_ANALOGUE )
#endif
        {
            // V40 can mirror 0/1 on 2/3. Explicit mappings resolve ambiguous ports.
            if ( port >= 2 && !ports[0] && !assigned && type == types[port - 2] )
            {
                continue;
            }
            if ( type != JP_TYPE_GAMECTLR && type != JP_TYPE_JOYSTK &&
                 !(type == JP_TYPE_UNKNOWN && port == 1 && (!count || ports[0])) )
            {
                continue;
            }
        }
        struct joystick_hwdata *device = &devices[count++];
        device->source = LOWLEVEL_PAD;
        device->slot = port;
        set_port_type( device, type );
    }
    return count;
}

// Names live in the per-process device array until subsystem shutdown.
const char *SDL_SYS_JoystickName( int index )
{
    return devices[index].name;
}

// Lock the control layout for the lifetime of the SDL handle.
int SDL_SYS_JoystickOpen( SDL_Joystick *joystick )
{
    struct joystick_hwdata *device = &devices[joystick->index];
    joystick->hwdata = device;
#ifdef SDL_CLASSIC_RTG
    if ( device->source != LOWLEVEL_PAD )
    {
        joystick->nbuttons = device->source == UNIPAD ? 12 : 11;
        joystick->naxes = 6;
        joystick->nhats = 1;
        return 0;
    }
    if ( device->type == (ULONG)JP_TYPE_ANALOGUE )
    {
        joystick->nbuttons = 7;
        joystick->naxes = 2;
        return 0;
    }
#endif
    ULONG type = ReadJoyPort( device->slot ) & JP_TYPE_MASK;
    if ( type == JP_TYPE_MOUSE )
    {
        SDL_SetError( "Joystick port now contains a mouse" );
        return -1;
    }
    if ( type == JP_TYPE_GAMECTLR || type == JP_TYPE_JOYSTK )
    {
        set_port_type( device, type );
    }
    joystick->nbuttons = device->type == JP_TYPE_GAMECTLR ? 7 : 2;
    joystick->naxes = 2;
    return 0;
}

// Treat opposing directions as neutral and use SDL's full signed axis range.
static Sint16 digital_axis( ULONG state, ULONG negative, ULONG positive )
{
    ULONG direction = state & (negative|positive);
    return direction == negative ? -32768 : (direction == positive ? 32767 : 0);
}

// A busy lowlevel.library leaves existing state intact. Mouse counters are never axes.
static int read_port( const struct joystick_hwdata *device, struct pad_input *input )
{
    ULONG data = ReadJoyPort( device->slot );
    ULONG type = data & JP_TYPE_MASK;
#ifdef SDL_CLASSIC_RTG
    if ( device->type == (ULONG)JP_TYPE_ANALOGUE )
    {
        if ( type != (ULONG)JP_TYPE_ANALOGUE )
        {
            data = read_analog( device->slot );
        }
        if ( data )
        {
            input->axes[0] = analog_axis( data & JP_XAXIS_MASK );
            input->axes[1] = analog_axis( (data&JP_YAXIS_MASK) >> 8 );
            input->buttons = data;
        }
        return 1;
    }
#endif
    if ( type == JP_TYPE_NOTAVAIL )
    {
        return 0;
    }
    if ( type == JP_TYPE_UNKNOWN && device->slot == 1 )
    {
        data &= JPF_BUTTON_RED | JPF_BUTTON_BLUE;
    }
    else if ( type == JP_TYPE_JOYSTK )
    {
        data &= JP_DIRECTION_MASK | JPF_BUTTON_RED | JPF_BUTTON_BLUE;
    }
    else if ( type != JP_TYPE_GAMECTLR )
    {
        data = 0;
    }
    input->axes[0] = digital_axis( data, JPF_JOY_LEFT, JPF_JOY_RIGHT );
    input->axes[1] = digital_axis( data, JPF_JOY_UP, JPF_JOY_DOWN );
    input->buttons = data;
    return 1;
}

// Publish changes after unlocking the class. A disconnected USB slot goes neutral.
void SDL_SYS_JoystickUpdate( SDL_Joystick *joystick )
{
    const struct joystick_hwdata *device = joystick->hwdata;
    const ULONG *buttons = cd32_buttons;
    struct pad_input input = { 0 };
#ifdef SDL_CLASSIC_RTG
    if ( device->source != LOWLEVEL_PAD )
    {
        read_usb( device->source, device->slot, &input );
        input.hat = pad_hat( input.buttons );
        buttons = usb_buttons;
    }
    else
#endif
    if ( !read_port( device, &input ) )
    {
        return;
    }
    for ( int i = 0; i < joystick->naxes; ++i )
    {
        if ( input.axes[i] != joystick->axes[i] )
        {
            SDL_PrivateJoystickAxis( joystick, i, input.axes[i] );
        }
    }
    if ( joystick->nhats && input.hat != joystick->hats[0] )
    {
        SDL_PrivateJoystickHat( joystick, 0, input.hat );
    }
    for ( int i = 0; i < joystick->nbuttons; ++i )
    {
        Uint8 state = (input.buttons&buttons[i]) ? SDL_PRESSED : SDL_RELEASED;
        if ( state != joystick->buttons[i] )
        {
            SDL_PrivateJoystickButton( joystick, i, state );
        }
    }
}

// Drop the reference to the port owned by the subsystem.
void SDL_SYS_JoystickClose( SDL_Joystick *joystick )
{
    joystick->hwdata = NULL;
}

// Release lowlevel.library after all open joysticks have been closed.
void SDL_SYS_JoystickQuit( void )
{
    if ( LowLevelBase )
    {
        CloseLibrary( LowLevelBase );
        LowLevelBase = NULL;
    }
}

