/* Screen page and presentation tests. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <proto/exec.h>
#include <proto/cybergraphics.h>
#include <proto/graphics.h>
#include <cybergraphx/cybergraphics.h>
#include <intuition/intuition.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The screen RastPort follows the installed bitmap even when a window retains its old one.
static int visible( struct Library *CyberGfxBase, struct GfxBase *GfxBase,
                    SDL_Surface *s, struct Screen *sc, int colour )
{
    if ( sc->ViewPort.RasInfo->BitMap != sc->RastPort.BitMap )
    {
        return 0;
    }
    if ( s->format->BitsPerPixel == 8 )
    {
        return ReadPixel( &sc->RastPort, 13, 9 ) == (ULONG)colour;
    }
    Uint8 rgb[3];
    return ReadPixelArray( rgb, 0, 0, 3, &sc->RastPort, 13, 9, 1, 1, RECTFMT_RGB ) == 1 &&
           rgb[0] == (colour == 1 ? 255 : 0) && !rgb[1] && rgb[2] == (colour == 2 ? 255 : 0);
}

// A flip must change the actual front bitmap. The other page keeps the previous frame.
static int verify( struct Library *CyberGfxBase, struct GfxBase *GfxBase, SDL_Surface *s )
{
    struct Screen *sc = SDL_AmigaWindowAddr( )->WScreen;
    struct BitMap *pages[2] = { sc->RastPort.BitMap, NULL };
    Uint32 ink[3] = { 0, 1, 2 };
    if ( s->format->BitsPerPixel == 32 )
    {
        ink[1] = SDL_MapRGB( s->format, 255, 0, 0 );
        ink[2] = SDL_MapRGB( s->format, 0, 0, 255 );
    }
    for ( int i = 0; i < 9; ++i )
    {
        int now = 1 + (i & 1);
        int old = i ? 3 - now : 0;
        if ( SDL_LockSurface( s ) )
        {
            return 0;
        }
        Uint8 *p = (Uint8 *)s->pixels + 9 * s->pitch + 13 * s->format->BytesPerPixel;
        Uint32 back = s->format->BitsPerPixel == 8 ? *p : *(Uint32 *)p;
        int locked = i || SDL_Flip( s ) < 0;
        SDL_UnlockSurface( s );
        SDL_ClearError( );
        if ( !locked || back != (i < 2 ? 0 : ink[now]) || SDL_FillRect( s, NULL, ink[now] ) ||
             !visible( CyberGfxBase, GfxBase, s, sc, old ) || SDL_Flip( s ) ||
             !visible( CyberGfxBase, GfxBase, s, sc, now ) )
        {
            printf( "FAIL frame=%d back=%08lx locked=%d\n", i, (unsigned long)back, locked );
            return 0;
        }
        if ( !i )
        {
            pages[1] = sc->RastPort.BitMap;
        }
        if ( pages[0] == pages[1] || pages[(i+1)&1] != sc->RastPort.BitMap )
        {
            return 0;
        }
    }
    puts( "PASS two alternating pages, locked flip refused and old frames preserved" );
    return 1;
}

// Compare presentation alone and copying an externally rendered frame before presenting.
static int measure( SDL_Surface *s, int copy )
{
    int row = s->w * s->format->BytesPerPixel;
    Uint8 *frame = malloc( row * s->h );
    if ( !frame )
    {
        return 0;
    }
    for ( int i = 0; i < row * s->h; ++i )
    {
        frame[i] = i ^ (i >> 10);
    }
    int ok = 1;
    unsigned n = 0;
    Uint32 start = SDL_GetTicks( );
    Uint32 elapsed;
    do
    {
        if ( copy )
        {
            if ( SDL_LockSurface( s ) )
            {
                ok = 0;
                break;
            }
            if ( row == s->pitch )
            {
                memcpy( s->pixels, frame, row * s->h );
            }
            else
            {
                for ( int y = 0; y < s->h; ++y )
                {
                    memcpy( (Uint8 *)s->pixels + y * s->pitch, frame + y * row, row );
                }
            }
            SDL_UnlockSurface( s );
        }
        if ( s->flags & SDL_HWSURFACE )
        {
            ok = !SDL_Flip( s );
        }
        else
        {
            SDL_UpdateRect( s, 0, 0, 0, 0 );
        }
        ++n;
        elapsed = SDL_GetTicks( ) - start;
    }
    while ( ok && (elapsed < 250 || n < 4) );
    free( frame );
    if ( ok )
    {
        printf( "TIME %s %u %lu\n", copy ? "copy_present" : "present", n, (unsigned long)elapsed );
    }
    return ok;
}

// Recreate the mode on the same SDL device, including transitions away from active pages.
static int mode( struct Library *CyberGfxBase, struct GfxBase *GfxBase, int w, int h,
                 int bits, Uint32 flags, int bench )
{
    SDL_Surface *s = SDL_SetVideoMode( w, h, bits, flags );
    struct Window *win = s ? SDL_AmigaWindowAddr( ) : NULL;
    if ( !win || s->format->BitsPerPixel != bits || s->w != w || s->h != h ||
         (s->flags & SDL_FULLSCREEN) != (flags & SDL_FULLSCREEN) )
    {
        return 0;
    }
    SDL_ShowCursor( SDL_DISABLE );
    printf( "MODE %d %d %d %08lx %08lx %d %d %d\n", w, h, bits, (unsigned long)flags,
            (unsigned long)s->flags, s->pitch, win->WScreen->Width, win->WScreen->Height );
    fflush( stdout );
    if ( (bits != 8 && (s->flags & SDL_HWPALETTE)) ||
         ((flags & SDL_HWSURFACE) && !(s->flags & SDL_HWSURFACE)) )
    {
        return 0;
    }
    if ( s->flags & SDL_DOUBLEBUF )
    {
        if ( !(flags & SDL_DOUBLEBUF) || !(s->flags & SDL_HWSURFACE) ||
             !(s->flags & SDL_FULLSCREEN) || !verify( CyberGfxBase, GfxBase, s ) )
        {
            return 0;
        }
    }
    else if ( (flags & SDL_DOUBLEBUF) && (bits == 32 || bits == 8) &&
              (flags & SDL_FULLSCREEN) && win->WScreen->Width == w && win->WScreen->Height == h )
    {
        return 0;
    }
    return !bench || (measure( s, 0 ) && measure( s, 1 ));
}

// Exercise the native RTG modes and both software and hardware fallbacks.
int main( int argc, char **argv )
{
    const int modes[][3] = { { 320, 256, 32 }, { 640, 480, 32 }, { 320, 200, 8 },
                              { 320, 256, 8 }, { 320, 256, 16 } };
    const Uint32 flags[] = { SDL_FULLSCREEN, SDL_FULLSCREEN | SDL_HWSURFACE,
                             SDL_FULLSCREEN | SDL_HWSURFACE | SDL_DOUBLEBUF };
    int reverse = argc > 1 && !strcmp( argv[1], "--reverse" );
    int bench = reverse || (argc > 1 && !strcmp( argv[1], "--bench" ));
    struct Library *CyberGfxBase = OpenLibrary( "cybergraphics.library", 40 );
    struct GfxBase *GfxBase = (struct GfxBase *)OpenLibrary( "graphics.library", 39 );
    int ok = CyberGfxBase && GfxBase && !SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER );
    for ( unsigned i = 0; ok && i < SDL_arraysize( modes ); ++i )
    {
        for ( int k = 0; ok && k < 3; ++k )
        {
            ok = mode( CyberGfxBase, GfxBase, modes[i][0], modes[i][1], modes[i][2],
                       flags[reverse ? 2 - k : k], bench );
        }
    }
    for ( int i = 0; ok && i < 2; ++i )
    {
        ok = mode( CyberGfxBase, GfxBase, 320, 256, 32, flags[2], 0 );
    }
    ok = ok && mode( CyberGfxBase, GfxBase, 320, 256, 32, SDL_HWSURFACE | SDL_DOUBLEBUF, 0 ) &&
         mode( CyberGfxBase, GfxBase, 320, 256, 32, SDL_SWSURFACE, 0 );
    if ( !ok )
    {
        printf( "FAIL page flip %s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    if ( GfxBase )
    {
        CloseLibrary( (struct Library *)GfxBase );
    }
    if ( CyberGfxBase )
    {
        CloseLibrary( CyberGfxBase );
    }
    if ( ok )
    {
        puts( "PASS page flip" );
    }
    return ok ? 0 : 10;
}
