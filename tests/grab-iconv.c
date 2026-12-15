/* Native SDL 1.2 API checks for the static and resident builds. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <stdio.h>
#include <string.h>

// Retry after writing only a BOM and reset the stream to accept a new byte order.
static int test_byte_order( void )
{
    const char little[] = "\xff\xfe\xac\x20";
    const char big[] = "\xfe\xff\x20\xac";
    SDL_iconv_t cd = SDL_iconv_open( "UTF-32", "UTF-16" );
    if ( cd == (SDL_iconv_t)-1 )
    {
        return 0;
    }
    int ok = 1;
    for ( int i = 0; i < 2; ++i )
    {
        const char *start = i ? big : little;
        const char *input = start;
        size_t left = 4;
        char buffer[8];
        char *out = buffer;
        size_t room = 4;
        ok = ok && SDL_iconv( cd, &input, &left, &out, &room ) == SDL_ICONV_E2BIG &&
             input == start + 2 && left == 2 && out == buffer + 4 && !room;
        room = 4;
        ok = ok && SDL_iconv( cd, &input, &left, &out, &room ) == 1 && !room && !left &&
             !memcmp( buffer, "\x00\x00\xfe\xff\x00\x00\x20\xac", 8 );
        ok = ok && SDL_iconv( cd, NULL, NULL, NULL, NULL ) == 0;
    }
    SDL_iconv_close( cd );
    return ok;
}

// Check conversion progress, recoverable errors and caller-owned strings.
static int test_iconv( void )
{
    const char utf8[] = "A\xc4\x85\xe2\x82\xac\xf0\x9f\x98\x80";
    const char utf16[] = "\x00\x41\x01\x05\x20\xac\xd8\x3d\xde\x00";
    const char *input = utf8;
    size_t left = sizeof( utf8 ) - 1;
    char buffer[12];
    char *out = buffer + 1;
    size_t room = 3;
    SDL_iconv_t cd = SDL_iconv_open( "UTF-16BE", "UTF-8" );
    if ( cd == (SDL_iconv_t)-1 )
    {
        return 0;
    }
    memset( buffer, 0x55, sizeof( buffer ) );
    int ok = SDL_iconv( cd, &input, &left, &out, &room ) == SDL_ICONV_E2BIG &&
             input == utf8 + 1 && left == sizeof( utf8 ) - 2 && out == buffer + 3 && room == 1;
    room = 8;
    ok = ok && SDL_iconv( cd, &input, &left, &out, &room ) == 3 && !left && !room &&
         out == buffer + 11 && buffer[0] == 0x55 && buffer[11] == 0x55 &&
         !memcmp( buffer + 1, utf16, 10 );
    const char *bad[] = { "\xe2\x82", "\xe0\x80\x80", "\xc2!", "\x80" };
    for ( unsigned i = 0; i < SDL_arraysize( bad ); ++i )
    {
        input = bad[i];
        left = strlen( input );
        out = buffer;
        room = sizeof( buffer );
        size_t rc = SDL_iconv( cd, &input, &left, &out, &room );
        ok = ok && rc == (i ? SDL_ICONV_EILSEQ : SDL_ICONV_EINVAL) &&
             input == bad[i] && left == strlen( bad[i] ) && out == buffer && room == sizeof( buffer );
    }
    ok = SDL_iconv_close( cd ) == 0 && ok;
    ok = ok && SDL_iconv_open( "unknown", "UTF-8" ) == (SDL_iconv_t)-1;
    Uint32 *ucs4 = SDL_iconv_utf8_ucs4( utf8 );
    ok = ok && ucs4 && ucs4[0] == 'A' && ucs4[1] == 0x105 && ucs4[2] == 0x20ac &&
         ucs4[3] == 0x1f600 && ucs4[4] == 0;
    SDL_free( ucs4 );
    return ok;
}

// Move the native pointer and read the actual screen coordinates before pumping SDL.
static int check_position( struct IOStdReq *request, struct Screen *screen,
                           int x, int y, int expected_x, int expected_y )
{
    struct InputEvent event = { 0 };
    struct IEPointerPixel pixel = { 0 };
    pixel.iepp_Screen = screen;
    pixel.iepp_Position.X = x;
    pixel.iepp_Position.Y = y;
    event.ie_Class = IECLASS_NEWPOINTERPOS;
    event.ie_SubClass = IESUBCLASS_PIXEL;
    event.ie_Code = IECODE_NOBUTTON;
    event.ie_EventAddress = &pixel;
    request->io_Command = IND_WRITEEVENT;
    request->io_Length = sizeof( event );
    request->io_Data = &event;
    if ( DoIO( (struct IORequest *)request ) )
    {
        return 0;
    }
    for ( int i = 0; i < 20; ++i )
    {
        SDL_Delay( 10 );
        if ( screen->MouseX == expected_x && screen->MouseY == expected_y )
        {
            return 1;
        }
    }
    printf( "pointer at %d,%d expected %d,%d (sent %d,%d)\n",
            screen->MouseX, screen->MouseY, expected_x, expected_y, x, y );
    return 0;
}

// Wait for the IDCMP activation change to reach the SDL event queue.
static int focus_event( int gain )
{
    for ( int i = 0; i < 100; ++i )
    {
        SDL_Event event;
        while ( SDL_PollEvent( &event ) )
        {
            if ( event.type == SDL_ACTIVEEVENT && (event.active.state & SDL_APPINPUTFOCUS) &&
                 event.active.gain == gain )
            {
                return 1;
            }
        }
        SDL_Delay( 10 );
    }
    printf( "missing SDL input focus event, gain=%d\n", gain );
    return 0;
}

// Send a physical-style motion with a click and check where Intuition delivered it.
static int check_edge_click( struct IOStdReq *request, struct Window *w )
{
    SDL_Event event;
    while ( SDL_PollEvent( &event ) )
    {
    }
    int seen = 0;
    for ( int release = 0; release <= 1; ++release )
    {
        struct InputEvent raw = { 0 };
        raw.ie_Class = IECLASS_RAWMOUSE;
        raw.ie_Code = IECODE_LBUTTON | (release ? IECODE_UP_PREFIX : 0);
        raw.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE;
        raw.ie_X = -1000;
        raw.ie_Y = -1000;
        request->io_Command = IND_WRITEEVENT;
        request->io_Length = sizeof( raw );
        request->io_Data = &raw;
        if ( DoIO( (struct IORequest *)request ) )
        {
            return 0;
        }
        SDL_Delay( 20 );
        while ( SDL_PollEvent( &event ) )
        {
            if ( event.type == (release ? SDL_MOUSEBUTTONUP : SDL_MOUSEBUTTONDOWN) &&
                 event.button.button == SDL_BUTTON_LEFT && !event.button.x && !event.button.y )
            {
                ++seen;
            }
        }
    }
    if ( seen != 2 || w->WScreen->MouseX != w->LeftEdge + w->BorderLeft ||
         w->WScreen->MouseY != w->TopEdge + w->BorderTop )
    {
        printf( "edge click delivered %d button events at the client origin\n", seen );
        return 0;
    }
    return 1;
}

// Inject a mouse delta before Intuition applies the window boundaries.
static int send_motion( struct IOStdReq *request, int x, int y )
{
    struct InputEvent raw = { 0 };
    raw.ie_Class = IECLASS_RAWMOUSE;
    raw.ie_Code = IECODE_NOBUTTON;
    raw.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE;
    raw.ie_X = x;
    raw.ie_Y = y;
    request->io_Command = IND_WRITEEVENT;
    request->io_Length = sizeof( raw );
    request->io_Data = &raw;
    return DoIO( (struct IORequest *)request ) == 0;
}

// Verify both motion APIs at a screen edge, including a sum larger than Sint16.
static int check_relative( struct IOStdReq *request, struct Window *w )
{
    SDL_Event event;
    int x, y, dx, dy;
    int px = w->WScreen->MouseX;
    int py = w->WScreen->MouseY;
    SDL_ShowCursor( SDL_DISABLE );
    while ( SDL_PollEvent( &event ) )
    {
    }
    SDL_GetRelativeMouseState( NULL, NULL );
    if ( !send_motion( request, -1000, -200 ) || !send_motion( request, -93, -20 ) )
    {
        return 0;
    }
    int count = 0;
    while ( SDL_PollEvent( &event ) )
    {
        if ( event.type == SDL_MOUSEMOTION )
        {
            if ( event.motion.xrel != -1093 || event.motion.yrel != -220 ||
                 event.motion.x || event.motion.y )
            {
                printf( "bad relative event %d,%d at %d,%d\n", event.motion.xrel,
                        event.motion.yrel, event.motion.x, event.motion.y );
                return 0;
            }
            ++count;
        }
    }
    SDL_GetRelativeMouseState( &dx, &dy );
    if ( count != 1 || dx != -1093 || dy != -220 )
    {
        printf( "relative count=%d delta=%d,%d\n", count, dx, dy );
        return 0;
    }
    if ( !send_motion( request, 20000, 50 ) || !send_motion( request, 20000, 10 ) )
    {
        return 0;
    }
    SDL_PumpEvents( );
    SDL_GetRelativeMouseState( &dx, &dy );
    SDL_GetMouseState( &x, &y );
    if ( dx != 40000 || dy != 60 || x != SDL_GetVideoSurface( )->w - 1 || y != 60 ||
         w->WScreen->MouseX != px || w->WScreen->MouseY != py )
    {
        printf( "wide motion delta=%d,%d at %d,%d pointer=%d,%d\n", dx, dy, x, y,
                w->WScreen->MouseX, w->WScreen->MouseY );
        return 0;
    }
    SDL_GetRelativeMouseState( &dx, &dy );
    if ( dx || dy )
    {
        return 0;
    }
    // Click with the native pointer stationary and the SDL position at the right edge.
    for ( int release = 0; release <= 1; ++release )
    {
        struct InputEvent click = { 0 };
        click.ie_Class = IECLASS_RAWMOUSE;
        click.ie_Code = IECODE_LBUTTON | (release ? IECODE_UP_PREFIX : 0);
        click.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE;
        request->io_Data = &click;
        if ( DoIO( (struct IORequest *)request ) )
        {
            return 0;
        }
        SDL_Delay( 20 );
        int seen = 0;
        while ( SDL_PollEvent( &event ) )
        {
            if ( event.type == (release ? SDL_MOUSEBUTTONUP : SDL_MOUSEBUTTONDOWN) &&
                 event.button.button == SDL_BUTTON_LEFT && event.button.x == x && event.button.y == y )
            {
                ++seen;
            }
        }
        SDL_GetRelativeMouseState( &dx, &dy );
        if ( seen != 1 || dx || dy )
        {
            printf( "relative click release=%d seen=%d delta=%d,%d\n", release, seen, dx, dy );
            return 0;
        }
    }
    return 1;
}

// Exercise the four client bounds, native focus changes, recreation and shutdown.
static int test_grab( struct IntuitionBase *IntuitionBase, struct IOStdReq *request )
{
    if ( !SDL_SetVideoMode( 320, 200, 16, SDL_SWSURFACE ) )
    {
        return 0;
    }
    struct Window *w = SDL_AmigaWindowAddr( );
    struct Screen *screen = w->WScreen;
    struct Window *other = OpenWindowTags( NULL, WA_PubScreen, (ULONG)screen,
                                           WA_Width, 48, WA_Height, 48, TAG_END );
    if ( !other )
    {
        return 0;
    }
    int left = w->LeftEdge + w->BorderLeft;
    int top = w->TopEdge + w->BorderTop;
    int right = w->LeftEdge + w->Width - w->BorderRight - 1;
    int bottom = w->TopEdge + w->Height - w->BorderBottom - 1;
    ActivateWindow( w );
    SDL_Delay( 100 );
    SDL_Event event;
    while ( SDL_PollEvent( &event ) )
    {
    }
    int ok = SDL_WM_GrabInput( SDL_GRAB_QUERY ) == SDL_GRAB_OFF &&
             SDL_WM_GrabInput( SDL_GRAB_ON ) == SDL_GRAB_ON &&
             SDL_WM_GrabInput( SDL_GRAB_QUERY ) == SDL_GRAB_ON &&
             check_position( request, screen, left - 12, top - 12, left, top ) &&
             check_position( request, screen, right + 12, bottom + 12, right, bottom ) &&
             check_edge_click( request, w ) && check_relative( request, w );
    ActivateWindow( other );
    ok = ok && focus_event( 0 ) && SDL_WM_GrabInput( SDL_GRAB_QUERY ) == SDL_GRAB_ON &&
         check_position( request, screen, 10, 10, 10, 10 );
    ActivateWindow( w );
    ok = ok && focus_event( 1 ) && check_position( request, screen, 10, 10, left, top ) &&
         check_relative( request, w );
    SDL_ShowCursor( SDL_ENABLE );
    ok = ok && check_position( request, screen, 10, 10, left, top );
    ok = ok && SDL_WM_GrabInput( SDL_GRAB_OFF ) == SDL_GRAB_OFF &&
         check_position( request, screen, 10, 10, 10, 10 );
    ok = ok && SDL_WM_GrabInput( SDL_GRAB_ON ) == SDL_GRAB_ON &&
         SDL_SetVideoMode( 160, 120, 16, SDL_NOFRAME ) &&
         SDL_WM_GrabInput( SDL_GRAB_QUERY ) == SDL_GRAB_ON;
    if ( ok )
    {
        w = SDL_AmigaWindowAddr( );
        SDL_Delay( 100 );
        ok = check_position( request, screen, 10, 10, w->LeftEdge + w->BorderLeft,
                             w->TopEdge + w->BorderTop ) && check_relative( request, w );
    }
    if ( ok )
    {
        SDL_Surface *full = SDL_SetVideoMode( 320, 256, 16, SDL_FULLSCREEN );
        SDL_Delay( 100 );
        ok = full && (full->flags & SDL_FULLSCREEN) && check_relative( request, SDL_AmigaWindowAddr( ) );
    }
    if ( ok )
    {
        puts( "PASS relative motion, focus, window recreation and fullscreen" );
    }
    SDL_QuitSubSystem( SDL_INIT_VIDEO );
    ok = check_position( request, screen, 10, 10, 10, 10 ) && ok;
    CloseWindow( other );
    return ok;
}

// Run the same client against either local library and report each API separately.
int main( void )
{
    if ( !test_iconv( ) || !test_byte_order( ) )
    {
        puts( "FAIL iconv" );
        return 1;
    }
    puts( "PASS iconv conversion, buffer bounds, errors and client free" );
    struct IntuitionBase *IntuitionBase = (struct IntuitionBase *)OpenLibrary( "intuition.library", 39 );
    struct MsgPort *port = CreateMsgPort( );
    struct IOStdReq *request = port ? CreateIORequest( port, sizeof( *request ) ) : NULL;
    int ok = 0;
    if ( request && OpenDevice( "input.device", 0, (struct IORequest *)request, 0 ) == 0 )
    {
        if ( IntuitionBase && SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) == 0 )
        {
            ok = test_grab( IntuitionBase, request );
            SDL_Quit( );
        }
        CloseDevice( (struct IORequest *)request );
    }
    if ( request )
    {
        DeleteIORequest( (struct IORequest *)request );
    }
    if ( port )
    {
        DeleteMsgPort( port );
    }
    if ( IntuitionBase )
    {
        CloseLibrary( (struct Library *)IntuitionBase );
    }
    puts( ok ? "PASS grab and iconv client completed" : "FAIL grab" );
    return ok ? 0 : 1;
}
