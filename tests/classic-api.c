/* SDL12-RTG, LGPL-2.1-or-later. Native SDL 1.2 conformance checks. */
#include <SDL/SDL.h>
#include <SDL/SDL_syswm.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <cybergraphx/cybergraphics.h>
#include <proto/exec.h>
#include <proto/keymap.h>
#include <proto/intuition.h>
#include <proto/cybergraphics.h>
#include <proto/Picasso96.h>
#include <stdio.h>
#include <string.h>

// Verify the physical pointer, motion event and sprite selected by Intuition.
static int check_mouse( struct Window *window )
{
    SDL_Event event;
    SDL_Cursor *original = SDL_GetCursor( );
    Uint8 data[8] = { 0x80 };
    Uint8 mask[8] = { 0xc0 };
    SDL_Cursor *cursor = SDL_CreateCursor( data, mask, 8, 8, 2, 3 );
    if ( !cursor )
    {
        return 0;
    }
    SDL_SetCursor( cursor );
    int ok = window->Pointer && window->XOffset == -2 && window->YOffset == -3 &&
             window->PtrHeight == 8 && window->Pointer[2] == 0x8000 && window->Pointer[3] == 0x4000;
    SDL_SetCursor( original );
    SDL_FreeCursor( cursor );
    while ( SDL_PollEvent( &event ) )
    {
    }
    SDL_WarpMouse( 10, 20 );
    int seen = 0;
    for ( int i = 0; i < 50; ++i )
    {
        while ( SDL_PollEvent( &event ) )
        {
            if ( event.type == SDL_MOUSEMOTION && event.motion.x == 10 && event.motion.y == 20 )
            {
                seen = 1;
            }
        }
        if ( seen && window->WScreen->MouseX == window->LeftEdge + window->BorderLeft + 10 &&
             window->WScreen->MouseY == window->TopEdge + window->BorderTop + 20 )
        {
            int x, y;
            SDL_GetMouseState( &x, &y );
            return ok && x == 10 && y == 20;
        }
        SDL_Delay( 10 );
    }
    return 0;
}

// Find the pound sign in the Latin-1 keymap used by the Workbench test image.
static int find_pound_key( UWORD *code, UWORD *qualifier )
{
    struct Library *KeymapBase = OpenLibrary( "keymap.library", 37 );
    if ( !KeymapBase )
    {
        return 0;
    }
    const UWORD modifiers[] = { 0, IEQUALIFIER_LSHIFT, IEQUALIFIER_LALT,
                                IEQUALIFIER_LALT | IEQUALIFIER_LSHIFT };
    struct InputEvent ie = { 0 };
    ie.ie_Class = IECLASS_RAWKEY;
    int found = 0;
    for ( unsigned i = 0; i < sizeof( modifiers ) / sizeof( modifiers[0] ) && !found; ++i )
    {
        ie.ie_Qualifier = modifiers[i];
        for ( ie.ie_Code = 0; ie.ie_Code < 0x40; ++ie.ie_Code )
        {
            UBYTE byte[8];
            if ( MapRawKey( &ie, byte, sizeof( byte ), NULL ) == 1 && byte[0] == 0xa3 )
            {
                *code = ie.ie_Code;
                *qualifier = ie.ie_Qualifier;
                found = 1;
                break;
            }
        }
    }
    CloseLibrary( KeymapBase );
    return found;
}

