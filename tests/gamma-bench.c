/* SDL12-RTG, LGPL-2.1-or-later. Windowed RTG gamma presentation benchmark. */
#include <SDL/SDL.h>
#include <cybergraphx/cybergraphics.h>
#include <proto/cybergraphics.h>
#include <proto/exec.h>
#include <intuition/intuition.h>
#include <stdio.h>

// Time repeated updates of one rectangle, allowing the millisecond clock to settle.
static double measure( SDL_Surface *screen, int w, int h )
{
    unsigned updates = 0;
    unsigned batch = w <= 32 ? 32 : 1;
    Uint32 elapsed;
    SDL_UpdateRect( screen, 0, 0, w, h );
    Uint32 start = SDL_GetTicks( );
    do
    {
        for ( unsigned i = 0; i < batch; ++i )
        {
            SDL_UpdateRect( screen, 0, 0, w, h );
        }
        updates += batch;
        elapsed = SDL_GetTicks( ) - start;
    }
    while ( elapsed < 200 || updates < 4 );
    return (double)elapsed / updates;
}

// Compare interleaved neutral and inverted red ramps on an already drawn image.
static int run_mode( struct Library *CyberGfxBase, int bpp )
{
    SDL_Surface *s = SDL_SetVideoMode( 640, 480, bpp, SDL_SWSURFACE );
    if ( !s || s->format->BitsPerPixel != bpp )
    {
        return 0;
    }
    struct Window *win = SDL_AmigaWindowAddr( );
    Uint16 neutral[256], inverted[256];
    for ( int i = 0; i < 256; ++i )
    {
        neutral[i] = i * 257;
        inverted[i] = (255-i) * 257;
        SDL_Rect stripe = { 2*i, 0, 2, s->h };
        SDL_FillRect( s, &stripe, SDL_MapRGB( s->format, i, 255-i, i^127 ) );
    }
    printf( "MODE %dx%d client=%d display=%lu flags=%lx\n", s->w, s->h, bpp,
            GetCyberMapAttr( win->RPort->BitMap, CYBRMATTR_DEPTH ), (unsigned long)s->flags );
    SDL_Rect probe = { 4, 4, 1, 1 };
    for ( int round = 0; round < 5; ++round )
    {
        for ( int step = 0; step < 2; ++step )
        {
            int active = (round+step) % 2;
            if ( SDL_SetGammaRamp( active ? inverted : neutral, neutral, neutral ) < 0 )
            {
                return 0;
            }
            SDL_FillRect( s, &probe, SDL_MapRGB( s->format, 255, 0, 0 ) );
            SDL_UpdateRect( s, 0, 0, 32, 32 );
            ULONG red = ReadRGBPixel( win->RPort, 4, 4 ) & 0xffffff;
            SDL_FillRect( s, &probe, 0 );
            SDL_UpdateRect( s, 0, 0, 32, 32 );
            ULONG black = ReadRGBPixel( win->RPort, 4, 4 ) & 0xffffff;
            ULONG mask = bpp == 16 ? 0xf8ffff : 0xffffff;
            if ( (red & mask) != (active ? 0 : (0xff0000 & mask)) ||
                 (black & mask) != (active ? (0xff0000 & mask) : 0) )
            {
                printf( "Pixel verification failed: %06lx %06lx\n", red, black );
                return 0;
            }
            double full = measure( s, 640, 480 );
            double small = measure( s, 32, 32 );
            printf( "SAMPLE %d %d %d %.6f %.6f\n", bpp, round, active, full, small );
            fflush( stdout );
        }
    }
    return SDL_SetGammaRamp( neutral, neutral, neutral ) == 0;
}

// Run both client depths against the current Workbench screen.
int main( void )
{
    struct Library *CyberGfxBase = OpenLibrary( "cybergraphics.library", 0 );
    int ok = CyberGfxBase && SDL_Init( SDL_INIT_VIDEO ) == 0;
    if ( ok )
    {
        SDL_ShowCursor( SDL_DISABLE );
        ok = run_mode( CyberGfxBase, 32 ) && run_mode( CyberGfxBase, 16 );
        SDL_Quit( );
    }
    if ( CyberGfxBase )
    {
        CloseLibrary( CyberGfxBase );
    }
    puts( ok ? "PASS gamma presentation benchmark" : "FAIL gamma presentation benchmark" );
    return ok ? 0 : 1;
}
