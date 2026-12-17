/* RTG pixel and pitch checks, plus optional RAM and display timings.
 * LGPL-2.1-or-later. Run on a classic Amiga with a 32-bit Workbench. */
#include <SDL/SDL.h>
#include <stdio.h>
#include <string.h>

// Make a palette with distinct red, green and blue values for each index.
static void palette( SDL_Color *colors )
{
    for ( int i = 0; i < 256; ++i )
    {
        colors[i] = (SDL_Color){ i, 255 - i, i ^ 85, 0 };
    }
}

// Blit three offset rows into an even pitch that is not a multiple of four.
static int indexed( int keyed, int width )
{
    Uint8 source[3 * 40], bytes[5 * 154], expected[sizeof( bytes )];
    SDL_Color colors[256];
    SDL_Rect from = { 1, 0, width, 3 }, to = { 2, 1, 0, 0 };
    SDL_Surface *src = SDL_CreateRGBSurfaceFrom( source, 36, 3, 8, 40, 0, 0, 0, 0 );
    SDL_Surface *dst = SDL_CreateRGBSurfaceFrom( bytes, 38, 5, 32, 154, 0xff000000, 0xff0000, 0xff00, 0 );
    int ok = 0;
    if ( !src || !dst )
    {
        goto done;
    }
    palette( colors );
    if ( !SDL_SetColors( src, colors, 0, 256 ) || SDL_SetColorKey( src, keyed ? SDL_SRCCOLORKEY : 0, 7 ) )
    {
        goto done;
    }
    memset( bytes, 0xa5, sizeof( bytes ) );
    memcpy( expected, bytes, sizeof( bytes ) );
    for ( int i = 0; i < (int)sizeof( source ); ++i )
    {
        source[i] = i % 3 ? i : 7;
    }
    for ( int y = 0; y < 3; ++y )
    {
        for ( int x = 0; x < width; ++x )
        {
            Uint8 n = source[y * 40 + x + 1];
            if ( !keyed || n != 7 )
            {
                SDL_Color c = colors[n];
                Uint32 pixel = SDL_MapRGB( dst->format, c.r, c.g, c.b );
                memcpy( expected + (y+1) * 154 + (x+2) * 4, &pixel, 4 );
            }
        }
    }
    ok = !SDL_BlitSurface( src, &from, dst, &to ) && !memcmp( bytes, expected, sizeof( bytes ) );
done:
    SDL_FreeSurface( dst );
    SDL_FreeSurface( src );
    if ( !ok )
    {
        printf( "FAIL indexed width=%d key=%d\n", width, keyed );
    }
    return ok;
}

// Compute SDL rounding with positive scalar weights for a single channel.
static unsigned channel( unsigned src, unsigned dst, unsigned a )
{
    return (src*a+dst*(256-a)+255) / 256;
}

// Reuse the same mapping across changes through alpha 128 in both directions.
static int blend( int rgbx, int mode )
{
    Uint32 pixels[256], output[256], expected[256];
    int shift = rgbx ? 8 : 0;
    Uint32 amask = mode == 2 ? (rgbx ? 255u : 0xff000000u) : 0;
    SDL_Surface *src = SDL_CreateRGBSurfaceFrom( pixels, 256, 1, 32, 1024, 0xff0000u << shift,
                                                0xff00u << shift, 255u << shift, amask );
    SDL_Surface *dst = SDL_CreateRGBSurfaceFrom( output, 256, 1, 32, 1024, 0xff000000, 0xff0000, 0xff00, 0 );
    int ok = 0;
    if ( !src || !dst )
    {
        goto done;
    }
    for ( int step = 0; step < 256; ++step )
    {
        unsigned opacity = (step * 73) & 255;
        for ( unsigned i = 0; i < 256; ++i )
        {
            unsigned a = mode == 2 ? i : opacity;
            unsigned r = (i+step) & 255, g = (i^step), b = (i*101+step*7) & 255;
            unsigned dr = 255 - g, dg = (i*37+step) & 255, db = (i*3+step*11) & 255;
            Uint32 color = (r << 16) | (g << 8) | b;
            pixels[i] = (color << shift) | (rgbx ? i : i << 24);
            output[i] = (dr << 24) | (dg << 16) | (db << 8) | 0xa5;
            if ( !a || (mode == 1 && i == 51) )
            {
                expected[i] = output[i];
            }
            else if ( mode != 2 && a == 255 )
            {
                expected[i] = color << 8;
            }
            else
            {
                expected[i] = (channel( r, dr, a ) << 24) | (channel( g, dg, a ) << 16) |
                              (channel( b, db, a ) << 8);
            }
        }
        if ( SDL_SetAlpha( src, SDL_SRCALPHA, opacity ) ||
             (mode == 1 && SDL_SetColorKey( src, SDL_SRCCOLORKEY, pixels[51] )) ||
             SDL_BlitSurface( src, NULL, dst, NULL ) )
        {
            goto done;
        }
        for ( int i = 0; i < 256; ++i )
        {
            /* An opaque copy may preserve X. Alpha writes clear it. */
            Uint32 mask = mode != 2 && opacity == 255 ? 0xffffff00u : 0xffffffffu;
            if ( (output[i]^expected[i]) & mask )
            {
                printf( "FAIL rgbx=%d mode=%d opacity=%u i=%d got=%08lx expected=%08lx\n",
                        rgbx, mode, opacity, i, (unsigned long)output[i], (unsigned long)expected[i] );
                goto done;
            }
        }
    }
    ok = 1;
done:
    SDL_FreeSurface( dst );
    SDL_FreeSurface( src );
    return ok;
}