// Deliver real IDCMP payloads and check their SDL representations.
static int check_events( struct Window *window )
{
    struct MsgPort *port = CreateMsgPort( );
    if ( !port )
    {
        return 0;
    }
    struct IntuiMessage msg = { 0 };
    msg.ExecMessage.mn_ReplyPort = port;
    msg.ExecMessage.mn_Length = sizeof( msg );
    msg.IDCMPWindow = window;
    SDL_EventState( SDL_SYSWMEVENT, SDL_ENABLE );
    SDL_EnableUNICODE( 1 );
    UWORD pound_code = 0, pound_qualifier = 0;
    int ok = find_pound_key( &pound_code, &pound_qualifier );
    const UWORD codes[] = { 0, 0x20, 0x20 | IECODE_UP_PREFIX, pound_code, pound_code | IECODE_UP_PREFIX };
    const UWORD qualifiers[] = { 0, IEQUALIFIER_LSHIFT, 0, pound_qualifier, 0 };
    for ( int i = 0; i < 5; ++i )
    {
        msg.Class = i ? IDCMP_RAWKEY : IDCMP_DISKINSERTED;
        msg.Code = codes[i];
        msg.Qualifier = qualifiers[i];
        PutMsg( window->UserPort, &msg.ExecMessage );
        int seen = 0;
        SDL_Event event;
        while ( SDL_PollEvent( &event ) )
        {
            if ( i == 0 && event.type == SDL_SYSWMEVENT && event.syswm.msg->data == IDCMP_DISKINSERTED )
            {
                seen = 1;
            }
            if ( (i == 1 && event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_a &&
                  event.key.keysym.unicode == 'A') ||
                 (i == 3 && event.type == SDL_KEYDOWN && event.key.keysym.unicode == 0x00a3) ||
                 ((i == 2 || i == 4) && event.type == SDL_KEYUP && event.key.keysym.unicode == 0) )
            {
                seen = 1;
            }
        }
        ok &= GetMsg( port ) == &msg.ExecMessage && seen;
    }
    DeleteMsgPort( port );
    return ok;
}

// Check the native software surface masks and every displayed pixel on a BGRA Workbench.
static int check_bgra_frame( struct Library *CyberGfxBase, SDL_Surface *screen, struct Window *window )
{
    struct Library *P96Base = OpenLibrary( "Picasso96API.library", 2 );
    struct BitMap *bitmap = window->WScreen->RastPort.BitMap;
    int bgra = P96Base && p96GetBitMapAttr( bitmap, P96BMA_ISP96 ) &&
               p96GetBitMapAttr( bitmap, P96BMA_RGBFORMAT ) == RGBFB_B8G8R8A8;
    if ( P96Base )
    {
        CloseLibrary( P96Base );
    }
    if ( !bgra )
    {
        puts( "SKIP native BGRX test requires a BGRA Workbench" );
        return 1;
    }

    SDL_PixelFormat *format = screen->format;
    if ( format->BytesPerPixel != 4 || format->Rmask != 0xff00 || format->Gmask != 0xff0000 ||
         format->Bmask != 0xff000000 || format->Amask != 0 || SDL_LockSurface( screen ) < 0 )
    {
        return 0;
    }
    for ( int y = 0; y < screen->h; ++y )
    {
        Uint32 *row = (Uint32 *)( (Uint8 *)screen->pixels + y * screen->pitch );
        for ( int x = 0; x < screen->w; ++x )
        {
            row[x] = SDL_MapRGB( format, x, y, x + y + 71 );
        }
    }
    SDL_UnlockSurface( screen );
    SDL_UpdateRect( screen, 0, 0, 0, 0 );
    for ( int y = 0; y < screen->h; ++y )
    {
        Uint8 row[320 * 3];
        if ( screen->w != 320 || ReadPixelArray( row, 0, 0, sizeof( row ), window->RPort,
                                                 0, y, screen->w, 1, RECTFMT_RGB ) != screen->w )
        {
            return 0;
        }
        for ( int x = 0; x < screen->w; ++x )
        {
            if ( row[3*x] != (Uint8)x || row[3*x+1] != (Uint8)y ||
                 row[3*x+2] != (Uint8)(x+y+71) )
            {
                printf( "FAIL displayed RGB at %d,%d\n", x, y );
                return 0;
            }
        }
    }
    printf( "PASS BGRX masks and %d displayed RGB pixels\n", screen->w * screen->h );
    return 1;
}

