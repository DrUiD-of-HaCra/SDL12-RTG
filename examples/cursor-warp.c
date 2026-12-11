/* SDL12-RTG, LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>

// Show an eight-pixel crosshair and move it to the centre of the window.
int main( void )
{
    Uint8 cross[8] = { 0x10, 0x10, 0x10, 0xfe, 0x10, 0x10, 0x10, 0 };
    Uint8 mask[8] = { 0x38, 0x38, 0xfe, 0xff, 0xfe, 0x38, 0x38, 0x10 };
    if ( SDL_Init( SDL_INIT_VIDEO ) < 0 )
    {
        fprintf( stderr, "%s\n", SDL_GetError( ) );
        return 1;
    }
    SDL_Surface *screen = SDL_SetVideoMode( 320, 160, 32, SDL_SWSURFACE );
    SDL_Cursor *original = SDL_GetCursor( );
    SDL_Cursor *cursor = screen ? SDL_CreateCursor( cross, mask, 8, 8, 3, 3 ) : NULL;
    if ( !cursor )
    {
        fprintf( stderr, "%s\n", SDL_GetError( ) );
        SDL_Quit( );
        return 1;
    }
    SDL_WM_SetCaption( "Crosshair | Space: centre | Esc: quit", NULL );
    SDL_SetCursor( cursor );
    SDL_WarpMouse( screen->w / 2, screen->h / 2 );
    SDL_Event event;
    int ok;
    while ( (ok = SDL_WaitEvent( &event )) )
    {
        if ( event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) )
        {
            break;
        }
        if ( event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_SPACE )
        {
            SDL_WarpMouse( screen->w / 2, screen->h / 2 );
        }
    }
    SDL_SetCursor( original );
    SDL_FreeCursor( cursor );
    SDL_Quit( );
    return ok ? 0 : 1;
}
