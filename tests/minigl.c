// MiniGL integration probe for classic SDL 1.2. LGPL-2.1-or-later.
#include <SDL/SDL.h>
#include <SDL/SDL_opengl.h>
#include <proto/exec.h>
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>
#include <intuition/intuition.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <proto/Picasso96.h>
#include <libraries/Picasso96.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <proto/intuition.h>

#ifdef LINK_GL
#define GL( name ) name
#define bind_gl SDL_MiniGL_Bind
#else
#define GL( name ) api.name
static struct
{
#define SDL_GL_PROC( result, name, params, args, member, call ) result (*name) params;
#include <SDL/SDL_glprocs.h>
#undef SDL_GL_PROC
} api;

// Resolve once per context, including functions called only in quality tests.
static int bind_gl( void )
{
#define SDL_GL_PROC( result, name, params, args, member, call ) \
    api.name = SDL_GL_GetProcAddress( #name ); \
    if ( !api.name ) \
    { \
        return -1; \
    }
#include <SDL/SDL_glprocs.h>
#undef SDL_GL_PROC
    return 0;
}
#endif

static volatile unsigned callbacks;

// Keep AHI active during mode changes.
static void silence( void *data, Uint8 *stream, int length )
{
    memset( stream, 0, length );
    ++callbacks;
}

// Record fragmentation separately from total system memory.
static void memory( int cycle )
{
    ULONG freeVRAM = 0, largest = 0;
    struct Library *P96Base = OpenLibrary( "Picasso96API.library", 0 );
    if ( P96Base && P96Base->lib_NegSize >= 0xba )
    {
        struct TagItem tags[] = {
            { P96BD_FreeMemory, (ULONG)&freeVRAM },
            { P96BD_LargestFreeMemory, (ULONG)&largest },
            { TAG_DONE, 0 }
        };
        p96GetBoardDataTagList( 0, tags );
    }
    if ( P96Base )
    {
        CloseLibrary( P96Base );
    }
    printf( "cycle=%d chip=%lu fast=%lu largest=%lu vram=%lu vramLargest=%lu audio=%u\n", cycle,
            AvailMem( MEMF_CHIP ), AvailMem( MEMF_FAST ), AvailMem( MEMF_LARGEST ), freeVRAM, largest, callbacks );
}

// Compare a client pixel in GL coordinates, including the window border offset.
static int sample( struct Library *CyberGfxBase, int x, int y, int r, int g, int b )
{
    Uint8 rgb[4] = { 0 };
    if ( CyberGfxBase )
    {
        struct Window *w = SDL_AmigaWindowAddr( );
        if ( !w )
        {
            return 0;
        }
        int left = w->Flags & WFLG_GIMMEZEROZERO ? 0 : w->BorderLeft;
        int top = w->Flags & WFLG_GIMMEZEROZERO ? 0 : w->BorderTop;
        if ( ReadPixelArray( rgb, 0, 0, 4, w->RPort, x + left,
                             199 - y + top, 1, 1, RECTFMT_RGB ) != 1 )
        {
            return 0;
        }
    }
    else
    {
        GL( glReadPixels )( x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgb );
    }
    // Classic MiniGL stores RGBA textures with four bits per channel.
    int tolerance = !r && g == 255 ? 16 : 12;
    int ok = abs( rgb[0] - r ) <= tolerance && abs( rgb[1] - g ) <= tolerance && abs( rgb[2] - b ) <= tolerance;
    if ( !ok )
    {
        printf( "mismatch %s %d,%d got=%u,%u,%u expected=%d,%d,%d\n",
                CyberGfxBase ? "RPort" : "GL", x, y, rgb[0], rgb[1], rgb[2], r, g, b );
    }
    return ok;
}

// Verify depth overlap, far triangle, alpha mask, discarded texel and blended shadow.
static int quality( struct Library *base )
{
    int ok = sample( base, 160, 90, 0, 255, 0 );
    ok &= sample( base, 230, 60, 255, 0, 0 );
    ok &= sample( base, 40, 180, 0, 255, 255 );
    ok &= sample( base, 100, 180, 255, 255, 255 );
    ok &= sample( base, 270, 180, 127, 127, 127 );
    return ok;
}

// Draw the near triangle first so the far one tests the Z buffer.
static void draw( int indexed )
{
    static const GLfloat identity[16] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1 };
    static const GLfloat vertices[] = { -.8f,-.8f,-.5f, .4f,-.8f,-.5f, -.2f,.6f,-.5f };
    static const GLfloat uv[] = { .1f,.1f, .2f,.1f, .1f,.2f };
    GL( glViewport )( 0, 0, 320, 200 );
    GL( glMatrixMode )( GL_PROJECTION );
    GL( glLoadIdentity )( );
    GL( glMatrixMode )( GL_MODELVIEW );
    GL( glLoadMatrixf )( identity );
    GL( glClearColor )( 1, 1, 1, 1 );
    GL( glDepthMask )( GL_TRUE );
    GL( glClear )( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
    GL( glEnable )( GL_DEPTH_TEST );
    GL( glEnable )( GL_TEXTURE_2D );
    GL( glDepthFunc )( GL_LESS );
    GL( glColor4f )( 1, 1, 1, 1 );
    GL( glEnableClientState )( GL_TEXTURE_COORD_ARRAY );
    GL( glEnableClientState )( GL_VERTEX_ARRAY );
    GL( glVertexPointer )( 3, GL_FLOAT, 0, vertices );
    GL( glTexCoordPointer )( 2, GL_FLOAT, 0, uv );
    if ( indexed )
    {
        static const Uint16 indices[] = { 0, 1, 2 };
        GL( glDrawElements )( GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, indices );
    }
    else
    {
        GL( glDrawArrays )( GL_TRIANGLES, 0, 3 );
    }
    GL( glDisableClientState )( GL_VERTEX_ARRAY );
    GL( glDisableClientState )( GL_TEXTURE_COORD_ARRAY );
    GL( glDisable )( GL_TEXTURE_2D );
    GL( glColor4f )( 1, 0, 0, 1 );
    GL( glBegin )( GL_TRIANGLES );
    GL( glVertex4f )( -.4f, -.8f, .5f, 1 );
    GL( glVertex4f )( .8f, -.8f, .5f, 1 );
    GL( glVertex4f )( .2f, .6f, .5f, 1 );
    GL( glEnd )( );
    GL( glDisable )( GL_DEPTH_TEST );
    GL( glEnable )( GL_BLEND );
    GL( glBlendFunc )( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
    GL( glColor4f )( 0, 0, 0, .5f );
    GL( glBegin )( GL_TRIANGLE_FAN );
    GL( glVertex3f )( .4f, .65f, 0 );
    GL( glVertex3f )( .9f, .65f, 0 );
    GL( glVertex3f )( .9f, .95f, 0 );
    GL( glVertex3f )( .4f, .95f, 0 );
    GL( glEnd )( );
    GL( glDisable )( GL_BLEND );
    GL( glEnable )( GL_ALPHA_TEST );
    GL( glAlphaFunc )( GL_GREATER, .5f );
    GL( glEnable )( GL_TEXTURE_2D );
    GL( glColor4f )( 1, 1, 1, 1 );
    GL( glBegin )( GL_TRIANGLE_FAN );
    GL( glTexCoord2f )( 0, 0 );
    GL( glVertex3f )( -.9f, .65f, 0 );
    GL( glTexCoord2f )( 1, 0 );
    GL( glVertex3f )( -.2f, .65f, 0 );
    GL( glTexCoord2f )( 1, 1 );
    GL( glVertex3f )( -.2f, .95f, 0 );
    GL( glTexCoord2f )( 0, 1 );
    GL( glVertex3f )( -.9f, .95f, 0 );
    GL( glEnd )( );
    GL( glDisable )( GL_TEXTURE_2D );
    GL( glDisable )( GL_ALPHA_TEST );
}

// Recreate the atlas and test the presentation separately from readback.
static int scene( struct Library *base )
{
    if ( bind_gl( ) || SDL_GL_GetProcAddress( "glUnknownSDL" ) || !*SDL_GetError( ) )
    {
        return 0;
    }
    SDL_ClearError( );
    int z = -1, db = -1;
    SDL_GL_GetAttribute( SDL_GL_DEPTH_SIZE, &z );
    SDL_GL_GetAttribute( SDL_GL_DOUBLEBUFFER, &db );
    printf( "context depth=%d double=%d\n", z, db );
    SDL_ClearError( );
    Uint32 *atlas = malloc( 512 * 512 * sizeof( *atlas ) );
    if ( !atlas )
    {
        return 0;
    }
    for ( int i = 0; i < 512 * 512; ++i )
    {
        atlas[i] = (i&256) ? 0xff00ff00 : (i < 512 * 128 ? 0x00ff00ff : 0x00ffffff);
    }
    GLuint texture = 0;
    GL( glGenTextures )( 1, &texture );
    GL( glBindTexture )( GL_TEXTURE_2D, texture );
    GL( glTexParameteri )( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
    GL( glTexParameteri )( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
    GL( glTexImage2D )( GL_TEXTURE_2D, 0, GL_RGBA, 512, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas );
    draw( 0 );
    SDL_GL_SwapBuffers( );
    draw( 1 );
    int ok = quality( NULL );
    SDL_GL_SwapBuffers( );
    SDL_Delay( 40 );
    ok &= quality( base );
    Uint32 start = SDL_GetTicks( ), swaps = 0;
    for ( int i = 0; i < 8; ++i )
    {
        SDL_Event event;
        while ( SDL_PollEvent( &event ) )
        {
            if ( event.type == SDL_KEYDOWN || event.type == SDL_ACTIVEEVENT || event.type == SDL_MOUSEBUTTONDOWN )
            {
                printf( "event=%d\n", event.type );
            }
        }
        draw( i & 1 );
        Uint32 before = SDL_GetTicks( );
        SDL_GL_SwapBuffers( );
        swaps += SDL_GetTicks( ) - before;
    }
    GL( glDeleteTextures )( 1, &texture );
    free( atlas );
    GLenum error = GL( glGetError )( );
    printf( "8 frames ms=%lu swap_ms=%lu glError=%x\n", (ULONG)(SDL_GetTicks( )-start), (ULONG)swaps, error );
    return ok && !error && texture;
}

// Present a software frame and verify that it reaches the same client area.
static int software( struct Library *base )
{
    SDL_Surface *s = SDL_SetVideoMode( 320, 200, 16, SDL_SWSURFACE );
    if ( !s || (s->flags&SDL_OPENGL) )
    {
        return 0;
    }
    for ( int i = 0; i < 4; ++i )
    {
        if ( SDL_FillRect( s, NULL, SDL_MapRGB( s->format, 0, 0, 255 ) ) || SDL_Flip( s ) )
        {
            return 0;
        }
    }
    printf( "software bpp=%d pitch=%d\n", s->format->BitsPerPixel, s->pitch );
    return sample( base, 160, 100, 0, 0, 255 );
}

// Time only presentation of the same prefilled direct RTG surface on both builds.
static int present( struct Library *base )
{
    SDL_Surface *s = SDL_SetVideoMode( 320, 200, 32, SDL_FULLSCREEN | SDL_HWSURFACE );
    if ( !s || !(s->flags&SDL_HWSURFACE) || SDL_FillRect( s, NULL, SDL_MapRGB( s->format, 0, 0, 255 ) ) )
    {
        return 0;
    }
    memory( 1 );
    Uint32 start = SDL_GetTicks( );
    for ( int i = 0; i < 500; ++i )
    {
        if ( SDL_Flip( s ) )
        {
            return 0;
        }
    }
    printf( "500 flips ms=%lu flags=%lx bpp=%d pitch=%d\n", (ULONG)(SDL_GetTicks( )-start),
            (ULONG)s->flags, s->format->BitsPerPixel, s->pitch );
    if ( !sample( base, 160, 100, 0, 0, 255 ) || !software( base ) )
    {
        return 0;
    }
    s = SDL_GetVideoSurface( );
    memory( 2 );
    start = SDL_GetTicks( );
    for ( int i = 0; i < 500; ++i )
    {
        if ( SDL_Flip( s ) )
        {
            return 0;
        }
    }
    printf( "500 window flips ms=%lu\n", (ULONG)(SDL_GetTicks( )-start) );
    return sample( base, 160, 100, 0, 0, 255 );
}

// Require the native focus change to reach the GL client's SDL queue.
static int focus( int gain )
{
    for ( int i = 0; i < 50; ++i )
    {
        SDL_Event e;
        while ( SDL_PollEvent( &e ) )
        {
            if ( e.type == SDL_ACTIVEEVENT && (e.active.state&SDL_APPINPUTFOCUS) && e.active.gain == gain )
            {
                return 1;
            }
        }
        SDL_Delay( 10 );
    }
    return 0;
}

// Inject a key and a mouse click through input.device after activation.
static int input( struct IntuitionBase *IntuitionBase, struct IOStdReq *request )
{
    struct Window *w = SDL_AmigaWindowAddr( );
    struct Window *other = OpenWindowTags( NULL, WA_PubScreen, (ULONG)w->WScreen,
                                           WA_Width, 48, WA_Height, 48, TAG_END );
    if ( !other )
    {
        return 0;
    }
    SDL_Event e;
    while ( SDL_PollEvent( &e ) )
    {
    }
    ActivateWindow( other );
    int lost = focus( 0 );
    ActivateWindow( w );
    int gained = focus( 1 );
    CloseWindow( other );
    SDL_WarpMouse( 100, 80 );
    SDL_Delay( 50 );
    int key = 0, click = 0;
    for ( int i = 0; i < 4; ++i )
    {
        struct InputEvent raw = { 0 };
        raw.ie_Class = i < 2 ? IECLASS_RAWKEY : IECLASS_RAWMOUSE;
        raw.ie_Code = (i < 2 ? 0x20 : IECODE_LBUTTON) | ((i&1) ? IECODE_UP_PREFIX : 0);
        raw.ie_Qualifier = i < 2 ? 0 : IEQUALIFIER_RELATIVEMOUSE;
        request->io_Command = IND_WRITEEVENT;
        request->io_Length = sizeof( raw );
        request->io_Data = &raw;
        int error = DoIO( (struct IORequest *)request );
        request->io_Data = NULL;
        if ( error )
        {
            return 0;
        }
        SDL_Delay( 30 );
        while ( SDL_PollEvent( &e ) )
        {
            if ( (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) && e.key.keysym.sym == SDLK_a )
            {
                key |= e.type == SDL_KEYDOWN ? 1 : 2;
            }
            if ( (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP) &&
                 e.button.x == 100 && e.button.y == 80 && e.button.button == SDL_BUTTON_LEFT )
            {
                click |= e.type == SDL_MOUSEBUTTONDOWN ? 1 : 2;
            }
        }
    }
    printf( "lost=%d gained=%d key=%d click=%d\n", lost, gained, key, click );
    return lost && gained && key == 3 && click == 3;
}

// Own all native bases and IO resources used directly by this client.
static int check_input( void )
{
    struct IntuitionBase *intuition = (struct IntuitionBase *)OpenLibrary( "intuition.library", 39 );
    struct MsgPort *port = CreateMsgPort( );
    struct IOStdReq *request = port ? CreateIORequest( port, sizeof( *request ) ) : NULL;
    int ok = 0;
    if ( intuition && request && !OpenDevice( "input.device", 0, (struct IORequest *)request, 0 ) )
    {
        ok = input( intuition, request );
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
    if ( intuition )
    {
        CloseLibrary( (struct Library *)intuition );
    }
    return ok;
}

// Check the clipped tile edges, alpha, untouched background and restored GL transform.
static int overlay_pixels( struct Library *base )
{
    int ok = sample( base, 8, 193, 0, 255, 0 );
    ok &= sample( base, 84, 150, 0, 255, 0 );
    ok &= sample( base, 86, 150, 0, 255, 0 );
    ok &= sample( base, 102, 150, 0, 0, 255 );
    ok &= sample( base, 60, 170, 0, 0, 255 );
    ok &= sample( base, 145, 150, 128, 0, 128 );
    ok &= sample( base, 240, 100, 255, 0, 0 );
    return ok;
}

// A full update spans twenty tiles. Adjacent columns must never reuse stale pixels.
static int bands( struct Library *base, SDL_Surface *s )
{
    const Uint32 colors[] = { 0xff0000ff, 0x00ff00ff, 0x0000ffff, 0xffff00ff, 0xff00ffff };
    for ( int i = 0; i < 5; ++i )
    {
        SDL_Rect band = { i * 64, 0, 64, 200 };
        if ( SDL_FillRect( s, &band, colors[i] ) )
        {
            return 0;
        }
    }
    for ( int frame = 0; frame < 2; ++frame )
    {
        if ( SDL_Flip( s ) )
        {
            return 0;
        }
        SDL_GL_SwapBuffers( );
    }
    SDL_Delay( 60 );
    int ok = 1;
    for ( int i = 0; i < 5; ++i )
    {
        // The midpoint covers both RGBA4444 (240) and RGBA8888 (255).
        Uint32 color = colors[i] & 0xf8f8f800;
        for ( int j = 0; j < 4; ++j )
        {
            ok &= sample( base, 32 + i * 64, 196 - j * 64, color >> 24, (color>>16)&255, (color>>8)&255 );
        }
    }
    return ok;
}

// Draw the same frame twice so the presentation probe also works on QuarkTex.
static int overlay( struct Library *base, Uint32 flags )
{
    SDL_Surface *s = SDL_SetVideoMode( 320, 200, 16, SDL_OPENGLBLIT | flags );
    if ( !s || !s->pixels || (s->flags&SDL_OPENGLBLIT) != SDL_OPENGLBLIT ||
         s->format->BitsPerPixel != 32 || s->pitch < 1280 || bind_gl( ) )
    {
        return 0;
    }
    printf( "overlay flags=%lx pitch=%u\n", (ULONG)s->flags, s->pitch );
    if ( !bands( base, s ) )
    {
        return 0;
    }
    SDL_Rect hole = { 50, 20, 20, 20 };
    SDL_Rect rects[] = { { -6, -7, 24, 25 }, { 21, 14, 80, 60 }, { 400, 0, 10, 10 }, { 130, 30, 30, 30 } };
    if ( SDL_FillRect( s, NULL, 0x00ff00ff ) || SDL_FillRect( s, &hole, 0xff000000 ) ||
         SDL_FillRect( s, &rects[3], 0xff000080 ) )
    {
        return 0;
    }
    for ( int i = 0; i < 2; ++i )
    {
        GL( glClearColor )( 0, 0, 1, 1 );
        GL( glClear )( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
        GL( glMatrixMode )( GL_MODELVIEW );
        GL( glLoadIdentity )( );
        GL( glTranslatef )( .5f, 0, 0 );
        GL( glColor3f )( 1, 0, 0 );
        SDL_GL_Lock( );
        SDL_GL_UpdateRects( 1, rects );
        SDL_UpdateRects( s, 3, rects + 1 );
        SDL_GL_Unlock( );
        GL( glBegin )( GL_TRIANGLES );
        GL( glVertex2f )( -.2f, -.3f );
        GL( glVertex2f )( .2f, -.3f );
        GL( glVertex2f )( 0, .3f );
        GL( glEnd )( );
        if ( i && !overlay_pixels( NULL ) )
        {
            return 0;
        }
        SDL_GL_SwapBuffers( );
    }
    SDL_Delay( 60 );
    GLenum error = GL( glGetError )( );
    printf( "overlay glError=%x\n", error );
    return overlay_pixels( base ) && !error;
}

// Exercise explicit errors, same-process fallback and repeated context changes.
static int run( struct Library *base, const char *mode, const char *path )
{
    int cycles = !strcmp( mode, "cycles" );
    if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER | (cycles ? SDL_INIT_AUDIO : 0) ) )
    {
        return 0;
    }
    if ( !strcmp( mode, "no-blit" ) )
    {
        SDL_ClearError( );
        if ( SDL_SetVideoMode( 320, 200, 16, SDL_OPENGLBLIT ) || !*SDL_GetError( ) )
        {
            return 0;
        }
        printf( "BLIT unavailable: %s\n", SDL_GetError( ) );
        return software( base );
    }
    if ( !strcmp( mode, "blit" ) )
    {
        SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );
        SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, 16 );
        return overlay( base, 0 ) && overlay( base, SDL_FULLSCREEN ) && software( base );
    }
    if ( !strcmp( mode, "software" ) )
    {
        return software( base );
    }
    if ( !strcmp( mode, "present" ) )
    {
        return present( base );
    }
    if ( !strcmp( mode, "errors" ) )
    {
        if ( SDL_GL_LoadLibrary( "RAM:missing-minigl.library" ) >= 0 )
        {
            return 0;
        }
        printf( "rejected path: %s\n", SDL_GetError( ) );
        return software( base );
    }
    if ( cycles )
    {
        SDL_AudioSpec spec = { 22050, AUDIO_S16SYS, 2, 0, 512, 0, 0, silence, NULL };
        if ( SDL_OpenAudio( &spec, NULL ) || !software( base ) )
        {
            return 0;
        }
        SDL_PauseAudio( 0 );
    }
    SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, 16 );
    SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );
    if ( path && SDL_GL_LoadLibrary( path ) )
    {
        return 0;
    }
    int ok = 1;
    unsigned previous = 0;
    for ( int i = 0; i < (cycles ? 10 : 1); ++i )
    {
        for ( int j = 0; j < (cycles ? 3 : 1); ++j )
        {
            Uint32 flags = SDL_OPENGL | (j == 1 ? SDL_FULLSCREEN : 0);
            SDL_Surface *s = SDL_SetVideoMode( 320, 200, 16, flags );
            if ( !s )
            {
                printf( "GL unavailable: %s\n", SDL_GetError( ) );
                return !strcmp( mode, "auto" ) && software( base );
            }
            if ( (s->flags&flags) != flags )
            {
                return 0;
            }
            if ( !strcmp( mode, "input" ) )
            {
                ok &= check_input( );
            }
            ok &= scene( base );
        }
        if ( cycles && !software( base ) )
        {
            return 0;
        }
        if ( cycles && callbacks == previous )
        {
            puts( "Audio callback stalled" );
            ok = 0;
        }
        previous = callbacks;
        memory( i + 1 );
    }
    return ok && (!cycles || callbacks);
}

// Use one binary for all drivers and fallback policies.
int main( int argc, char **argv )
{
    setbuf( stdout, NULL );
    struct Library *base = OpenLibrary( "cybergraphics.library", 40 );
    if ( !base || argc < 2 )
    {
        return 1;
    }
    printf( "mode=%s\n", argv[1] );
    memory( 0 );
    int ok = run( base, argv[1], argc > 2 ? argv[2] : NULL );
    if ( !ok )
    {
        printf( "error=%s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    if ( !strcmp( argv[1], "cycles" ) )
    {
        ok &= run( base, "opengl", NULL );
        SDL_Quit( );
    }
    memory( -1 );
    CloseLibrary( base );
    puts( ok ? "PASS" : "FAIL" );
    return !ok;
}