// Check full and odd-width partial uploads to a byte-swapped Picasso96 screen.
static int check_rgb565_fullscreen( struct Library *CyberGfxBase )
{
    SDL_Surface *s = SDL_SetVideoMode( 320, 256, 16, SDL_SWSURFACE | SDL_FULLSCREEN );
    struct Window *win = s ? SDL_AmigaWindowAddr( ) : NULL;
    if ( !win || !(s->flags & SDL_FULLSCREEN) ||
         GetCyberMapAttr( win->RPort->BitMap, CYBRMATTR_PIXFMT ) != PIXFMT_RGB16PC )
    {
        puts( "SKIP native RGB16PC fullscreen unavailable" );
        return 1;
    }
    if ( s->format->Rmask != 0xf800 || s->format->Gmask != 0x07e0 || s->format->Bmask != 0x001f ||
         SDL_FillRect( s, NULL, 0xf800 ) < 0 || SDL_Flip( s ) < 0 ||
         SDL_FillRect( s, NULL, 0x001f ) < 0 )
    {
        return 0;
    }
    SDL_UpdateRect( s, 9, 17, 127, 59 );
    for ( int y = 0; y < s->h; ++y )
    {
        Uint8 row[320 * 3];
        if ( s->w != 320 || ReadPixelArray( row, 0, 0, sizeof( row ), win->RPort,
                                              0, y, s->w, 1, RECTFMT_RGB ) != s->w )
        {
            return 0;
        }
        for ( int x = 0; x < s->w; ++x )
        {
            int blue = x >= 9 && x < 136 && y >= 17 && y < 76;
            if ( (row[3*x] >> 3) != (blue ? 0 : 31) || (row[3*x+1] >> 2) ||
                 (row[3*x+2] >> 3) != (blue ? 31 : 0) )
            {
                printf( "FAIL RGB16PC partial upload at %d,%d\n", x, y );
                return 0;
            }
        }
    }
    puts( "PASS RGB16PC fullscreen flip and partial upload, 81920 pixels" );
    return 1;
}

// Verify a changed gamma ramp on the displayed raster and its identity restoration.
static int check_gamma( struct Library *CyberGfxBase, SDL_Surface *screen, struct Window *window )
{
    Uint16 identity[256], inverted[256], actual[256];
    for ( int i = 0; i < 256; ++i )
    {
        identity[i] = i * 257;
        inverted[i] = (255-i) * 257;
    }
    SDL_FillRect( screen, NULL, SDL_MapRGB( screen->format, 0, 0, 0 ) );
    SDL_Flip( screen );
    if ( SDL_SetGammaRamp( inverted, identity, identity ) < 0 ||
         SDL_GetGammaRamp( actual, NULL, NULL ) < 0 || memcmp( inverted, actual, sizeof( actual ) ) )
    {
        return 0;
    }
    ULONG rgb = ReadRGBPixel( window->RPort, 4, 4 );
    int ok = (rgb & 0x00ffffff) == 0xff0000;
    SDL_UpdateRect( screen, 4, 4, 1, 1 );
    ok &= (ReadRGBPixel( window->RPort, 4, 4 ) & 0x00ffffff) == 0xff0000;
    return SDL_SetGamma( 1.0f, 1.0f, 1.0f ) == 0 && ok &&
           (ReadRGBPixel( window->RPort, 4, 4 ) & 0x00ffffff) == 0;
}

// Find three distinct rows of the registered icon in the actual Workbench raster.
static int locate_icon( struct Library *CyberGfxBase, struct Screen *screen, int *x, int *y )
{
    const unsigned pattern = 0x156c9;
    Uint32 *row = SDL_malloc( screen->Width * sizeof( *row ) );
    if ( !row )
    {
        return 0;
    }
    int found = 0;
    for ( int top = 0; top + 2 < screen->Height && !found; ++top )
    {
        ReadPixelArray( row, 0, 0, screen->Width * 4, &screen->RastPort, 0, top,
                        screen->Width, 1, RECTFMT_ARGB );
        for ( int left = 0; left + 17 <= screen->Width; ++left )
        {
            ULONG white = row[left] & 0xffffff;
            ULONG black = row[left+1] & 0xffffff;
            if ( white == black )
            {
                continue;
            }
            int bit = 0;
            while ( bit < 17 && (row[left+bit] & 0xffffff) ==
                    ((pattern >> bit) & 1 ? white : black) )
            {
                ++bit;
            }
            if ( bit == 17 && (ReadRGBPixel( &screen->RastPort, left, top + 1 ) & 0xffffff) == black &&
                 (ReadRGBPixel( &screen->RastPort, left, top + 2 ) & 0xffffff) == white )
            {
                *x = left + 8;
                *y = top + 3;
                found = 1;
                break;
            }
        }
    }
    SDL_free( row );
    return found;
}