// Time one warmed-up operation, keeping presentation separate from RAM blits.
static int measure( const char *name, SDL_Surface *src, SDL_Surface *dst )
{
    Uint32 start = 0, elapsed = 0;
    int frames = 0;
    do
    {
        if ( dst )
        {
            if ( SDL_BlitSurface( src, NULL, dst, NULL ) )
            {
                return 0;
            }
        }
        else
        {
            SDL_UpdateRect( src, 0, 0, 0, 0 );
        }
        if ( !frames )
        {
            start = SDL_GetTicks( );
        }
        ++frames;
        elapsed = SDL_GetTicks( ) - start;
    }
    while ( elapsed < 400 || frames < 2 );
    printf( "%s frames=%d ms=%lu\n", name, frames - 1, (unsigned long)elapsed );
    return 1;
}

// Use a 320x200 indexed window and a separate RGBX software destination.
static int timings( SDL_Surface *screen )
{
    SDL_Color colors[256];
    SDL_Surface *dst = SDL_CreateRGBSurface( 0, 320, 200, 32, 0xff000000, 0xff0000, 0xff00, 0 );
    SDL_Surface *src = SDL_CreateRGBSurface( 0, 320, 200, 32, 0xff0000, 0xff00, 0xff, 0 );
    int ok = 0;
    if ( !dst || !src || SDL_GetVideoInfo( )->vfmt->BitsPerPixel != 32 )
    {
        goto done;
    }
    palette( colors );
    if ( !SDL_SetColors( screen, colors, 0, 256 ) )
    {
        goto done;
    }
    for ( int y = 0; y < 200; ++y )
    {
        for ( int x = 0; x < 320; ++x )
        {
            ((Uint8 *)screen->pixels)[y * screen->pitch + x] = x + y;
            ((Uint32 *)src->pixels)[320 * y + x] = x & 1 ? 0x112233 : x + 320 * y;
        }
    }
    ok = measure( "indexed-ram", screen, dst ) && measure( "indexed-update", screen, NULL ) &&
         !SDL_SetColorKey( src, SDL_SRCCOLORKEY, 0x112233 ) && measure( "key-half", src, dst ) &&
         !SDL_SetColorKey( src, 0, 0 ) && !SDL_SetAlpha( src, SDL_SRCALPHA, 77 ) &&
         measure( "opacity-77", src, dst );
done:
    SDL_FreeSurface( dst );
    SDL_FreeSurface( src );
    return ok;
}

// Run the public API checks or just collect comparable release timings.
int main( int argc, char **argv )
{
    int bench = argc == 2 && !strcmp( argv[1], "--bench" );
    if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) < 0 )
    {
        puts( SDL_GetError( ) );
        return 10;
    }
    SDL_Surface *screen = SDL_SetVideoMode( 320, 200, 8, SDL_SWSURFACE );
    int ok = screen && screen->format->BitsPerPixel == 8;
    if ( bench )
    {
        ok = ok && timings( screen );
    }
    else
    {
        for ( int rgbx = 0; ok && rgbx < 2; ++rgbx )
        {
            for ( int mode = 0; ok && mode < 3; ++mode )
            {
                ok = blend( rgbx, mode );
            }
        }
        for ( int width = 1; ok && width <= 35; ++width )
        {
            int plain = indexed( 0, width );
            int keyed = indexed( 1, width );
            ok = plain && keyed;
        }
    }
    if ( !ok )
    {
        printf( "FAIL RTG blits %s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    if ( ok )
    {
        puts( "PASS RTG blits" );
    }
    return ok ? 0 : 10;
}
