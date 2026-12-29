/* Deterministic AMMX and scalar software surface checks. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <exec/execbase.h>
#include <proto/exec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Leave room for sentinel bytes before and after the pixels.
static Uint8 *align8( Uint8 *base )
{
    return base + 16 - ((ULONG)base & 7);
}

// Compare every byte, including clipped borders, pitch padding and end guards.
static int compare_bytes( const Uint8 *actual, const Uint8 *expected, int size )
{
    for ( int i = 0; i < size; ++i )
    {
        if ( actual[i] != expected[i] )
        {
            printf( "FAIL byte=%d actual=%02x expected=%02x\n", i, actual[i], expected[i] );
            return 0;
        }
    }
    return 1;
}

// Construct BGRX directly from the channel values, independently of SDL's tables.
static int convert( int width, int height, int src_offset, int dst_offset, int pad )
{
    const int sp = ((width*2+7) & ~7) + pad;
    const int dp = ((width*4+7) & ~7) + pad;
    const int size = dp * height + 40;
    Uint8 *input = malloc( sp * height + 40 );
    Uint8 *output = malloc( size );
    Uint8 *expected = malloc( size );
    int ok = 0;
    if ( input && output && expected )
    {
        Uint8 *src = align8( input ) + src_offset;
        Uint8 *dst = align8( output ) + dst_offset;
        memset( input, 0x7e, sp * height + 40 );
        memset( output, 0xa5, size );
        memset( expected, 0xa5, size );
        for ( int y = 0; y < height; ++y )
        {
            for ( int x = 0; x < width; ++x )
            {
                Uint16 pixel = (y*width+x) * 40503U;
                Uint8 *p = expected + (dst-output) + y * dp + x * 4;
                memcpy( src + y * sp + x * 2, &pixel, 2 );
                p[0] = (pixel & 31) << 3;
                p[1] = ((pixel>>5) & 63) << 2;
                p[2] = (pixel>>11) << 3;
                p[3] = 0;
            }
        }
        SDL_Surface *a = SDL_CreateRGBSurfaceFrom( src, width, height, 16, sp, 0xf800, 0x07e0, 0x001f, 0 );
        SDL_Surface *b = SDL_CreateRGBSurfaceFrom( dst, width, height, 32, dp, 0xff00, 0xff0000, 0xff000000, 0 );
        ok = a && b && !SDL_BlitSurface( a, NULL, b, NULL ) && compare_bytes( output, expected, size );
        SDL_FreeSurface( a );
        SDL_FreeSurface( b );
    }
    free( input );
    free( output );
    free( expected );
    if ( !ok )
    {
        printf( "FAIL convert w=%d h=%d src=%d dst=%d pad=%d\n", width, height, src_offset, dst_offset, pad );
    }
    return ok;
}

// Fill an entire surface or a clipped inset and verify all surrounding bytes.
static int fill( int bpp, int width, int inset, int pad, Uint32 color )
{
    const int height = 5;
    const int pitch = width * bpp + pad;
    const int size = pitch * height + 40;
    Uint8 output[4096], expected[4096];
    Uint8 *dst = align8( output );
    if ( size > sizeof( output ) )
    {
        return 0;
    }
    memset( output, 0xa5, size );
    memset( expected, 0xa5, size );
    SDL_Surface *surface = SDL_CreateRGBSurfaceFrom( dst, width, height, bpp * 8, pitch, 0, 0, 0, 0 );
    if ( !surface )
    {
        return 0;
    }
    SDL_Rect clip = { inset, inset ? 1 : 0, width - inset * 2, inset ? 3 : height };
    SDL_Rect rect = { 0, 0, width, height };
    SDL_SetClipRect( surface, &clip );
    for ( int y = clip.y; y < clip.y + clip.h; ++y )
    {
        for ( int x = clip.x; x < clip.x + clip.w; ++x )
        {
            Uint8 *p = expected + (dst-output) + y * pitch + x * bpp;
            for ( int k = 0; k < bpp; ++k )
            {
                p[k] = color >> (8*(bpp-k-1));
            }
        }
    }
    int ok = !SDL_FillRect( surface, inset ? &rect : NULL, color ) && !surface->locked &&
             rect.x == clip.x && rect.y == clip.y && rect.w == clip.w && rect.h == clip.h &&
             compare_bytes( output, expected, size );
    SDL_FreeSurface( surface );
    if ( !ok )
    {
        printf( "FAIL fill bpp=%d w=%d inset=%d pad=%d color=%08lx\n", bpp, width, inset, pad, (ULONG)color );
    }
    return ok;
}

// Cover all 65536 colours, all vector tails, changing row alignment and clipping.
static int check_pixels( void )
{
    const int widths[] = { 31, 32, 33, 34, 35, 319, 320, 640 };
    if ( !convert( 256, 256, 0, 0, 8 ) )
    {
        return 0;
    }
    for ( int i = 0; i < SDL_arraysize( widths ); ++i )
    {
        int w = widths[i];
        if ( !convert( w, 3, 0, 0, 8 ) || !convert( w, 3, 2, 0, 8 ) ||
             !convert( w, 3, 0, 4, 8 ) || !convert( w, 3, 0, 0, 4 ) )
        {
            return 0;
        }
    }
    puts( "PASS RGB565 to BGRX 65536 colors and 32 row cases" );
    for ( int bpp = 1; bpp <= 4; ++bpp )
    {
        for ( int clear = 0; clear <= 1; ++clear )
        {
            Uint32 color = clear ? 0 : 0x89abcdef;
            if ( !fill( bpp, 160, 0, 0, color ) || !fill( bpp, 160, 8, 8, color ) ||
                 !fill( bpp, 160, 1, 8, color ) || !fill( bpp, 160, 8, 4, color ) ||
                 !fill( bpp, 16, 0, 8, color ) || !fill( bpp, 161, 8, 8 - bpp, color ) )
            {
                return 0;
            }
        }
    }
    puts( "PASS 48 fills with clipping, pitch, tails and guards" );
    return 1;
}

// Time a fixed RAM workload so the host can also verify every instruction count.
static int measure_pixels( int w, int h, int frames )
{
    const int count = w * h;
    Uint8 *input = malloc( 2 * count + 32 );
    Uint8 *output = malloc( 4 * count + 32 );
    int ok = 0;
    if ( input && output )
    {
        Uint16 *src = (Uint16 *)align8( input );
        Uint32 *dst = (Uint32 *)align8( output );
        SDL_Surface *a = SDL_CreateRGBSurfaceFrom( src, w, h, 16, 2 * w, 0xf800, 0x07e0, 0x001f, 0 );
        SDL_Surface *b = SDL_CreateRGBSurfaceFrom( dst, w, h, 32, 4 * w, 0xff00, 0xff0000, 0xff000000, 0 );
        ok = a && b;
        for ( int i = 0; i < count; ++i )
        {
            src[i] = i * 40503U;
        }
        Uint32 start = SDL_GetTicks( );
        for ( int i = 0; ok && i < frames; ++i )
        {
            ok = !SDL_FillRect( b, NULL, 0x12345600UL + i );
        }
        Uint32 fill_ms = SDL_GetTicks( ) - start;
        for ( int i = 0; ok && i < count; ++i )
        {
            ok = dst[i] == 0x12345600UL + frames - 1;
        }
        start = SDL_GetTicks( );
        for ( int i = 0; ok && i < frames; ++i )
        {
            ok = !SDL_BlitSurface( a, NULL, b, NULL );
        }
        Uint32 blit_ms = SDL_GetTicks( ) - start;
        for ( int i = 0; ok && i < count; ++i )
        {
            Uint32 v = src[i];
            ok = dst[i] == (((v&31)<<27) | ((v&0x07e0)<<13) | ((v&0xf800)));
        }
        printf( "RAM %dx%d frames=%d fill32_ms=%lu rgb565_bgrx_ms=%lu\n",
                w, h, frames, (ULONG)fill_ms, (ULONG)blit_ms );
        SDL_FreeSurface( a );
        SDL_FreeSurface( b );
    }
    free( input );
    free( output );
    return ok;
}

// Use memory surfaces only so instruction counts do not depend on the display.
int main( void )
{
    setvbuf( stdout, NULL, _IONBF, 0 );
    printf( "AttnFlags=%04x attn080=%d\n", SysBase->AttnFlags, !!(SysBase->AttnFlags & (1U<<10)) );
    if ( SDL_Init( SDL_INIT_TIMER ) )
    {
        return 10;
    }
    int ok = check_pixels( ) && measure_pixels( 320, 200, 32 ) && measure_pixels( 640, 480, 16 );
    SDL_Quit( );
    puts( ok ? "PASS pixels" : "FAIL pixels" );
    return ok ? 0 : 10;
}