// Double-click the identified icon using input.device, then pump its Workbench reply.
static int activate_icon( struct Screen *screen, int x, int y )
{
    struct MsgPort *port = CreateMsgPort( );
    struct IOStdReq *req = port ? CreateIORequest( port, sizeof( *req ) ) : NULL;
    int ok = 0;
    if ( req && !OpenDevice( "input.device", 0, (struct IORequest *)req, 0 ) )
    {
        struct IEPointerPixel coords = { 0 };
        coords.iepp_Screen = screen;
        coords.iepp_Position.X = x;
        coords.iepp_Position.Y = y;
        struct InputEvent e = { 0 };
        e.ie_Class = IECLASS_NEWPOINTERPOS;
        e.ie_SubClass = IESUBCLASS_PIXEL;
        e.ie_Code = IECODE_NOBUTTON;
        e.ie_EventAddress = &coords;
        req->io_Command = IND_WRITEEVENT;
        req->io_Length = sizeof( e );
        req->io_Data = &e;
        ok = DoIO( (struct IORequest *)req ) == 0;
        SDL_Delay( 60 );
        for ( int i = 0; ok && i < 4; ++i )
        {
            memset( &e, 0, sizeof( e ) );
            e.ie_Class = IECLASS_RAWMOUSE;
            e.ie_Code = IECODE_LBUTTON | ((i%2) ? IECODE_UP_PREFIX : 0);
            e.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE;
            ok = DoIO( (struct IORequest *)req ) == 0;
            SDL_Delay( 40 );
        }
        CloseDevice( (struct IORequest *)req );
    }
    if ( req )
    {
        DeleteIORequest( (struct IORequest *)req );
    }
    if ( port )
    {
        DeleteMsgPort( port );
    }
    for ( int i = 0; ok && i < 100; ++i )
    {
        SDL_PumpEvents( );
        if ( SDL_AmigaWindowAddr( ) )
        {
            return 1;
        }
        SDL_Delay( 10 );
    }
    return 0;
}

// Check the returned pointers and both words of each 64-bit argument.
static int check_strings( void )
{
    char s[70] = "AmIgA-123";
    return SDL_strupr( s ) == s && !strcmp( s, "AMIGA-123" ) &&
           SDL_strlwr( s ) == s && !strcmp( s, "amiga-123" ) &&
           SDL_ltoa( -2147483647L - 1, s, 10 ) == s && !strcmp( s, "-2147483648" ) &&
           SDL_uitoa( 0xffffffffu, s, 16 ) == s && !strcmp( s, "FFFFFFFF" ) &&
           SDL_ultoa( 35, s, 36 ) == s && !strcmp( s, "Z" ) &&
           SDL_lltoa( -9223372036854775807LL - 1, s, 10 ) == s && !strcmp( s, "-9223372036854775808" ) &&
           SDL_ulltoa( 0x1234567887654321ULL, s, 16 ) == s && !strcmp( s, "1234567887654321" ) &&
           SDL_ulltoa( ~0ULL, s, 2 ) == s && !strcmp( s, "11111111111111111111111111111111"
                                                      "11111111111111111111111111111111" ) &&
           SDL_ultoa( 0, s, 10 ) == s && !strcmp( s, "0" ) &&
           SDL_ltoa( -1, s, 1 ) == s && !*s && SDL_ulltoa( 37, s, 37 ) == s && !*s;
}

