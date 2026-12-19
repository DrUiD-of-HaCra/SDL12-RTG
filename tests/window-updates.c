/* Partial updates on a true-colour RTG Workbench. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <proto/exec.h>
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>
#include <intuition/intuition.h>
#include <stdio.h>
#include <string.h>

static struct RastPort *port;
static SDL_Rect tiles[64];
static ULONG lut[256];

// Build adjacent tiles or a sparse grid covering the same number of pixels.
static void grid( int columns, int rows, int size, int gap )
{
    for ( int y = 0; y < rows; ++y )
    {
        for ( int x = 0; x < columns; ++x )
        {
            tiles[y * columns + x] = (SDL_Rect){ 9 + x * (size+gap), 7 + y * (size+gap), size, size };
        }
    }
}

// Mark requested pixels independently of the order or shape of the rectangles.
static int covered( const SDL_Rect *rects, int count, int x, int y )
{
    for ( int i = 0; i < count; ++i )
    {
        const SDL_Rect *r = &rects[i];
        if ( x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h )
        {
            return 1;
        }
    }
    return 0;
}

// Leave unreported changes in the source, then verify every visible pixel.
static int check( SDL_Surface *s, struct Library *CyberGfxBase, int count, int blue, int remap )
{
    SDL_Rect saved[64];
    SDL_Surface *other = NULL;
    Uint32 ink = s->format->palette ? 1 : SDL_MapRGB( s->format, 255, 0, 0 );
    if ( SDL_FillRect( s, NULL, 0 ) || SDL_Flip( s ) || SDL_FillRect( s, NULL, ink ) )
    {
        return 0;
    }
    if ( remap )
    {
        // Force SDL to rebuild the display mapping after a blit to RGB565.
        SDL_Rect area = { 0, 0, 2, 2 };
        other = SDL_CreateRGBSurface( 0, 2, 2, 16, 0xf800, 0x07e0, 0x001f, 0 );
        if ( !other || SDL_BlitSurface( s, &area, other, NULL ) )
        {
            SDL_FreeSurface( other );
            return 0;
        }
    }
    memcpy( saved, tiles, sizeof( tiles ) );
    SDL_UpdateRects( s, count, tiles );
    SDL_FreeSurface( other );
    if ( memcmp( saved, tiles, sizeof( tiles ) ) )
    {
        puts( "FAIL caller rectangles changed" );
        return 0;
    }
    for ( int y = 0; y < s->h; ++y )
    {
        Uint8 row[960];
        if ( ReadPixelArray( row, 0, 0, sizeof( row ), port, 0, y, s->w, 1, RECTFMT_RGB ) != (ULONG)s->w )
        {
            return 0;
        }
        for ( int x = 0; x < s->w; ++x )
        {
            Uint8 *p = row + x * 3;
            int hit = covered( saved, count, x, y );
            if ( p[1] || p[blue ? 0 : 2] || (hit ? p[blue ? 2 : 0] < 248 : p[blue ? 2 : 0] != 0) )
            {
                printf( "FAIL bpp=%d count=%d x=%d y=%d hit=%d rgb=%d,%d,%d\n",
                        s->format->BitsPerPixel, count, x, y, hit, p[0], p[1], p[2] );
                return 0;
            }
        }
    }
    return 1;
}

// Test reversed strips, overlaps, gaps, clipped edges and a second batch.
static int verify( SDL_Surface *s, struct Library *CyberGfxBase )
{
    SDL_Color pal[2] = { { 0, 0, 0, 0 }, { 255, 0, 0, 0 } };
    if ( s->format->palette && !SDL_SetColors( s, pal, 0, 2 ) )
    {
        return 0;
    }
    grid( 8, 8, 8, 0 );
    if ( !check( s, CyberGfxBase, 64, 0, 0 ) )
    {
        return 0;
    }
    int blue = s->format->palette != NULL;
    if ( blue )
    {
        SDL_Color color = { 0, 0, 255, 0 };
        if ( !SDL_SetPalette( s, SDL_PHYSPAL, &color, 1, 1 ) || s->format->palette->colors[1].r != 255 )
        {
            return 0;
        }
    }
    grid( 8, 8, 8, 3 );
    if ( blue && (!check( s, CyberGfxBase, 64, blue, 0 ) ||
                  !check( s, CyberGfxBase, 64, blue, 1 )) )
    {
        return 0;
    }
    tiles[2].x = tiles[1].x + tiles[1].w;
    if ( !check( s, CyberGfxBase, 64, blue, 0 ) )
    {
        return 0;
    }
    SDL_Rect mixed[] = {
        { 37, 10, 11, 12 }, { 24, 10, 13, 12 }, { 22, 10, 6, 12 },
        { 22, 2, 26, 8 }, { 22, 2, 26, 8 }, { 48, 10, 10, 10 },
        { 3, 5, 0, 8 }, { 11, 20, 3, 0 }, { -3, -2, 7, 5 },
        { 316, 197, 8, 8 }, { 400, 200, 8, 7 }, { -12, 0, 5, 8 }
    };
    memcpy( tiles, mixed, sizeof( mixed ) );
    return check( s, CyberGfxBase, SDL_arraysize( mixed ), blue, 0 );
}

// Submit the same indexed pixels through SDL or the native CGX lookup table.
static void submit( SDL_Surface *s, struct Library *CyberGfxBase, int count, int native )
{
    if ( !native )
    {
        SDL_UpdateRects( s, count, tiles );
        return;
    }
    for ( int i = 0; i < count; ++i )
    {
        const SDL_Rect *r = &tiles[i];
        WriteLUTPixelArray( s->pixels, r->x, r->y, s->pitch, port, lut,
                            r->x, r->y, r->w, r->h, CTABFMT_XRGB8 );
    }
}

// Time the complete update call after warming up the surface mapping.
static void measure( SDL_Surface *s, struct Library *CyberGfxBase, const char *name, int count, int native )
{
    submit( s, CyberGfxBase, count, native );
    Uint32 start = SDL_GetTicks( );
    Uint32 elapsed;
    int frames = 0;
    do
    {
        submit( s, CyberGfxBase, count, native );
        ++frames;
        elapsed = SDL_GetTicks( ) - start;
    }
    while ( elapsed < 400 );
    printf( "%s %s frames=%d ms=%lu\n", native ? "LUT" : "SDL", name, frames, (unsigned long)elapsed );
}

// Keep the source, palette and coverage identical for the two presentation paths.
static int bench( SDL_Surface *s, struct Library *CyberGfxBase, int native )
{
    SDL_Color palette[256];
    for ( unsigned i = 0; i < 256; ++i )
    {
        palette[i] = (SDL_Color){ i, i ^ 85, 255 - i, 0 };
        lut[i] = (i << 16) | ((i^85) << 8) | (255-i);
    }
    if ( !SDL_SetColors( s, palette, 0, 256 ) || SDL_FillRect( s, NULL, 0 ) || SDL_Flip( s ) )
    {
        return 0;
    }
    for ( int y = 0; y < s->h; ++y )
    {
        Uint8 *row = (Uint8 *)s->pixels + y * s->pitch;
        for ( int x = 0; x < s->w; ++x )
        {
            row[x] = x + 3 * y;
        }
    }
    tiles[0] = (SDL_Rect){ 0, 0, 320, 200 };
    measure( s, CyberGfxBase, "frame", 1, native );
    for ( int y = 0; y < s->h; ++y )
    {
        Uint8 row[960];
        if ( ReadPixelArray( row, 0, 0, sizeof( row ), port, 0, y, s->w, 1, RECTFMT_RGB ) != (ULONG)s->w )
        {
            return 0;
        }
        for ( int x = 0; x < s->w; ++x )
        {
            if ( memcmp( row + x * 3, &palette[(x+3*y)&255], 3 ) )
            {
                printf( "FAIL frame pixel x=%d y=%d\n", x, y );
                return 0;
            }
        }
    }
    tiles[0] = (SDL_Rect){ 9, 7, 32, 16 };
    measure( s, CyberGfxBase, "small", 1, native );
    grid( 16, 1, 16, 0 );
    measure( s, CyberGfxBase, "strip", 16, native );
    grid( 8, 8, 8, 0 );
    measure( s, CyberGfxBase, "grid", 64, native );
    grid( 8, 8, 8, 3 );
    measure( s, CyberGfxBase, "sparse", 64, native );
    return 1;
}

// Use a public SDL window and open the client's own graphics library.
int main( int argc, char **argv )
{
    int native = argc == 2 && !strcmp( argv[1], "--lut" );
    int timing = native || (argc == 2 && !strcmp( argv[1], "--bench" ));
    if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) < 0 )
    {
        return 10;
    }
    struct Library *CyberGfxBase = OpenLibrary( "cybergraphics.library", native ? 41 : 40 );
    int ok = CyberGfxBase != NULL;
    for ( int bits = 8; ok && bits <= (timing ? 8 : 32); bits *= 2 )
    {
        int width = timing ? 320 : 319;
        SDL_Surface *s = SDL_SetVideoMode( width, 200, bits, SDL_SWSURFACE );
        struct Window *w = SDL_AmigaWindowAddr( );
        if ( !s || !w || s->format->BitsPerPixel != bits || s->w != width || s->h != 200 )
        {
            ok = 0;
            break;
        }
        SDL_ShowCursor( SDL_DISABLE );
        port = w->RPort;
        printf( "window bpp=%d pitch=%d fmt=%lu\n", bits, s->pitch, GetCyberMapAttr( port->BitMap, CYBRMATTR_PIXFMT ) );
        ok = timing ? bench( s, CyberGfxBase, native ) : verify( s, CyberGfxBase );
    }
    if ( CyberGfxBase )
    {
        CloseLibrary( CyberGfxBase );
    }
    printf( "%s window updates\n", ok ? "PASS" : "FAIL" );
    SDL_Quit( );
    return ok ? 0 : 10;
}
