/* SDL public API checks for classic RTG row blitters. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <exec/execbase.h>
#include <proto/exec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { XRGB, RGBX, BGRX, XBGR, RGB565 };
enum { COPY, KEY, SURFACE, PIXEL, KEY_ALPHA };
static const Uint32 masks[][3] = {
    { 0xff0000, 0xff00, 0xff },
    { 0xff000000, 0xff0000, 0xff00 },
    { 0xff00, 0xff0000, 0xff000000 },
    { 0xff, 0xff00, 0xff0000 },
    { 0xf800, 0x7e0, 0x1f }
};
static const Uint32 key = 0x1234abcd;
static int checks;

// Keep a guard before the first row and optionally shift it off an 8-byte boundary.
static Uint8 *align_row( Uint8 *p, int offset )
{
    return p + 16 - ((ULONG)p & 7) + offset;
}

// Construct a padded memory surface with explicit channel masks.
static SDL_Surface *surface( Uint8 *p, int w, int h, int pitch, int layout, int pixel )
{
    Uint32 alpha = pixel ? (layout == XRGB ? 0xff000000 : 0xff) : 0;
    return SDL_CreateRGBSurfaceFrom( p, w, h, layout == RGB565 ? 16 : 32, pitch,
        masks[layout][0], masks[layout][1], masks[layout][2], alpha );
}

// Compute one channel using nonnegative scalar arithmetic.
static Uint8 blend( Uint8 src, Uint8 dst, unsigned a )
{
    return (src * a + dst * (256-a) + 255) / 256;
}

// Generate some exact keys and false matches in just one word.
static Uint32 pattern( int i, int keyed )
{
    if ( keyed && i % 4 != 3 )
    {
        return key ^ (i % 4 == 0 ? 0 : (i % 4 == 1 ? 1 : 0x10000));
    }
    return ((Uint32)(i&255)<<24) | ((i*71U & 255)<<16) | ((i*37U & 255)<<8) | ((255-i)&255);
}

// Compare all output bytes, row padding and guards after a clipped public blit.
static int check( int sf, int df, int mode, int alpha, int w, int offset, int dst_offset )
{
    const int bpp = df == RGB565 ? 2 : 4;
    const int sp = ((4*w+7)&~7) + 16 + (offset & 1);
    const int dp = ((bpp*w+7)&~7) + 24 + (dst_offset & 1);
    const int size = 5 * dp + 48;
    Uint8 input[6000], output[6000], expected[6000];
    Uint8 *src = align_row( input, offset );
    Uint8 *dst = align_row( output, dst_offset );
    const int keyed = mode == KEY || mode == KEY_ALPHA;
    if ( size > sizeof( output ) || 5 * sp + 48 > sizeof( input ) )
    {
        return 0;
    }
    SDL_Surface *s = surface( src, w + 2, 5, sp, sf, mode == PIXEL );
    SDL_Surface *d = surface( dst, w + 2, 5, dp, df, 0 );
    int ok = s && d;
    memset( input, 0x7b, sizeof( input ) );
    memset( output, 0xa5, size );
    memset( expected, 0xa5, size );
    if ( ok )
    {
        SDL_Rect clip = { 0, 1, w, 3 };
        SDL_SetClipRect( d, &clip );
        ok = !SDL_SetAlpha( s, mode >= SURFACE ? SDL_SRCALPHA : 0, alpha );
        if ( keyed )
        {
            ok = ok && !SDL_SetColorKey( s, SDL_SRCCOLORKEY, key );
        }
        for ( int y = 1; y <= 3; ++y )
        {
            for ( int x = 0; x < w; ++x )
            {
                int i = (y-1)*w + x;
                Uint32 p = pattern( i, keyed );
                Uint8 *target = dst + y * dp + bpp * x;
                Uint8 *out = expected + (target-dst) + (dst-output);
                memcpy( src + y * sp + x * 4, &p, 4 );
                if ( mode >= SURFACE )
                {
                    for ( int k = 0; k < 4; ++k )
                    {
                        target[k] = out[k] = (i*19+73*k+149) & 255;
                    }
                }
                if ( keyed && p == key )
                {
                    continue;
                }
                if ( mode == COPY && sf == df )
                {
                    memcpy( out, &p, 4 );
                    continue;
                }
                Uint8 r, g, b, a;
                SDL_GetRGBA( p, s->format, &r, &g, &b, &a );
                if ( mode >= SURFACE )
                {
                    if ( mode != PIXEL )
                    {
                        a = alpha;
                    }
                    if ( !a )
                    {
                        continue;
                    }
                    r = blend( r, out[0], a );
                    g = blend( g, out[1], a );
                    b = blend( b, out[2], a );
                }
                Uint32 value = SDL_MapRGB( d->format, r, g, b );
                if ( bpp == 2 )
                {
                    Uint16 packed = value;
                    memcpy( out, &packed, 2 );
                }
                else
                {
                    memcpy( out, &value, 4 );
                }
            }
        }
        ok = ok && !SDL_BlitSurface( s, NULL, d, NULL );
        for ( int i = 0; ok && i < size; ++i )
        {
            if ( output[i] != expected[i] )
            {
                printf( "FAIL byte=%d got=%02x expected=%02x\n", i, output[i], expected[i] );
                ok = 0;
            }
        }
    }
    SDL_FreeSurface( s );
    SDL_FreeSurface( d );
    if ( !ok )
    {
        printf( "FAIL sf=%d df=%d mode=%d alpha=%d w=%d offset=%d dst_offset=%d\n",
                sf, df, mode, alpha, w, offset, dst_offset );
    }
    ++checks;
    return ok;
}

// Verify alignment, tails, all source alpha values and key preservation.
static int matrix( void )
{
    const int widths[] = { 31, 32, 33, 35, 257 };
    const int alpha[] = { 0, 1, 49, 127, 128, 129, 254 };
    for ( int wi = 0; wi < SDL_arraysize( widths ); ++wi )
    {
        int row_width = widths[wi];
        if ( !check( XRGB, RGB565, COPY, 255, row_width, 4, 0 ) ||
             !check( XRGB, RGB565, COPY, 255, row_width, 0, 2 ) ||
             !check( XRGB, RGB565, COPY, 255, row_width, 4, 6 ) )
        {
            return 0;
        }
        for ( int variant = 0; variant < 3; ++variant )
        {
            int w = widths[wi], off = variant == 1 ? 4 : 0, dst_offset = variant == 2 ? 4 : off;
            if ( !check( XRGB, RGB565, COPY, 255, w, off, dst_offset ) )
            {
                return 0;
            }
            for ( int sf = XRGB; sf <= RGBX; ++sf )
            {
                int formats[] = { sf, 1-sf, sf == XRGB ? BGRX : XBGR };
                for ( int f = 0; f < SDL_arraysize( formats ); ++f )
                {
                    if ( !check( sf, formats[f], COPY, 255, w, off, dst_offset ) ||
                         !check( sf, formats[f], KEY, 255, w, off, dst_offset ) )
                    {
                        return 0;
                    }
                }
                if ( !check( sf, RGBX, PIXEL, 255, w, off, dst_offset ) ||
                     !check( sf, RGBX, KEY_ALPHA, 128, w, off, dst_offset ) )
                {
                    return 0;
                }
                for ( int i = 0; i < SDL_arraysize( alpha ); ++i )
                {
                    if ( !check( sf, RGBX, SURFACE, alpha[i], w, off, dst_offset ) )
                    {
                        return 0;
                    }
                }
            }
        }
    }
    printf( "PASS %d guarded blits\n", checks );
    return 1;
}

// Time fixed, padded RAM blits independently of display and frame pacing.
static int measure( int w, int h )
{
    const int pitch = w * 4 + 16;
    const int bytes = pitch * h + 40;
    Uint8 *input = malloc( bytes ), *output = malloc( bytes );
    int ok = input && output;
    if ( ok )
    {
        Uint8 *src = align_row( input, 0 ), *dst = align_row( output, 0 );
        const char *names[] = { "pack565", "swap", "key", "half", "pixel", "copy" };
        const int formats[] = { RGB565, BGRX, RGBX, RGBX, RGBX, XRGB };
        for ( int i = 0; ok && i < SDL_arraysize( names ); ++i )
        {
            SDL_Surface *s = surface( src, w, h, pitch, XRGB, i == 4 );
            SDL_Surface *d = surface( dst, w, h, i ? pitch : pitch / 2, formats[i], 0 );
            ok = s && d;
            memset( output, 0x65, bytes );
            for ( int j = 0; j < pitch * h / 4; ++j )
            {
                ((Uint32 *)src)[j] = pattern( j, i == 2 );
            }
            if ( ok && i == 2 )
            {
                ok = !SDL_SetColorKey( s, SDL_SRCCOLORKEY, key );
            }
            if ( ok && i == 3 )
            {
                ok = !SDL_SetAlpha( s, SDL_SRCALPHA, 128 );
            }
            Uint32 start = SDL_GetTicks( );
            for ( int n = 0; ok && n < 4; ++n )
            {
                ok = !SDL_BlitSurface( s, NULL, d, NULL );
            }
            Uint32 ms = SDL_GetTicks( ) - start;
            Uint32 hash = 2166136261U;
            for ( int j = 0; j < pitch * h; ++j )
            {
                hash = (hash^dst[j]) * 16777619U;
            }
            printf( "RAM %dx%d %s frames=4 ms=%lu hash=%08lx\n", w, h, names[i], (ULONG)ms, (ULONG)hash );
            SDL_FreeSurface( s );
            SDL_FreeSurface( d );
        }
    }
    free( input );
    free( output );
    return ok;
}

// Check byte pitches that cannot be expressed as a whole number of pixels.
static int strides( void )
{
    const int widths[] = { 1, 2, 3, 7, 8, 31, 32, 33, 257 };
    for ( int i = 0; i < SDL_arraysize( widths ); ++i )
    {
        for ( int offset = 1; offset <= 3; ++offset )
        {
            if ( !check( XRGB, RGB565, COPY, 255, widths[i], offset & 1, offset >> 1 ) )
            {
                return 0;
            }
        }
    }
    puts( "PASS RGB565 byte pitches" );
    return 1;
}

// Keep the default workload comparable with earlier AMMX runs.
int main( int argc, char **argv )
{
    setvbuf( stdout, NULL, _IONBF, 0 );
    printf( "AttnFlags=%04x attn080=%d\n", SysBase->AttnFlags, !!(SysBase->AttnFlags & (1U<<10)) );
    if ( SDL_Init( SDL_INIT_TIMER ) )
    {
        return 10;
    }
    int ok = argc == 2 && !strcmp( argv[1], "--strides" ) ?
        strides( ) : matrix( ) && measure( 320, 200 ) && measure( 640, 480 );
    SDL_Quit( );
    puts( ok ? "PASS blits" : "FAIL blits" );
    return ok ? 0 : 10;
}
