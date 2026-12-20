#include <SDL/SDL.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>
#include <intuition/intuition.h>
#include <stdio.h>
#include <stdlib.h>

// Verify two complementary patterns on the actual RTG bitmap.
int main( int argc, char **argv )
{
    if ( argc != 3 || SDL_Init( SDL_INIT_VIDEO ) < 0 )
    {
        return 20;
    }
    int bits = atoi( argv[1] ), full = atoi( argv[2] );
    SDL_Surface *s = SDL_SetVideoMode( 320, 256, bits, full ? SDL_FULLSCREEN : SDL_SWSURFACE );
    struct Window *w = SDL_AmigaWindowAddr( );
    struct GfxBase *GfxBase = (struct GfxBase *)OpenLibrary( "graphics.library", 0 );
    struct Library *CyberGfxBase = OpenLibrary( "cybergraphics.library", 0 );
    if ( !s || !w || !GfxBase || !CyberGfxBase || s->format->BitsPerPixel != bits ||
         !!(s->flags & SDL_FULLSCREEN) != full || s->w != 320 || s->h != 256 )
    {
        return 20;
    }
    SDL_ShowCursor( SDL_DISABLE );
    SDL_Color pal[2] = { { 255, 0, 0, 0 }, { 0, 0, 255, 0 } };
    if ( bits == 8 )
    {
        SDL_SetColors( s, pal, 21, 2 );
    }
    unsigned errors = 0;
    ULONG fmt = GetCyberMapAttr( w->RPort->BitMap, CYBRMATTR_PIXFMT );
    for ( int pass = 0; pass < 2; ++pass )
    {
        for ( int y = 0; y < 256; ++y )
        {
            int i = (y + pass) & 1;
            SDL_Rect r = { 0, y, 320, 1 };
            Uint32 pixel = bits == 8 ? 21 + i : SDL_MapRGB( s->format, pal[i].r, 0, pal[i].b );
            if ( SDL_FillRect( s, &r, pixel ) < 0 )
            {
                return 20;
            }
        }
        if ( pass )
        {
            SDL_UpdateRect( s, 0, 0, 0, 0 );
        }
        else if ( SDL_Flip( s ) < 0 )
        {
            return 20;
        }
        ULONG lut[768];
        if ( fmt == PIXFMT_LUT8 )
        {
            GetRGB32( w->WScreen->ViewPort.ColorMap, 0, 256, lut );
        }
        for ( int y = 0; y < 256; ++y )
        {
            Uint8 row[960];
            if ( fmt != PIXFMT_LUT8 && ReadPixelArray( row, 0, 0, 960, w->RPort, 0, y, 320, 1, RECTFMT_RGB ) != 320 )
            {
                return 20;
            }
            int blue = (y + pass) & 1;
            int high = bits == 16 ? 248 : 255;
            for ( int x = 0; x < 320; ++x )
            {
                Uint8 *p = row + x * 3;
                if ( fmt == PIXFMT_LUT8 )
                {
                    ULONG pen = ReadPixel( w->RPort, x, y );
                    if ( pen >= 256 )
                    {
                        return 20;
                    }
                    for ( int c = 0; c < 3; ++c )
                    {
                        p[c] = lut[pen * 3 + c] >> 24;
                    }
                }
                errors += p[0] != (blue ? 0 : high) || p[1] || p[2] != (blue ? high : 0);
            }
        }
    }
    printf( "%s bits=%d full=%d fmt=%lu Flip+UpdateRect pixels=163840 errors=%u\n",
            errors ? "FAIL" : "PASS", bits, full, fmt, errors );
    CloseLibrary( CyberGfxBase );
    CloseLibrary( (struct Library *)GfxBase );
    SDL_Quit( );
    return errors ? 20 : 0;
}
