/* SDL 1.2 digital joystick, CD32 and relative mouse example. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>

// Wrap the marker around the window even when motion exceeds a whole screen.
static int wrap( int value, int size )
{
    return (value % size + size) % size;
}

// Draw a moving marker and one indicator per joystick button.
int main( void )
{
    if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_JOYSTICK ) < 0 )
    {
        puts( SDL_GetError( ) );
        return 1;
    }
    SDL_Surface *screen = SDL_SetVideoMode( 320, 200, 16, SDL_SWSURFACE );
    if ( !screen )
    {
        puts( SDL_GetError( ) );
        SDL_Quit( );
        return 1;
    }
    SDL_Joystick *stick = SDL_NumJoysticks( ) ? SDL_JoystickOpen( 0 ) : NULL;
    SDL_WM_SetCaption( "Input | Space: grab mouse | Esc: quit", NULL );
    puts( stick ? SDL_JoystickName( 0 ) : "Mouse only" );
    int running = 1;
    SDL_Rect marker = { 156, 88, 8, 8 };
    Uint32 lit = SDL_MapRGB( screen->format, 82, 240, 171 );
    Uint32 dim = SDL_MapRGB( screen->format, 61, 77, 95 );
    while ( running )
    {
        SDL_Event event;
        while ( SDL_PollEvent( &event ) )
        {
            if ( event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) )
            {
                running = 0;
            }
            if ( event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_SPACE )
            {
                SDL_GrabMode next = SDL_WM_GrabInput( SDL_GRAB_QUERY ) == SDL_GRAB_ON ? SDL_GRAB_OFF : SDL_GRAB_ON;
                SDL_ShowCursor( SDL_WM_GrabInput( next ) == SDL_GRAB_ON ? SDL_DISABLE : SDL_ENABLE );
                SDL_GetRelativeMouseState( NULL, NULL );
            }
        }
        int dx = 0;
        int dy = 0;
        if ( SDL_WM_GrabInput( SDL_GRAB_QUERY ) == SDL_GRAB_ON )
        {
            SDL_GetRelativeMouseState( &dx, &dy );
        }
        SDL_FillRect( screen, NULL, SDL_MapRGB( screen->format, 17, 26, 40 ) );
        if ( stick )
        {
            dx += SDL_JoystickGetAxis( stick, 0 ) / 8191;
            dy += SDL_JoystickGetAxis( stick, 1 ) / 8191;
            for ( int i = 0; i < SDL_JoystickNumButtons( stick ); ++i )
            {
                SDL_Rect lamp = { 8 + 44 * i, 180, 39, 12 };
                SDL_FillRect( screen, &lamp, SDL_JoystickGetButton( stick, i ) ? lit : dim );
            }
        }
        marker.x = wrap( marker.x + dx, screen->w - marker.w + 1 );
        marker.y = wrap( marker.y + dy, 172 );
        SDL_FillRect( screen, &marker, lit );
        SDL_Flip( screen );
        SDL_Delay( 16 );
    }
    if ( stick )
    {
        SDL_JoystickClose( stick );
    }
    SDL_Quit( );
    return 0;
}