// Exercise the public ABI from the same binary source in both linkage modes.
int main( int argc, char **argv )
{
    if ( !check_strings( ) )
    {
        puts( "FAIL stdinc strings" );
        return 1;
    }
    puts( "PASS stdinc strings" );
    if ( SDL_HasRDTSC( ) || SDL_HasMMX( ) || SDL_HasMMXExt( ) || SDL_HasSSE( ) ||
         SDL_HasSSE2( ) || SDL_HasAltiVec( ) || SDL_Has3DNow( ) || SDL_Has3DNowExt( ) )
    {
        puts( "FAIL CPU" );
        return 1;
    }
    SDL_ClearError( );
    if ( SDL_LoadObject( "missing-module" ) || !*SDL_GetError( ) )
    {
        return 1;
    }
    SDL_ClearError( );
    if ( SDL_LoadFunction( NULL, "missing" ) || !*SDL_GetError( ) )
    {
        return 1;
    }
    SDL_UnloadObject( NULL );
    if ( argc == 2 && !strcmp( argv[1], "--resident" ) )
    {
        void *module = SDL_LoadObject( "SDL12RTG.library" );
        const SDL_version *(*version)( void ) = SDL_LoadFunction( module, "SDL_Linked_Version" );
        int valid = version && version( )->major == SDL_MAJOR_VERSION &&
                    version( )->minor == SDL_MINOR_VERSION && version( )->patch == SDL_PATCHLEVEL &&
                    !SDL_LoadFunction( module, "missing_export" );
        SDL_UnloadObject( module );
        if ( !valid )
        {
            printf( "FAIL libnix module: %s\n", SDL_GetError( ) );
            return 1;
        }
        puts( "PASS libnix module, callable export and missing symbol" );
    }
    puts( "PASS CPU and loader ABI" );
    struct Library *CyberGfxBase = OpenLibrary( "cybergraphics.library", 0 );
    int ok = 0;
    if ( CyberGfxBase && SDL_Init( SDL_INIT_VIDEO ) == 0 )
    {
        SDL_Surface *s = SDL_SetVideoMode( 320, 256, 32, SDL_SWSURFACE );
        SDL_SysWMinfo info;
        SDL_VERSION( &info.version );
        if ( s && SDL_GetWMInfo( &info ) == 1 && (struct Window *)info.data == SDL_AmigaWindowAddr( ) )
        {
            struct Window *w = (struct Window *)info.data;
            ok = check_mouse( w );
            puts( ok ? "PASS pointer and cursor" : "FAIL pointer or cursor" );
            int events = check_events( w );
            puts( events ? "PASS IDCMP and Unicode" : "FAIL IDCMP or Unicode" );
            int gamma = check_gamma( CyberGfxBase, s, w );
            puts( gamma ? "PASS gamma RPort" : "FAIL gamma RPort" );
            ok &= check_bgra_frame( CyberGfxBase, s, w );
            struct Screen *desktop = w->WScreen;
            SDL_Surface *icon = SDL_CreateRGBSurface( 0, 17, 7, 32, 0xff0000, 0xff00, 0xff, 0 );
            if ( icon )
            {
                for ( int y = 0; y < 7; ++y )
                {
                    for ( int x = 0; x < 17; ++x )
                    {
                        SDL_Rect dot = { x, y, 1, 1 };
                        SDL_FillRect( icon, &dot, (((0x156c9 >> x) ^ y) & 1) ? 0xffffff : 0 );
                    }
                }
                SDL_WM_SetIcon( icon, NULL );
                SDL_FreeSurface( icon );
            }
            int hidden = SDL_WM_IconifyWindow( ) && SDL_GetWMInfo( &info ) == 0 &&
                         !(SDL_GetAppState( ) & SDL_APPACTIVE);
            SDL_Flip( s );
            SDL_Delay( 150 );
            int x, y;
            int located = hidden && locate_icon( CyberGfxBase, desktop, &x, &y );
            printf( "AppIcon located %d at %d,%d\n", located, located ? x : -1, located ? y : -1 );
            int clicked = located &&
                          activate_icon( desktop, x, y ) && SDL_GetVideoSurface( ) == s;
            puts( clicked ? "PASS Workbench double click" : "FAIL Workbench double click" );
            int minimized_again = clicked && SDL_WM_IconifyWindow( );
            s = SDL_SetVideoMode( 160, 120, 16, SDL_SWSURFACE );
            int restored = minimized_again && s &&
                           SDL_GetWMInfo( &info ) == 1 && (SDL_GetAppState( ) & SDL_APPACTIVE);
            puts( hidden && restored ? "PASS Workbench icon and restore" : "FAIL Workbench icon or restore" );
            int gamma16 = restored && check_gamma( CyberGfxBase, s, (struct Window *)info.data );
            puts( gamma16 ? "PASS gamma 16-bit client" : "FAIL gamma 16-bit client" );
            ok &= events && gamma && hidden && clicked && restored && gamma16;
            ok &= check_rgb565_fullscreen( CyberGfxBase );
        }
        SDL_Quit( );
    }
    if ( CyberGfxBase )
    {
        CloseLibrary( CyberGfxBase );
    }
    puts( ok ? "PASS classic SDL APIs" : "FAIL classic SDL APIs" );
    return ok ? 0 : 1;
}
