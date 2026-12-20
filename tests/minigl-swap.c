// Distinguish frame latency from correct presentation of a static scene.
#include <SDL/SDL.h>
#include <SDL/SDL_opengl.h>
#include <proto/exec.h>
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>
#include <intuition/intuition.h>
#include <stdio.h>

// Present different colors without GL readback and inspect the native client.
static int sequence( struct Library *CyberGfxBase, Uint32 flags )
{
    SDL_Surface *s = SDL_SetVideoMode( 320, 200, 16, SDL_OPENGL | flags );
    if ( !s || SDL_MiniGL_Bind( ) )
    {
        printf( "context error %s\n", SDL_GetError( ) );
        return 0;
    }
    struct Window *w = SDL_AmigaWindowAddr( );
    int ok = 1;
    printf( "flags=%lx borders=%d,%d\n", (ULONG)s->flags, w->BorderLeft, w->BorderTop );
    glViewport( 0, 0, 320, 200 );
    for ( int i = 0; i < 6; ++i )
    {
        int c = i % 3;
        glClearColor( c == 0, c == 1, c == 2, 1 );
        glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
        SDL_GL_SwapBuffers( );
        SDL_Delay( 60 );
        Uint8 rgb[4] = { 0 };
        ULONG count = ReadPixelArray( rgb, 0, 0, 4, w->RPort, 160 + w->BorderLeft,
                                      100 + w->BorderTop, 1, 1, RECTFMT_RGB );
        printf( "frame=%d expected=%c rgb=%u,%u,%u\n", i, "RGB"[c], rgb[0], rgb[1], rgb[2] );
        ok &= count == 1 && rgb[c] >= 240 && rgb[(c+1)%3] <= 12 && rgb[(c+2)%3] <= 12;
    }
    return ok;
}

// Use the shared client archive for both windowed and fullscreen checks.
int main( void )
{
    struct Library *base = OpenLibrary( "cybergraphics.library", 40 );
    int ok = 0;
    if ( base && !SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) )
    {
        SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, 16 );
        SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );
        ok = sequence( base, 0 );
        ok &= sequence( base, SDL_FULLSCREEN );
        SDL_Quit( );
    }
    if ( base )
    {
        CloseLibrary( base );
    }
    puts( ok ? "PASS" : "FAIL" );
    return !ok;
}
