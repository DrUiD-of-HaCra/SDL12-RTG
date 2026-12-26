/* Native SDL joystick checks for AmigaOS 3.1. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>
#include <string.h>

#ifdef TEST_JOY_SAMPLES
#include <inline/lowlevel.h>
#include <inline/exec.h>
#include <libraries/lowlevel_ext.h>
static ULONG sample[4];
static ULONG analog[4];
#undef FindSemaphore
#define FindSemaphore( name ) ((void)(name), NULL)
#undef ReadJoyPort
#define ReadJoyPort( port ) (((port)&JP_ANALOGUE_PORT_MAGIC) ? analog[(port)&3] : sample[port])
#include "../joystick/SDL_sysjoystick.c"

// Count changes and match each axis or button event with the public state.
static int changes( SDL_Joystick *stick, int axes, int down, int up )
{
    SDL_Event event;
    SDL_JoystickUpdate( );
    while ( SDL_PollEvent( &event ) )
    {
        if ( event.type == SDL_JOYAXISMOTION )
        {
            if ( event.jaxis.which || event.jaxis.value != SDL_JoystickGetAxis( stick, event.jaxis.axis ) )
            {
                return 0;
            }
            --axes;
        }
        if ( event.type == SDL_JOYBUTTONDOWN || event.type == SDL_JOYBUTTONUP )
        {
            if ( event.jbutton.which || event.jbutton.state != SDL_JoystickGetButton( stick, event.jbutton.button ) )
            {
                return 0;
            }
            if ( event.type == SDL_JOYBUTTONDOWN )
            {
                --down;
            }
            else
            {
                --up;
            }
        }
    }
    return !axes && !down && !up;
}

// Feed reproducible lowlevel.library words through the real driver and SDL queue.
static int test_samples( void )
{
    sample[0] = JP_TYPE_MOUSE | JPF_BUTTON_RED | 0xffff;
    sample[1] = JP_TYPE_GAMECTLR;
    if ( SDL_InitSubSystem( SDL_INIT_JOYSTICK ) || SDL_NumJoysticks( ) != 1 )
    {
        return 0;
    }
    SDL_Joystick *stick = SDL_JoystickOpen( 0 );
    if ( !stick || SDL_JoystickNumButtons( stick ) != 7 || !strstr( SDL_JoystickName( 0 ), "CD32" ) )
    {
        return 0;
    }
    SDL_ClearError( );
    if ( SDL_JoystickIndex( NULL ) != -1 || !*SDL_GetError( ) || SDL_JoystickIndex( stick ) != 0 )
    {
        return 0;
    }
    SDL_ClearError( );
    sample[1] |= JPF_JOY_LEFT | JPF_JOY_DOWN | JPF_BUTTON_BLUE | JPF_BUTTON_PLAY;
    if ( !changes( stick, 2, 2, 0 ) || SDL_JoystickGetAxis( stick, 0 ) != -32768 ||
         SDL_JoystickGetAxis( stick, 1 ) != 32767 || !SDL_JoystickGetButton( stick, 1 ) ||
         !SDL_JoystickGetButton( stick, 2 ) || !changes( stick, 0, 0, 0 ) )
    {
        return 0;
    }
    sample[1] = JP_TYPE_GAMECTLR | JPF_JOY_RIGHT | JPF_JOY_UP | JP_BUTTON_MASK;
    if ( !changes( stick, 2, 5, 0 ) || SDL_JoystickGetAxis( stick, 0 ) != 32767 ||
         SDL_JoystickGetAxis( stick, 1 ) != -32768 )
    {
        return 0;
    }
    sample[1] = JP_TYPE_NOTAVAIL;
    if ( !changes( stick, 0, 0, 0 ) )
    {
        return 0;
    }
    sample[1] = JP_TYPE_GAMECTLR | JP_DIRECTION_MASK;
    if ( !changes( stick, 2, 0, 7 ) || SDL_JoystickGetAxis( stick, 0 ) || SDL_JoystickGetAxis( stick, 1 ) )
    {
        return 0;
    }
    SDL_QuitSubSystem( SDL_INIT_JOYSTICK );
    sample[0] = JP_TYPE_JOYSTK | JPF_JOY_UP | JPF_BUTTON_RED;
    sample[1] = JP_TYPE_MOUSE;
    if ( SDL_InitSubSystem( SDL_INIT_JOYSTICK ) || SDL_NumJoysticks( ) != 1 )
    {
        return 0;
    }
    stick = SDL_JoystickOpen( 0 );
    if ( !stick || SDL_JoystickNumButtons( stick ) != 2 || !strstr( SDL_JoystickName( 0 ), "Port 1" ) ||
         !changes( stick, 1, 1, 0 ) || !SDL_JoystickGetButton( stick, 0 ) )
    {
        return 0;
    }
    sample[0] = JP_TYPE_MOUSE | JPF_BUTTON_RED | 0xffff;
    if ( !changes( stick, 1, 0, 1 ) )
    {
        return 0;
    }
    SDL_QuitSubSystem( SDL_INIT_JOYSTICK );
    sample[1] = JP_TYPE_UNKNOWN | JPF_BUTTON_RED | 0xffff;
    if ( SDL_InitSubSystem( SDL_INIT_JOYSTICK ) || SDL_NumJoysticks( ) != 1 )
    {
        return 0;
    }
    stick = SDL_JoystickOpen( 0 );
    if ( !stick || !changes( stick, 0, 1, 0 ) || !SDL_JoystickGetButton( stick, 0 ) )
    {
        return 0;
    }
    SDL_QuitSubSystem( SDL_INIT_JOYSTICK );
    sample[1] = JP_TYPE_GAMECTLR;
    sample[3] = JP_TYPE_GAMECTLR;
    sample[2] = JP_TYPE_JOYSTK;
    if ( SDL_InitSubSystem( SDL_INIT_JOYSTICK ) || SDL_NumJoysticks( ) != 2 ||
         !strstr( SDL_JoystickName( 1 ), "Port 3" ) )
    {
        return 0;
    }
    SDL_QuitSubSystem( SDL_INIT_JOYSTICK );
    sample[1] = JP_TYPE_MOUSE;
    sample[2] = JP_TYPE_NOTAVAIL;
    analog[3] = (ULONG)JP_TYPE_ANALOGUE | 0x8080;
    if ( SDL_InitSubSystem( SDL_INIT_JOYSTICK ) || SDL_NumJoysticks( ) != 1 )
    {
        return 0;
    }
    stick = SDL_JoystickOpen( 0 );
    if ( !stick || SDL_JoystickNumButtons( stick ) != 7 || !changes( stick, 0, 0, 0 ) )
    {
        return 0;
    }
    analog[3] = (ULONG)JP_TYPE_ANALOGUE | 0xff00 | JPF_BUTTON_GREEN;
    if ( !changes( stick, 2, 1, 0 ) || SDL_JoystickGetAxis( stick, 0 ) != -32768 ||
         SDL_JoystickGetAxis( stick, 1 ) != 32767 || !SDL_JoystickGetButton( stick, 4 ) )
    {
        return 0;
    }
    analog[3] = 0;
    sample[3] = (ULONG)JP_TYPE_ANALOGUE | 0x0081;
    if ( !changes( stick, 2, 0, 1 ) || SDL_JoystickGetAxis( stick, 0 ) != 258 ||
         SDL_JoystickGetAxis( stick, 1 ) != -32768 )
    {
        return 0;
    }
    sample[3] = JP_TYPE_MOUSE | JPF_BUTTON_RED | 0xffff;
    return changes( stick, 2, 0, 0 ) && SDL_JoystickGetAxis( stick, 0 ) == 0 &&
           SDL_JoystickGetAxis( stick, 1 ) == 0;
}
#else

// Exercise the installed lowlevel.library and both public SDL linkage variants.
static int test_ports( int inject, int cd32 )
{
    if ( SDL_InitSubSystem( SDL_INIT_JOYSTICK ) )
    {
        return 0;
    }
    int count = SDL_NumJoysticks( );
    printf( "Native joystick ports=%d\n", count );
    for ( int i = 0; i < count; ++i )
    {
        SDL_Joystick *stick = SDL_JoystickOpen( i );
        if ( !stick || SDL_JoystickIndex( stick ) != i )
        {
            return 0;
        }
        int usb = SDL_JoystickNumAxes( stick ) == 6;
        if ( SDL_JoystickNumAxes( stick ) != (usb ? 6 : 2) ||
             SDL_JoystickNumBalls( stick ) || SDL_JoystickNumHats( stick ) != usb ||
             SDL_JoystickGetBall( stick, 0, NULL, NULL ) != -1 ||
             SDL_JoystickGetHat( stick, 0 ) != SDL_HAT_CENTERED ||
             SDL_JoystickEventState( SDL_QUERY ) != SDL_ENABLE ||
             SDL_JoystickOpen( i ) != stick )
        {
            return 0;
        }
        int n = SDL_JoystickNumButtons( stick );
        printf( "%s buttons=%d\n", SDL_JoystickName( i ), n );
        SDL_JoystickUpdate( );
        if ( inject && i == 0 )
        {
            int x, y, buttons;
            int expected = cd32 ? 6 : 1;
            for ( int attempt = 0; attempt < 250; ++attempt )
            {
                SDL_JoystickUpdate( );
                x = SDL_JoystickGetAxis( stick, 0 );
                y = SDL_JoystickGetAxis( stick, 1 );
                buttons = 0;
                for ( int b = 0; b < n; ++b )
                {
                    buttons |= SDL_JoystickGetButton( stick, b ) << b;
                }
                if ( x == 32767 && y == -32768 && buttons == expected )
                {
                    break;
                }
                SDL_Delay( 20 );
            }
            printf( "Native axes=%d,%d button mask=%d\n", x, y, buttons );
            if ( x != 32767 || y != -32768 || buttons != expected )
            {
                return 0;
            }
        }
        SDL_JoystickClose( stick );
        if ( !SDL_JoystickOpened( i ) || (usb ? (n != 11 && n != 12) : (n != 2 && n != 7)) )
        {
            return 0;
        }
        SDL_JoystickClose( stick );
        if ( SDL_JoystickOpened( i ) )
        {
            return 0;
        }
    }
    return count > 0 && !SDL_JoystickOpen( count ) && !SDL_JoystickName( -1 );
}
#endif

// Start SDL's event queue and check cleanup even with an open handle.
int main( int argc, char **argv )
{
    int ok = SDL_Init( SDL_INIT_VIDEO ) == 0;
#ifdef TEST_JOY_SAMPLES
    (void)argc;
    (void)argv;
    ok = ok && test_samples( );
#else
    ok = ok && test_ports( argc > 1, argc > 1 && !strcmp( argv[1], "--cd32" ) );
#endif
    SDL_QuitSubSystem( SDL_INIT_JOYSTICK );
    ok = ok && !SDL_NumJoysticks( ) && !SDL_JoystickOpened( 0 );
    SDL_Quit( );
    puts( ok ? "PASS joystick" : "FAIL joystick" );
    return ok ? 0 : 1;
}
