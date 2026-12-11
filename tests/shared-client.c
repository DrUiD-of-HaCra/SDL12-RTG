/* Native client of the SDL12RTG shared library. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>

// Open an RTG window and present one frame through the shared SDL API.
int main( void )
{
    SDL_Surface *screen;
    Uint32 color;

    if ( SDL_Init( SDL_INIT_VIDEO ) < 0 )
    {
        printf( "FAIL SDL_Init: %s\n", SDL_GetError( ) );
        return 1;
    }
    screen = SDL_SetVideoMode( 320, 200, 16, SDL_SWSURFACE );
    if ( !screen )
    {
        printf( "FAIL SDL_SetVideoMode: %s\n", SDL_GetError( ) );
        SDL_Quit( );
        return 1;
    }
    color = SDL_MapRGB( screen->format, 32, 96, 160 );
    if ( SDL_FillRect( screen, NULL, color ) < 0 || SDL_Flip( screen ) < 0 )
    {
        printf( "FAIL shared RTG frame: %s\n", SDL_GetError( ) );
        SDL_Quit( );
        return 1;
    }
    SDL_Quit( );
    puts( "PASS: shared SDL client completed" );
    return 0;
}
