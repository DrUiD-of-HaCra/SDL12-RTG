/* SDL 1.2 nearest-neighbour scaling and row guards. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>
#include <string.h>

// Compare the entire output, including padding, with SDL's 16.16 sampling rule.
static int check( int bpp, int w, int h, int dw, int dh )
{
    Uint8 input[32 * 128], output[32 * 128], expected[32 * 128];
    SDL_Rect from = { 1, 2, w, h }, to = { 2, 1, dw, dh };
    int sp = 30 * bpp + 2;
    int dp = 30 * bpp + 4;
    SDL_Surface *src = SDL_CreateRGBSurfaceFrom( input, 30, 32, bpp * 8, sp, 0, 0, 0, 0 );
    SDL_Surface *dst = SDL_CreateRGBSurfaceFrom( output, 30, 32, bpp * 8, dp, 0, 0, 0, 0 );
    int ok = 0;
    if ( !src || !dst )
    {
        goto done;
    }
    for ( unsigned i = 0; i < sizeof( input ); ++i )
    {
        input[i] = i * 19 + i / sp;
    }
    memset( output, 0xa5, sizeof( output ) );
    memcpy( expected, output, sizeof( output ) );
    if ( !w || !h || !dw || !dh )
    {
        ok = SDL_SoftStretch( src, &from, dst, &to ) < 0 && !memcmp( output, expected, sizeof( output ) );
        goto done;
    }
    for ( int y = 0; y < dh; ++y )
    {
        int sy = from.y + ((y*((h<<16)/dh)) >> 16);
        for ( int x = 0; x < dw; ++x )
        {
            int sx = from.x + ((x*((w<<16)/dw)) >> 16);
            memcpy( expected + (y+to.y) * dp + (x+to.x) * bpp, input + sy * sp + sx * bpp, bpp );
        }
    }
    ok = !SDL_SoftStretch( src, &from, dst, &to ) && !memcmp( output, expected, sizeof( output ) );
done:
    SDL_FreeSurface( dst );
    SDL_FreeSurface( src );
    if ( !ok )
    {
        printf( "FAIL bytes=%d %dx%d to %dx%d\n", bpp, w, h, dw, dh );
    }
    return ok;
}

// Time scaling in RAM without including setup or a display upload.
static int measure( int bits, int width, int height )
{
    SDL_Surface *src = SDL_CreateRGBSurface( 0, 320, 200, bits, 0, 0, 0, 0 );
    SDL_Surface *dst = SDL_CreateRGBSurface( 0, width, height, bits, 0, 0, 0, 0 );
    int ok = src && dst && !SDL_FillRect( src, NULL, 77 ) && !SDL_SoftStretch( src, NULL, dst, NULL );
    if ( ok )
    {
        Uint32 start = SDL_GetTicks( );
        int frames = 0;
        Uint32 ms;
        do
        {
            ok = !SDL_SoftStretch( src, NULL, dst, NULL );
            ++frames;
            ms = SDL_GetTicks( ) - start;
        }
        while ( ok && (ms < 300 || frames < 3) );
        printf( "stretch %d %d %d %d %lu\n", bits, width, height, frames, (unsigned long)ms );
    }
    SDL_FreeSurface( dst );
    SDL_FreeSurface( src );
    return ok;
}

// Exercise all four pixel sizes and optionally collect comparable timings.
int main( int argc, char **argv )
{
    int bench = argc == 2 && !strcmp( argv[1], "--bench" );
    int ok = !SDL_Init( SDL_INIT_TIMER );
    for ( int n = 1; ok && n <= 4; ++n )
    {
        if ( bench )
        {
            ok = measure( n * 8, 640, 400 ) && measure( n * 8, 213, 133 ) && measure( n * 8, 480, 300 );
            continue;
        }
        for ( int i = 1; ok && i <= 28; ++i )
        {
            ok = check( n, 13, 11, i, 29 - i ) && check( n, i, 29 - i, 13, 11 );
        }
        ok = ok && check( n, 13, 11, 26, 22 ) && check( n, 13, 11, 13, 11 ) &&
             check( n, 0, 1, 2, 2 ) && check( n, 1, 0, 2, 2 ) &&
             check( n, 1, 1, 0, 2 ) && check( n, 1, 1, 2, 0 );
    }
    SDL_Quit( );
    puts( ok ? "PASS stretch" : "FAIL stretch" );
    return ok ? 0 : 10;
}
