/* SDL 1.2 RTG surface benchmark for AmigaOS 3.x. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <proto/exec.h>
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>
#include <intuition/intuition.h>
#include <stdio.h>
#include <string.h>

enum { BENCH_COUNT = 32, BENCH_SIDE = 32, BENCH_COLUMNS = 8, BENCH_MAX_W = 640, BENCH_BLOCK = 8 };
enum { BENCH_FILL, BENCH_CPU, BENCH_SPRITES, BENCH_FLIP, BENCH_PARTIAL, BENCH_CPU_FLIP, BENCH_SPRITES_FLIP, BENCH_SPRITES_PARTIAL };

typedef struct
{
    SDL_Surface *screen;
    SDL_Surface *tile;
    SDL_Rect dirty[BENCH_COUNT];
    Uint32 red, blue;
} Scene;

// Space the tiles evenly with gaps between all updates.
static int prepare( Scene *scene )
{
    SDL_Surface *s = scene->screen;
    SDL_PixelFormat *f = s->format;
    scene->red = SDL_MapRGB( f, 255, 0, 0 );
    scene->blue = SDL_MapRGB( f, 0, 0, 255 );
    scene->tile = SDL_CreateRGBSurface( s->flags & SDL_HWSURFACE, BENCH_SIDE, BENCH_SIDE,
                                         f->BitsPerPixel, f->Rmask, f->Gmask, f->Bmask, 0 );
    SDL_Rect half = { 0, 0, BENCH_SIDE / 2, BENCH_SIDE };
    if ( !scene->tile || SDL_FillRect( scene->tile, NULL, SDL_MapRGB( scene->tile->format, 0, 0, 255 ) ) ||
         SDL_FillRect( scene->tile, &half, SDL_MapRGB( scene->tile->format, 0, 255, 0 ) ) )
    {
        return 0;
    }
    for ( int i = 0; i < BENCH_COUNT; ++i )
    {
        int x = (2*(i%BENCH_COLUMNS)+1) * s->w / (2*BENCH_COLUMNS) - BENCH_SIDE / 2;
        int y = (2*(i/BENCH_COLUMNS)+1) * s->h / (2*(BENCH_COUNT/BENCH_COLUMNS)) - BENCH_SIDE / 2;
        scene->dirty[i] = (SDL_Rect){ x, y, BENCH_SIDE, BENCH_SIDE };
    }
    return 1;
}

// Draw a changing pattern with one lock per frame and sequential CPU stores.
static int paint( Scene *scene, unsigned frame )
{
    SDL_Surface *s = scene->screen;
    if ( SDL_LockSurface( s ) < 0 )
    {
        return 0;
    }
    Uint32 inks[2] = { scene->red, scene->blue };
    for ( int y = 0; y < s->h; ++y )
    {
        Uint8 *p = (Uint8 *)s->pixels + y * s->pitch;
        unsigned offset = y + frame;
        if ( s->format->BitsPerPixel == 16 )
        {
            Uint16 *row = (Uint16 *)p;
            for ( int x = 0; x < s->w; ++x )
            {
                row[x] = inks[(offset+x) & 1];
            }
        }
        else
        {
            Uint32 *row = (Uint32 *)p;
            for ( int x = 0; x < s->w; ++x )
            {
                row[x] = inks[(offset+x) & 1];
            }
        }
    }
    SDL_UnlockSurface( s );
    return 1;
}

// Use the same opaque source for every sprite. SDL may change the destination rectangle.
static int sprites( Scene *scene )
{
    for ( int i = 0; i < BENCH_COUNT; ++i )
    {
        SDL_Rect dst = scene->dirty[i];
        if ( SDL_BlitSurface( scene->tile, NULL, scene->screen, &dst ) < 0 )
        {
            return 0;
        }
    }
    return 1;
}

// Check every displayed pixel outside the timed section, including the gaps.
static int verify( struct Library *CyberGfxBase, Scene *scene, int op )
{
    static Uint8 rgb[BENCH_BLOCK * BENCH_MAX_W * 3];
    SDL_Surface *s = scene->screen;
    struct Window *win = SDL_AmigaWindowAddr( );
    int cellw = s->w / BENCH_COLUMNS;
    int cellh = s->h / (BENCH_COUNT/BENCH_COLUMNS);
    for ( int top = 0; top < s->h; top += BENCH_BLOCK )
    {
        if ( ReadPixelArray( rgb, 0, 0, s->w * 3, win->RPort, 0, top, s->w, BENCH_BLOCK, RECTFMT_RGB ) !=
             (ULONG)(s->w * BENCH_BLOCK) )
        {
            return 0;
        }
        for ( int y = top; y < top + BENCH_BLOCK; ++y )
        {
            int ty = y % cellh - (cellh-BENCH_SIDE) / 2;
            for ( int x = 0; x < s->w; ++x )
            {
                int tx = x % cellw - (cellw-BENCH_SIDE) / 2;
                int channel = op == BENCH_PARTIAL ? -1 : 0;
                if ( op == BENCH_CPU )
                {
                    channel = ((x+y) & 1) ? 2 : 0;
                }
                else if ( tx >= 0 && tx < BENCH_SIDE && ty >= 0 && ty < BENCH_SIDE )
                {
                    channel = tx < BENCH_SIDE / 2 ? 1 : 2;
                }
                Uint8 *p = rgb + ((y-top)*s->w+x) * 3;
                for ( int c = 0; c < 3; ++c )
                {
                    if ( c == channel ? p[c] < 248 : p[c] != 0 )
                    {
                        printf( "FAIL op=%d pixel=%d,%d RGB=%d,%d,%d expected_channel=%d\n",
                                op, x, y, p[0], p[1], p[2], channel );
                        return 0;
                    }
                }
            }
        }
    }
    return 1;
}

// Leave unpublished red pixels behind the tiles to detect overdraw during partial updates.
static int preflight( struct Library *CyberGfxBase, Scene *scene )
{
    SDL_Surface *s = scene->screen;
    if ( SDL_FillRect( s, NULL, 0 ) || SDL_Flip( s ) ||
         SDL_FillRect( s, NULL, scene->red ) || !sprites( scene ) )
    {
        return 0;
    }
    SDL_UpdateRects( s, BENCH_COUNT, scene->dirty );
    return verify( CyberGfxBase, scene, BENCH_PARTIAL ) && !SDL_Flip( s ) &&
           verify( CyberGfxBase, scene, BENCH_FLIP ) && paint( scene, 0 ) &&
           !SDL_Flip( s ) && verify( CyberGfxBase, scene, BENCH_CPU );
}

// Time individual stages and complete draw-and-present calls separately.
static int execute( Scene *scene, int op, unsigned frame )
{
    SDL_Surface *s = scene->screen;
    if ( op == BENCH_FILL )
    {
        return !SDL_FillRect( s, NULL, frame & 1 ? scene->red : scene->blue );
    }
    if ( op == BENCH_CPU || op == BENCH_CPU_FLIP )
    {
        if ( !paint( scene, frame ) )
        {
            return 0;
        }
    }
    if ( op == BENCH_SPRITES || op == BENCH_SPRITES_FLIP || op == BENCH_SPRITES_PARTIAL )
    {
        if ( !sprites( scene ) )
        {
            return 0;
        }
    }
    if ( op == BENCH_PARTIAL || op == BENCH_SPRITES_PARTIAL )
    {
        SDL_UpdateRects( s, BENCH_COUNT, scene->dirty );
    }
    if ( op == BENCH_FLIP || op == BENCH_CPU_FLIP || op == BENCH_SPRITES_FLIP )
    {
        return !SDL_Flip( s );
    }
    return 1;
}

// Warm up each workload and report raw counts to avoid rounded frame rates.
static int measure( Scene *scene )
{
    const char *names[] = { "fill", "cpu", "sprites", "flip", "partial", "cpu_flip",
                            "sprites_flip", "sprites_partial" };
    for ( unsigned op = 0; op < SDL_arraysize( names ); ++op )
    {
        if ( !execute( scene, op, 0 ) )
        {
            return 0;
        }
        Uint32 start = SDL_GetTicks( );
        unsigned count = 0;
        Uint32 elapsed;
        do
        {
            if ( !execute( scene, op, ++count ) )
            {
                return 0;
            }
            elapsed = SDL_GetTicks( ) - start;
        }
        while ( elapsed < 200 || count < 3 );
        printf( "TIME %s %u %lu\n", names[op], count, (unsigned long)elapsed );
        fflush( stdout );
    }
    return 1;
}

// Start from Workbench each time, so one requested mode cannot affect the next.
static int run_mode( struct Library *CyberGfxBase, int w, int h, int bits, int full, int hw, int check )
{
    Scene scene = { 0 };
    Uint32 flags = (full ? SDL_FULLSCREEN : 0) | (hw ? SDL_HWSURFACE : 0);
    printf( "REQUEST %d %d %d %d %d\n", w, h, bits, full, hw );
    fflush( stdout );
    if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) < 0 )
    {
        return 0;
    }
    SDL_Surface *s = SDL_SetVideoMode( w, h, bits, flags );
    struct Window *win = s ? SDL_AmigaWindowAddr( ) : NULL;
    int ok = 0;
    if ( win && s->w == w && s->h == h && s->format->BitsPerPixel == bits &&
         !!(s->flags & SDL_FULLSCREEN) == full )
    {
        SDL_ShowCursor( SDL_DISABLE );
        scene.screen = s;
        printf( "ACTUAL %08lx %d %d %lu %08lx %08lx %08lx\n", (unsigned long)s->flags,
                s->pitch, SDL_GetVideoInfo( )->vfmt->BitsPerPixel,
                (unsigned long)GetCyberMapAttr( win->RPort->BitMap, CYBRMATTR_PIXFMT ),
                (unsigned long)s->format->Rmask, (unsigned long)s->format->Gmask,
                (unsigned long)s->format->Bmask );
        fflush( stdout );
        ok = prepare( &scene ) && preflight( CyberGfxBase, &scene );
        if ( ok )
        {
            printf( "CHECK %d %d\n", !!(scene.tile->flags & SDL_HWSURFACE), !!(scene.tile->flags & SDL_HWACCEL) );
            fflush( stdout );
            ok = check || measure( &scene );
        }
    }
    if ( !ok )
    {
        printf( "FAIL mode %s\n", SDL_GetError( ) );
    }
    SDL_FreeSurface( scene.tile );
    SDL_Quit( );
    return ok;
}

// Run paired software and hardware requests. Reverse their order on the second pass.
int main( int argc, char **argv )
{
    int check = argc == 2 && !strcmp( argv[1], "--check" );
    int reverse = argc == 2 && !strcmp( argv[1], "--reverse" );
    struct Library *CyberGfxBase = OpenLibrary( "cybergraphics.library", 40 );
    if ( !CyberGfxBase )
    {
        return 10;
    }
    int ok = 1;
    for ( int size = 0; size < 2; ++size )
    {
        for ( int full = 0; full < 2; ++full )
        {
            for ( int bits = 16; bits <= 32; bits += 16 )
            {
                for ( int first = 0; first < 2; ++first )
                {
                    if ( !run_mode( CyberGfxBase, size ? 640 : 320, size ? 480 : 256,
                                    bits, full, first ^ reverse, check ) )
                    {
                        ok = 0;
                    }
                }
            }
        }
    }
    CloseLibrary( CyberGfxBase );
    puts( ok ? "PASS surface benchmark" : "FAIL surface benchmark" );
    return ok ? 0 : 10;
}
