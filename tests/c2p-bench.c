/* Full-frame AGA comparison. See docs/C2P.md for Kalms sources and limits. */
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

enum { WIDTH = 320, ROW = 40, PLANE = 10240, SIZE = 8 * PLANE, PAD = 64, ROUNDS = 5 };

// Register-based assembly entry, only called via kalms_call.
typedef void (*Converter)( void );

// Set up registers for a Kalms entry point.
extern void kalms_call( Converter fn, int height, void *src, void *dst );

// Initialize generic conversion.
extern void c2p1x1_8_c5_gen_init( void );

// Convert to fixed-stride planes.
extern void c2p1x1_8_c5_gen( void );

// Initialize 030 without code modification.
extern void c2p1x1_8_c5_030_init( void );

// Run the first 030 converter.
extern void c2p1x1_8_c5_030( void );

// Initialize two-pass 030 without code modification.
extern void c2p1x1_8_c5_030_2_init( void );

// Run the second 030 converter.
extern void c2p1x1_8_c5_030_2( void );

// Initialize 040 plane spacing.
extern void c2p1x1_8_c5_040_init( void );

// Run the 040 converter.
extern void c2p1x1_8_c5_040( void );

// Convert using independent plane pointers.
extern void c2p1x1_8_c5_bm( void );

// Convert using the 040 bitmap implementation.
extern void c2p1x1_8_c5_bm_040( void );

enum Operation { FLIP, WCP, COPY, LINEAR, BITMAP };
enum Target { SCREEN, FAST, CHIP };
static const char *names[] = { "screen", "fast", "chip" };
static struct Method
{
    const char *name;
    enum Operation op;
    Converter init, convert;
} methods[] = {
    { "SDL_Flip", FLIP, NULL, NULL },
    { "WriteChunkyPixels", WCP, NULL, NULL },
    { "copy", COPY, NULL, NULL },
    { "gen", LINEAR, c2p1x1_8_c5_gen_init, c2p1x1_8_c5_gen },
    { "030", LINEAR, c2p1x1_8_c5_030_init, c2p1x1_8_c5_030 },
    { "030_2", LINEAR, c2p1x1_8_c5_030_2_init, c2p1x1_8_c5_030_2 },
    { "040", LINEAR, c2p1x1_8_c5_040_init, c2p1x1_8_c5_040 },
    { "bm", BITMAP, NULL, c2p1x1_8_c5_bm },
    { "bm_040", BITMAP, NULL, c2p1x1_8_c5_bm_040 }
};

static struct timerequest timerReq;
static ULONG hz;
static Uint8 *source, *expected, *storage[3];
static struct BitMap buffers[3], *maps[3];
static SDL_Surface *surface;
static struct RastPort *port;

// Read the low word for short unsigned intervals.
static ULONG ticks( void )
{
    struct Device *TimerBase = timerReq.tr_node.io_Device;
    struct EClockVal t;
    hz = ReadEClock( &t );
    return t.ev_lo;
}

// Build a reference bit by bit, leaving gaps zero for the shorter mode.
static void pattern( int height )
{
    ULONG seed = 1985;
    memset( expected, 0, SIZE );
    for ( int i = 0; i < WIDTH * height; ++i )
    {
        seed = seed * 1664525UL + 1013904223UL;
        source[i] = seed >> 24;
        for ( int p = 0; p < 8; ++p )
        {
            if ( source[i] & (1<<p) )
            {
                expected[p * PLANE + i / 8] |= 128 >> (i&7);
            }
        }
    }
    memcpy( surface->pixels, source, WIDTH * height );
}

// Present a full frame or measure the planar copy independently.
static int draw( struct GfxBase *GfxBase, struct Method *m, struct BitMap *bm )
{
    int h = surface->h;
    switch ( m->op )
    {
        case FLIP:
            return SDL_Flip( surface );
        case WCP:
            WriteChunkyPixels( port, 0, 0, WIDTH - 1, h - 1, source, WIDTH );
            break;
        case COPY:
            for ( int p = 0; p < 8; ++p )
            {
                memcpy( bm->Planes[p], expected + p * PLANE, ROW * h );
            }
            break;
        default:
            kalms_call( m->convert, h, source, m->op == BITMAP ? (void *)bm : bm->Planes[0] );
            break;
    }
    return 0;
}

// Verify the full visible image and check spare bytes or system pixel readback.
static int verify( struct GfxBase *GfxBase, int target )
{
    int h = surface->h;
    struct BitMap *bm = maps[target];
    for ( int p = 0; p < 8; ++p )
    {
        for ( int y = 0; y < h; ++y )
        {
            if ( memcmp( bm->Planes[p] + y * bm->BytesPerRow, expected + p * PLANE + y * ROW, ROW ) )
            {
                printf( "FAIL plane=%d row=%d\n", p, y );
                return 0;
            }
        }
    }
    if ( target == SCREEN )
    {
        for ( int i = 0; i <= 32; ++i )
        {
            int x = (WIDTH-1) * i / 32;
            int y = (h-1) * ((i*13)%33) / 32;
            if ( ReadPixel( port, x, y ) != source[y * WIDTH + x] )
            {
                printf( "FAIL ReadPixel %d %d\n", x, y );
                return 0;
            }
        }
    }
    else
    {
        Uint8 *base = storage[target];
        for ( int i = 0; i < PAD; ++i )
        {
            if ( base[i] != 0xa5 || base[PAD + SIZE + i] != 0xa5 )
            {
                return 0;
            }
        }
        if ( memcmp( base + PAD, expected, SIZE ) )
        {
            return 0;
        }
    }
    return 1;
}

