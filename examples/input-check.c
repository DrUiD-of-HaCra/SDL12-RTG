/* SDL 1.2 joystick, gamepad and relative mouse example. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>

// Wrap the marker around the window even when motion exceeds a whole screen.
static int wrap( int value, int size )
{
    return (value % size + size) % size;
}

// Show the right stick as an orange dot and the two triggers as separate bars.
static void draw_analogs( SDL_Surface *screen, SDL_Joystick *stick, Uint32 dim, Uint32 accent )
{
    int x = SDL_JoystickGetAxis( stick, 2 ) / 256;
    int y = SDL_JoystickGetAxis( stick, 3 ) / 512;
    SDL_Rect dot = { 157 + x, 76 + y, 6, 6 };
    SDL_FillRect( screen, &dot, accent );
    for ( int i = 0; i < 2; ++i )
    {
        SDL_Rect bar = { 8 + 156 * i, 164, 148, 8 };
        SDL_FillRect( screen, &bar, dim );
        int value = SDL_JoystickGetAxis( stick, 4 + i );
        if ( value > 0 )
        {
            bar.w = (value*148 + 32766) / 32767;
            SDL_FillRect( screen, &bar, accent );
        }
    }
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
    Uint32 accent = SDL_MapRGB( screen->format, 255, 164, 72 );
    int extended = stick && SDL_JoystickNumAxes( stick ) >= 6;
    int buttons = stick ? SDL_JoystickNumButtons( stick ) : 0;
    int spacing = buttons > 7 ? 304 / buttons : 44;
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
            if ( SDL_JoystickNumHats( stick ) )
            {
                Uint8 hat = SDL_JoystickGetHat( stick, 0 );
                dx += (hat&SDL_HAT_RIGHT) ? 4 : (hat&SDL_HAT_LEFT) ? -4 : 0;
                dy += (hat&SDL_HAT_DOWN) ? 4 : (hat&SDL_HAT_UP) ? -4 : 0;
            }
            if ( extended )
            {
                draw_analogs( screen, stick, dim, accent );
            }
            for ( int i = 0; i < buttons; ++i )
            {
                SDL_Rect lamp = { 8 + spacing * i, 180, spacing - 5, 12 };
                SDL_FillRect( screen, &lamp, SDL_JoystickGetButton( stick, i ) ? lit : dim );
            }
        }
        marker.x = wrap( marker.x + dx, screen->w - marker.w + 1 );
        marker.y = wrap( marker.y + dy, extended ? 156 : 172 );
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
