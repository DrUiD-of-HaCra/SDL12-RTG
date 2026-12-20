/* Software YUV overlay checks for a true-colour Workbench. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <proto/exec.h>
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>
#include <intuition/intuition.h>
#include <stdio.h>
#include <string.h>

enum { WIDTH = 16, HEIGHT = 12, CLIENT_W = 63, CLIENT_H = 40 };

// Use a changing luma pattern and distinct U and V to catch reversed planes.
static Uint8 luma( int x, int y )
{
    return 40 + x * 5 + y * 7;
}

// Write identical samples in both planar layouts and all three packed layouts.
static void samples( SDL_Overlay *o )
{
    for ( int y = 0; y < HEIGHT; ++y )
    {
        Uint8 *p = o->pixels[0] + y * o->pitches[0];
        for ( int x = 0; x < WIDTH; x += 2 )
        {
            Uint8 a = luma( x, y );
            Uint8 b = luma( x + 1, y );
            if ( o->planes == 3 )
            {
                *p++ = a;
                *p++ = b;
            }
            else if ( o->format == SDL_UYVY_OVERLAY )
            {
                *p++ = 112;
                *p++ = a;
                *p++ = 160;
                *p++ = b;
            }
            else
            {
                *p++ = a;
                *p++ = o->format == SDL_YUY2_OVERLAY ? 112 : 160;
                *p++ = b;
                *p++ = o->format == SDL_YUY2_OVERLAY ? 160 : 112;
            }
        }
    }
    if ( o->planes == 3 )
    {
        int u = o->format == SDL_IYUV_OVERLAY ? 1 : 2;
        for ( int y = 0; y < HEIGHT / 2; ++y )
        {
            memset( o->pixels[u] + y * o->pitches[u], 112, WIDTH / 2 );
            memset( o->pixels[3 - u] + y * o->pitches[3 - u], 160, WIDTH / 2 );
        }
    }
}

// Verify colours, sampling and untouched margins directly in the window.
static int check( struct Library *CyberGfxBase, SDL_Surface *s, SDL_Overlay *o, SDL_Rect dest )
{
    struct Window *w = SDL_AmigaWindowAddr( );
    int bits = s->format->BitsPerPixel;
    if ( !w || SDL_FillRect( s, NULL, 0 ) || SDL_Flip( s ) || SDL_DisplayYUVOverlay( o, &dest ) )
    {
        return 0;
    }
    for ( int y = 0; y < CLIENT_H; ++y )
    {
        Uint8 rgb[CLIENT_W * 3];
        if ( ReadPixelArray( rgb, 0, 0, sizeof( rgb ), w->RPort, 0, y, CLIENT_W, 1, RECTFMT_RGB ) != CLIENT_W )
        {
            return 0;
        }
        for ( int x = 0; x < CLIENT_W; ++x )
        {
            int dx = x - dest.x;
            int dy = y - dest.y;
            int r = 0, g = 0, b = 0;
            if ( dx >= 0 && dx < dest.w && dy >= 0 && dy < dest.h )
            {
                int lum = luma( (dx*((WIDTH<<16)/dest.w)) >> 16, (dy*((HEIGHT<<16)/dest.h)) >> 16 );
                r = bits == 8 ? lum : lum + 44;
                g = bits == 8 ? lum : lum - 17;
                b = bits == 8 ? lum : lum - 28;
            }
            int tol = bits == 16 && r ? 7 : 0;
            Uint8 *p = rgb + x * 3;
            if ( SDL_abs( p[0] - r ) > tol || SDL_abs( p[1] - g ) > tol || SDL_abs( p[2] - b ) > tol )
            {
                printf( "FAIL bpp=%d format=%08lx size=%d x=%d y=%d rgb=%d,%d,%d expected=%d,%d,%d\n",
                        bits, (unsigned long)o->format, dest.w, x, y, p[0], p[1], p[2], r, g, b );
                return 0;
            }
        }
    }
    return 1;
}

// Test normal, doubled, non-integral and clipped output for every format.
static int overlays( struct Library *CyberGfxBase, SDL_Surface *s )
{
    if ( SDL_CreateYUVOverlay( 15, 12, SDL_YUY2_OVERLAY, s ) ||
         SDL_CreateYUVOverlay( 16, 11, SDL_IYUV_OVERLAY, s ) ||
         SDL_CreateYUVOverlay( 0, 12, SDL_YV12_OVERLAY, s ) )
    {
        return 0;
    }
    SDL_ClearError( );
    const Uint32 formats[] = { SDL_YV12_OVERLAY, SDL_IYUV_OVERLAY, SDL_YUY2_OVERLAY,
                               SDL_UYVY_OVERLAY, SDL_YVYU_OVERLAY };
    SDL_Rect rects[] = { { 6, 3, 16, 12 }, { 6, 3, 32, 24 }, { 5, 4, 25, 17 }, { -4, -2, 32, 24 } };
    for ( unsigned i = 0; i < SDL_arraysize( formats ); ++i )
    {
        SDL_Overlay *o = SDL_CreateYUVOverlay( WIDTH, HEIGHT, formats[i], s );
        if ( !o || o->planes != (i < 2 ? 3 : 1) || SDL_LockYUVOverlay( o ) )
        {
            SDL_FreeYUVOverlay( o );
            return 0;
        }
        samples( o );
        SDL_UnlockYUVOverlay( o );
        SDL_Rect empty = { -1, -1, 0, 0 };
        int ok = SDL_DisplayYUVOverlay( o, &empty ) == 0;
        for ( unsigned j = 0; ok && j < SDL_arraysize( rects ); ++j )
        {
            ok = check( CyberGfxBase, s, o, rects[j] );
        }
        SDL_FreeYUVOverlay( o );
        if ( !ok )
        {
            return 0;
        }
    }
    printf( "PASS 20 overlays bpp=%d pitch=%d\n", s->format->BitsPerPixel, s->pitch );
    fflush( stdout );
    return 1;
}

// Exercise converted pixels at each client depth.
int main( void )
{
    if ( SDL_Init( SDL_INIT_VIDEO ) )
    {
        return 10;
    }
    struct Library *CyberGfxBase = OpenLibrary( "cybergraphics.library", 40 );
    int ok = CyberGfxBase != NULL;
    for ( int bits = 32; ok && bits >= 8; bits -= 8 )
    {
        SDL_Surface *s = SDL_SetVideoMode( CLIENT_W, CLIENT_H, bits, SDL_SWSURFACE );
        SDL_ShowCursor( SDL_DISABLE );
        ok = s && s->format->BitsPerPixel == bits && overlays( CyberGfxBase, s );
    }
    if ( CyberGfxBase )
    {
        CloseLibrary( CyberGfxBase );
    }
    if ( !ok )
    {
        printf( "FAIL YUV %s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    if ( ok )
    {
        puts( "PASS YUV" );
    }
    return ok ? 0 : 10;
}