// Clear, warm up, validate, then sample batches lasting about 50 ms.
static int sample( struct GfxBase *GfxBase, struct Method *m, int target, int round )
{
    int h = surface->h;
    struct BitMap *bm = maps[target];
    if ( target == SCREEN )
    {
        SetRast( port, 0 );
        WaitBlit( );
    }
    else
    {
        memset( storage[target], 0xa5, SIZE + 2 * PAD );
        memset( storage[target] + PAD, 0, SIZE );
    }
    if ( m->init )
    {
        kalms_call( m->init, h, NULL, NULL );
    }
    if ( draw( GfxBase, m, bm ) )
    {
        return 0;
    }
    WaitBlit( );
    if ( !verify( GfxBase, target ) )
    {
        return 0;
    }
    int count = 0;
    ULONG start = ticks( ), elapsed;
    do
    {
        if ( draw( GfxBase, m, bm ) )
        {
            return 0;
        }
        if ( target == SCREEN )
        {
            WaitBlit( );
        }
        ++count;
        elapsed = ticks( ) - start;
    }
    while ( elapsed < hz / 20 && count < 512 );
    printf( "TIME %d %s %s %d %d %lu\n", h, m->name, names[target], round, count, elapsed );
    return elapsed && verify( GfxBase, target );
}

// Only write directly to a private 8-plane AGA screen with a zero origin.
static int run_mode( struct GfxBase *GfxBase, int height )
{
    surface = SDL_SetVideoMode( WIDTH, height, 8, SDL_FULLSCREEN | SDL_HWPALETTE );
    struct Window *w = SDL_AmigaWindowAddr( );
    if ( !surface || !w || !(surface->flags & SDL_FULLSCREEN) || surface->pitch != WIDTH ||
         surface->format->BitsPerPixel != 8 || surface->w != WIDTH || surface->h != height ||
         w->LeftEdge || w->TopEdge || w->Width != WIDTH || w->Height != height ||
         w->BorderLeft || w->BorderTop || !(TypeOfMem( surface->pixels ) & MEMF_FAST) )
    {
        return 0;
    }
    SDL_ShowCursor( SDL_DISABLE );
    SDL_PumpEvents( );
    port = w->RPort;
    struct BitMap *display = port->BitMap;
    if ( display->Depth != 8 || display->BytesPerRow < ROW || display->Rows < height )
    {
        return 0;
    }
    maps[SCREEN] = display;
    printf( "MODE 320x%dx8 pitch=%u BPR=%u rows=%u mode=%08lx\n", height, surface->pitch,
            display->BytesPerRow, display->Rows, GetVPModeID( &w->WScreen->ViewPort ) );
    for ( int p = 0; p < 8; ++p )
    {
        if ( !display->Planes[p] || !(TypeOfMem( display->Planes[p] ) & MEMF_CHIP) )
        {
            return 0;
        }
        printf( "PLANE %d offset=%ld\n", p, (LONG)display->Planes[p] - (LONG)display->Planes[0] );
    }
    for ( int t = FAST; t <= CHIP; ++t )
    {
        maps[t] = &buffers[t];
        InitBitMap( maps[t], 8, WIDTH, height );
        for ( int p = 0; p < 8; ++p )
        {
            maps[t]->Planes[p] = storage[t] + PAD + PLANE * p;
        }
    }
    pattern( height );
    int n = sizeof( methods ) / sizeof( methods[0] );
    for ( int round = 1; round <= ROUNDS; ++round )
    {
        for ( int i = 0; i < n; ++i )
        {
            struct Method *m = &methods[round % 2 ? i : n - 1 - i];
            int first = m->op == COPY ? CHIP : m->op == LINEAR ? FAST : SCREEN;
            int last = m->op <= WCP ? SCREEN : CHIP;
            for ( int t = first; t <= last; ++t )
            {
                if ( !sample( GfxBase, m, t, round ) )
                {
                    printf( "FAIL %s %s round=%d\n", m->name, names[t], round );
                    return 0;
                }
            }
        }
    }
    return 1;
}

// Use a padded Fast RAM source so assembly lookahead stays in allocated memory.
int main( void )
{
    char driver[16];
    setvbuf( stdout, NULL, _IONBF, 0 );
    printf( "AttnFlags=%04x\n", SysBase->AttnFlags );
    struct GfxBase *gfx = (struct GfxBase *)OpenLibrary( "graphics.library", 40 );
    int timer = !OpenDevice( TIMERNAME, UNIT_ECLOCK, (struct IORequest *)&timerReq, 0 );
    if ( timer )
    {
        ticks( );
        printf( "HZ %lu\n", hz );
    }
    source = AllocMem( SIZE + PAD, MEMF_FAST | MEMF_CLEAR );
    expected = AllocMem( SIZE, MEMF_FAST );
    storage[FAST] = AllocMem( SIZE + 2 * PAD, MEMF_FAST );
    storage[CHIP] = AllocMem( SIZE + 2 * PAD, MEMF_CHIP );
    int ok = gfx && timer && hz && source && expected && storage[FAST] && storage[CHIP] &&
             SDL_Init( SDL_INIT_VIDEO ) == 0 && SDL_VideoDriverName( driver, sizeof( driver ) ) &&
             !strcmp( driver, "AGA" ) && run_mode( gfx, 200 ) && run_mode( gfx, 256 );
    if ( !ok )
    {
        printf( "FAIL C2P %s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    if ( source )
    {
        FreeMem( source, SIZE + PAD );
    }
    if ( expected )
    {
        FreeMem( expected, SIZE );
    }
    for ( int t = FAST; t <= CHIP; ++t )
    {
        if ( storage[t] )
        {
            FreeMem( storage[t], SIZE + 2 * PAD );
        }
    }
    if ( timer )
    {
        CloseDevice( (struct IORequest *)&timerReq );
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
