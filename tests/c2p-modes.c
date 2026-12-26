/* Compare the SDL in the linked archive with the original Kalms bitmap routines. */
#include <SDL/SDL.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <graphics/gfxbase.h>
#include <intuition/screens.h>
#include <devices/timer.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/timer.h>
#include <stdio.h>
#include <string.h>

// Adapt the GCC call to the original register convention.
extern void call_bitmap( int w, int h, void *pixels, struct BitMap *bm, int tuned );

// Run a fixed integer workload as an independent clock sensitivity check.
extern void clock_probe( void );

static struct timerequest timerReq;
static ULONG hz;
static UBYTE *source;
enum { CAPACITY = 640 * 512, PAD = 64, ROUNDS = 5 };
static UBYTE expected[8][16][80];
static const char *methods[] = { "SDL_Flip", "bm", "bm_040" };

// Time a short interval, allowing the low 32 bits to wrap.
static ULONG ticks( void )
{
    struct Device *TimerBase = timerReq.tr_node.io_Device;
    struct EClockVal t;
    hz = ReadEClock( &t );
    return t.ev_lo;
}

// Make sixteen different rows and their planar reference outside the timer.
static void pattern( SDL_Surface *s )
{
    unsigned seed = 1985;
    memset( expected, 0, sizeof( expected ) );
    for ( int y = 0; y < 16; ++y )
    {
        for ( int x = 0; x < s->w; ++x )
        {
            seed = 1664525U * seed + 1013904223U;
            UBYTE pixel = seed >> 24;
            source[y * s->w + x] = pixel;
            for ( int p = 0; p < 8; ++p )
            {
                if ( pixel & (1<<p) )
                {
                    expected[p][y][x / 8] |= 128 >> (x&7);
                }
            }
        }
    }
    for ( int y = 16; y < s->h; ++y )
    {
        memcpy( source + y * s->w, source + (y&15) * s->w, s->w );
    }
    memcpy( s->pixels, source, s->w * s->h );
}

// Check every displayed bit and sample through graphics.library as well.
static int verify( struct GfxBase *GfxBase, SDL_Surface *s, struct RastPort *rp )
{
    struct BitMap *bm = rp->BitMap;
    for ( int p = 0; p < 8; ++p )
    {
        for ( int y = 0; y < s->h; ++y )
        {
            if ( memcmp( bm->Planes[p] + y * bm->BytesPerRow, expected[p][y & 15], s->w / 8 ) )
            {
                printf( "FAIL plane %d row %d\n", p, y );
                return 0;
            }
        }
    }
    for ( int i = 0; i <= 32; ++i )
    {
        int x = (s->w-1) * i / 32;
        int y = (s->h-1) * ((i*13)%33) / 32;
        if ( ReadPixel( rp, x, y ) != source[y * s->w + x] )
        {
            return 0;
        }
    }
    return 1;
}

// Draw the same image on the live screen, draining pending blits on all paths.
static int draw( struct GfxBase *GfxBase, SDL_Surface *s, struct RastPort *rp, int method )
{
    if ( method )
    {
        call_bitmap( s->w, s->h, source, rp->BitMap, method - 1 );
    }
    else if ( SDL_Flip( s ) )
    {
        return 0;
    }
    WaitBlit( );
    return 1;
}

