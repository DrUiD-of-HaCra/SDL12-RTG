/* SDL12-RTG, LGPL-2.1-or-later. Experimental software gamma on a static image. */
#include <SDL/SDL.h>
#include <stdio.h>

// Display a grey gradient and briefly invert the red channel using a gamma ramp.
int main( void )
{
    if ( SDL_Init( SDL_INIT_VIDEO ) < 0 )
    {
        fprintf( stderr, "%s\n", SDL_GetError( ) );
        return 1;
    }
    SDL_Surface *screen = SDL_SetVideoMode( 256, 96, 32, SDL_SWSURFACE );
    Uint16 saved[3][256], red[256];
    if ( !screen || SDL_GetGammaRamp( saved[0], saved[1], saved[2] ) < 0 )
    {
        fprintf( stderr, "%s\n", SDL_GetError( ) );
        SDL_Quit( );
        return 1;
    }
    SDL_WM_SetCaption( "Software gamma | Watch the gradient", NULL );
    for ( int i = 0; i < 256; ++i )
    {
        SDL_Rect stripe = { i, 0, 1, screen->h };
        SDL_FillRect( screen, &stripe, SDL_MapRGB( screen->format, i, i, i ) );
        red[i] = (255-i) * 257;
    }
    int ok = SDL_Flip( screen ) == 0;
    if ( ok )
    {
        SDL_Delay( 1000 );
        ok = SDL_SetGammaRamp( red, saved[1], saved[2] ) == 0;
    }
    if ( ok )
    {
        SDL_Delay( 1500 );
        ok = SDL_SetGammaRamp( saved[0], saved[1], saved[2] ) == 0;
        SDL_Delay( 750 );
    }
    if ( !ok )
    {
        fprintf( stderr, "%s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    return ok ? 0 : 1;
}
