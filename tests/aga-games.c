/* SDL 1.2 AGA integration probe. Upstream MIT sources stay in the build tree. */
#include <SDL/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <intuition/screens.h>

static int width, height, pages, submitted, failed;
static Uint8 *displayed;

// Replace only the desktop video request with the selected AGA mode.
static SDL_Surface *open_game( void )
{
    Uint32 flags = SDL_FULLSCREEN | SDL_HWPALETTE;
    if ( pages == 2 )
    {
        flags |= SDL_DOUBLEBUF;
    }
    return SDL_SetVideoMode( width, height, 8, flags );
}

// Keep the submitted pointer for readback after the native page switch.
static int submit( SDL_Surface *screen )
{
    displayed = screen->pixels;
    ++submitted;
    int status = SDL_Flip( screen );
    if ( status )
    {
        failed = 1;
    }
    return status;
}

#define main upstream_main
#define SDL_SetVideoMode( w, h, b, f ) open_game( )
#define SDL_Flip( s ) submit( s )
#ifdef GAME_SNAKE
#include "snake.c"
#elif defined( GAME_SOFT_DOUBLE )
// Isolate the single-precision multiply issue on the no-FPU Workbench image.
// Include system headers first and limit type substitution to the game source.
#include <math.h>
#include <stdbool.h>
#define float double
#define atan2f atan2
#define sinf sin
#define cosf cos
#include "gravity.c"
#undef cosf
#undef sinf
#undef atan2f
#undef float
#else
#include "gravity.c"
#endif
#undef main
#undef SDL_SetVideoMode
#undef SDL_Flip

// Repeat the same turns or mouse clicks for each presentation mode.
static int play_frame( State *state, int frame )
{
    SDL_Event event = { 0 };
#ifdef GAME_SNAKE
    const SDLKey keys[] = { SDLK_RIGHT, SDLK_DOWN, SDLK_LEFT, SDLK_UP };
    if ( frame % 4 == 0 )
    {
        event.type = SDL_KEYDOWN;
        event.key.state = SDL_PRESSED;
        event.key.keysym.sym = keys[(frame/4)%4];
    }
#else
    int expected_hidden = planetIsHidden( state );
    if ( frame % 16 == 0 )
    {
        event.type = SDL_MOUSEBUTTONDOWN;
        event.button.state = SDL_PRESSED;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.x = width / 2;
        event.button.y = height / 2 + 50;
        expected_hidden = !expected_hidden;
    }
    if ( cometIsOutOfBounds( state ) )
    {
        expected_hidden = 1;
    }
#endif
    if ( event.type && SDL_PushEvent( &event ) < 0 )
    {
        return 0;
    }
    update( state );
#ifdef GAME_SNAKE
    if ( state->crashed )
    {
        return 0;
    }
#else
    if ( planetIsHidden( state ) != expected_hidden )
    {
        return 0;
    }
#endif
    draw( state );
    return !failed && submitted == frame + 1;
}

// Compare sampled screen pixels and every byte of the submitted image outside timing.
static int verify_frame( struct GfxBase *GfxBase, SDL_Surface *screen, Uint32 *checksum )
{
    struct Screen *sc = SDL_AmigaWindowAddr( )->WScreen;
    if ( sc->RastPort.BitMap != sc->ViewPort.RasInfo->BitMap )
    {
        return 0;
    }
    WaitBlit( );
    int lit = 0;
    for ( int y = 0; y < screen->h; ++y )
    {
        const Uint8 *row = displayed + y * screen->pitch;
        for ( int x = 0; x < screen->w; ++x )
        {
            *checksum = (*checksum * 33) ^ row[x];
        }
        if ( y % 11 == 0 )
        {
            for ( int x = 0; x < screen->w; x += 11 )
            {
                if ( ReadPixel( &sc->RastPort, x, y ) != row[x] )
                {
                    return 0;
                }
                lit += row[x] != 0;
            }
        }
    }
    return lit > 0;
}

// Keep original init, update and draw functions and replace wall-clock pacing.
static int run_game( struct GfxBase *GfxBase, Uint32 *checksum )
{
    State state = { 0 };
    submitted = failed = 0;
    init( &state );
    SDL_ShowCursor( SDL_DISABLE );
    SDL_Surface *s = state.screenp;
    char driver[16];
    int ok = SDL_VideoDriverName( driver, sizeof( driver ) ) && !strcmp( driver, "AGA" ) &&
             s->w == width && s->h == height && s->pitch == width && s->format->BitsPerPixel == 8 &&
             (s->flags & SDL_FULLSCREEN) && !!(s->flags & SDL_DOUBLEBUF) == (pages == 2);
    srand( 1234 );
#ifdef GAME_SNAKE
    state.cellSize = width / 20;
    state.gridHeight = 12;
    state.headp->x = 5;
    state.headp->y = 3;
    state.direction = RIGHT;
    state.food.x = 7;
    state.food.y = 3;
#else
    state.screenWidth = width;
    state.screenHeight = height;
#endif
    *checksum = 5381;
    for ( int i = 0; ok && i < 4; ++i )
    {
        ok = play_frame( &state, i ) && verify_frame( GfxBase, s, checksum );
    }
    Uint32 start = SDL_GetTicks( );
    for ( int i = 4; ok && i < 52; ++i )
    {
        ok = play_frame( &state, i );
    }
    Uint32 elapsed = SDL_GetTicks( ) - start;
    ok = ok && elapsed && verify_frame( GfxBase, s, checksum );
    printf( "%dx%d pages=%d pitch=%u frames=%d ms=%lu digest=%08lx ok=%d\n",
            width, height, pages, s->pitch, submitted > 4 ? submitted - 4 : 0,
            (ULONG)elapsed, (ULONG)*checksum, ok );
#ifdef GAME_SNAKE
    free( state.ring.firstp );
#endif
    if ( !ok )
    {
        printf( "FAIL submitted=%d %s\n", submitted, SDL_GetError( ) );
    }
    SDL_Quit( );
    return ok;
}

// Require equal game images for one and two pages at both resolutions.
int main( void )
{
    setvbuf( stdout, NULL, _IONBF, 0 );
    struct GfxBase *gfx = (struct GfxBase *)OpenLibrary( "graphics.library", 40 );
    int ok = gfx != NULL;
    for ( width = 320; ok && width <= 640; width *= 2 )
    {
        height = width * 5 / 8;
        Uint32 sums[2];
        for ( pages = 1; ok && pages <= 2; ++pages )
        {
            ok = run_game( gfx, &sums[pages-1] );
        }
        ok = ok && sums[0] == sums[1];
    }
    if ( gfx )
    {
        CloseLibrary( (struct Library *)gfx );
    }
    puts( ok ? "PASS AGA game" : "FAIL AGA game" );
    return ok ? 0 : 10;
}