// Check all three outputs after clearing, then rotate order over five rounds.
static int measure( struct GfxBase *GfxBase, int width, int height, int n )
{
    SDL_Surface *s = SDL_SetVideoMode( width, height, 8, SDL_FULLSCREEN | SDL_HWPALETTE );
    struct Window *w = SDL_AmigaWindowAddr( );
    if ( !s || !w || !(s->flags & SDL_FULLSCREEN) || s->format->BitsPerPixel != 8 ||
         s->w != width || s->h != height || s->pitch != width || !(TypeOfMem( s->pixels ) & MEMF_FAST) ||
         w->LeftEdge || w->TopEdge || w->Width != width || w->Height != height )
    {
        return 0;
    }
    SDL_ShowCursor( SDL_DISABLE );
    SDL_PumpEvents( );
    struct RastPort *rp = w->RPort;
    struct BitMap *bm = rp->BitMap;
    if ( bm->Depth != 8 || bm->BytesPerRow < width / 8 || bm->Rows < height )
    {
        return 0;
    }
    for ( int p = 0; p < 8; ++p )
    {
        if ( !bm->Planes[p] || !(TypeOfMem( bm->Planes[p] ) & MEMF_CHIP) )
        {
            return 0;
        }
    }
    printf( "MODE %d %d pitch=%u BPR=%u id=%08lx\n", width, height, s->pitch, bm->BytesPerRow,
            GetVPModeID( &w->WScreen->ViewPort ) );
    pattern( s );
    for ( int k = 0; k < n; ++k )
    {
        SetRast( rp, 0 );
        WaitBlit( );
        if ( !draw( GfxBase, s, rp, k ) || !verify( GfxBase, s, rp ) )
        {
            printf( "FAIL %s\n", methods[k] );
            return 0;
        }
    }
    ULONG times[ROUNDS][3];
    for ( int r = 0; r < ROUNDS; ++r )
    {
        for ( int i = 0; i < n; ++i )
        {
            int k = (r+i) % n;
            ULONG start = ticks( );
            if ( !draw( GfxBase, s, rp, k ) )
            {
                return 0;
            }
            times[r][k] = ticks( ) - start;
        }
    }
    for ( int k = 0; k < n; ++k )
    {
        printf( "TIME %d %d %s", width, height, methods[k] );
        for ( int r = 0; r < ROUNDS; ++r )
        {
            printf( " %lu", times[r][k] );
        }
        putchar( '\n' );
    }
    return 1;
}

// Repeat the same PAL workload with the pre-integration or rebuilt static SDL.
int main( int argc, char **argv )
{
    const int modes[][2] = { { 320, 200 }, { 320, 240 }, { 320, 256 }, { 640, 256 },
                             { 640, 400 }, { 640, 480 }, { 640, 512 } };
    char driver[16];
    int n = argc > 1 && !strcmp( argv[1], "--flip" ) ? 1 : 3;
    setvbuf( stdout, NULL, _IONBF, 0 );
    printf( "AttnFlags=%04x\n", SysBase->AttnFlags );
    struct GfxBase *gfx = (struct GfxBase *)OpenLibrary( "graphics.library", 40 );
    int timer = !OpenDevice( TIMERNAME, UNIT_ECLOCK, (struct IORequest *)&timerReq, 0 );
    source = AllocMem( CAPACITY + PAD, MEMF_FAST | MEMF_CLEAR );
    int ok = timer && gfx && source && SDL_Init( SDL_INIT_VIDEO ) == 0 &&
             SDL_VideoDriverName( driver, sizeof( driver ) ) && !strcmp( driver, "AGA" );
    if ( ok )
    {
        ticks( );
        printf( "HZ %lu\n", hz );
        for ( int i = 0; i < 5; ++i )
        {
            ULONG start = ticks( );
            clock_probe( );
            ULONG delta = ticks( ) - start;
            printf( "PROBE %lu\n", delta );
        }
        for ( unsigned i = 0; ok && i < sizeof( modes ) / sizeof( modes[0] ); ++i )
        {
            ok = measure( gfx, modes[i][0], modes[i][1], n );
        }
    }
    if ( !ok )
    {
        printf( "FAIL C2P %s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    if ( source )
    {
        FreeMem( source, CAPACITY + PAD );
    }
    if ( timer )
    {
        CloseDevice( (struct IORequest *) &timerReq );
    }
    if ( gfx )
    {
        CloseLibrary( (struct Library *)gfx );
    }
    if ( ok )
    {
        puts( "PASS C2P" );
        return 0;
    }
    return 10;
}
