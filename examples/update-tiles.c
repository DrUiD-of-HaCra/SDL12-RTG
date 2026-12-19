/* Send just the changed tiles to SDL once per frame. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>

enum { COLS = 20, ROWS = 12, SIDE = 16 };

// Move a diagonal band of colour across a dark checkerboard.
static int draw( SDL_Surface *screen, int step, Uint8 cells[ROWS][COLS] )
{
    SDL_Rect dirty[ROWS * COLS];
    int count = 0;
    for ( int y = 0; y < ROWS; ++y )
    {
        for ( int x = 0; x < COLS; ++x )
        {
            int age = (step + COLS - x + y / 2) % COLS;
            Uint8 color = age < 5 ? 6 - age : (x+y) & 1;
            if ( cells[y][x] == color )
            {
                continue;
            }
            SDL_Rect tile = { x * SIDE, y * SIDE, SIDE, SIDE };
            if ( SDL_FillRect( screen, &tile, color ) < 0 )
            {
                return -1;
            }
            cells[y][x] = color;
            dirty[count++] = tile;
        }
    }
    if ( count )
    {
        SDL_UpdateRects( screen, count, dirty );
    }
    return 0;
}

// Run on an 8-bit software surface for four seconds or until Esc.
int main( int argc, char **argv )
{
    (void)argc;
    (void)argv;
    SDL_Color palette[] = {
        { 14, 21, 43, 0 }, { 24, 35, 62, 0 }, { 32, 54, 95, 0 },
        { 38, 91, 145, 0 }, { 43, 149, 183, 0 }, { 65, 217, 196, 0 },
        { 246, 232, 137, 0 }
    };
    Uint8 cells[ROWS][COLS];
    SDL_memset( cells, 255, sizeof( cells ) );
    if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) < 0 )
    {
        puts( SDL_GetError( ) );
        return 10;
    }
    SDL_WM_SetCaption( "SDL_UpdateRects", NULL );
    SDL_Surface *screen = SDL_SetVideoMode( COLS * SIDE, ROWS * SIDE, 8, SDL_SWSURFACE );
    int ok = screen && SDL_SetColors( screen, palette, 0, SDL_arraysize( palette ) );
    Uint32 start = SDL_GetTicks( );
    int step = 0;
    while ( ok && SDL_GetTicks( ) - start < 4000 )
    {
        SDL_Event event;
        while ( SDL_PollEvent( &event ) )
        {
            if ( event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) )
            {
                SDL_Quit( );
                return 0;
            }
        }
        ok = draw( screen, step++, cells ) == 0;
        SDL_Delay( 60 );
    }
    if ( !ok )
    {
        puts( SDL_GetError( ) );
    }
    SDL_Quit( );
    return ok ? 0 : 10;
}
