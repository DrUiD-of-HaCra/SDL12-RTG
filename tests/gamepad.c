/* Synthetic Exec publishers for the isolated WinUAE profile. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <dos/var.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdio.h>
#include <string.h>
#include "../joystick/amiga/unipad.h"
#include "../joystick/amiga/xbox360w.h"

static struct UniPads uni;
static struct XB360WState xbox;

#define CHECK( expression ) \
    do \
    { \
        if ( !(expression) ) \
        { \
            printf( "FAIL gamepad line %d: %s\n", __LINE__, #expression ); \
            return 0; \
        } \
    } while ( 0 )

// Refuse to replace an installed class or another test instance.
static int publish( void )
{
    uni.us_Version = UNIPADSTATE_VERSION;
    uni.us_NumPads = UNIPADSTATE_PADS;
    uni.us_PadSize = sizeof( struct UniPadInfo );
    uni.us_Sem.ss_Link.ln_Name = UNIPADSTATE_NAME;
    uni.us_Pad[1].up_Connected = 1;
    uni.us_Pad[1].up_Port = 1;
    uni.us_Pad[3].up_Connected = 1;
    uni.us_Pad[3].up_Port = 255;
    xbox.version = XB360W_VERSION;
    xbox.numpads = XB360W_NUMPADS;
    xbox.sem.ss_Link.ln_Name = XB360W_SEMNAME;
    xbox.pad[0].connected = 1;
    xbox.pad[0].port = 2;
    xbox.pad[2].connected = 1;
    xbox.pad[2].port = 3;
    Forbid( );
    int available = !FindSemaphore( UNIPADSTATE_NAME ) && !FindSemaphore( XB360W_SEMNAME );
    if ( available )
    {
        AddSemaphore( &uni.us_Sem );
        AddSemaphore( &xbox.sem );
    }
    Permit( );
    return available;
}

// Remove only this process's records and wait for readers before exiting.
static void withdraw( struct SignalSemaphore *sem )
{
    Forbid( );
    if ( FindSemaphore( sem->ss_Link.ln_Name ) == sem )
    {
        RemSemaphore( sem );
    }
    Permit( );
    ObtainSemaphore( sem );
    ReleaseSemaphore( sem );
}

// Verify the exact set of changed controls and the state exposed to clients.
static int changes( SDL_Joystick *stick, unsigned axes, int hat, unsigned down, unsigned up )
{
    SDL_Event event;
    int index = SDL_JoystickIndex( stick );
    int result;
    SDL_JoystickUpdate( );
    while ( (result = SDL_PeepEvents( &event, 1, SDL_GETEVENT, SDL_JOYEVENTMASK )) > 0 )
    {
        if ( event.type == SDL_JOYAXISMOTION )
        {
            int a = event.jaxis.axis;
            CHECK( event.jaxis.which == index && a < 6 && (axes & (1u<<a)) );
            CHECK( event.jaxis.value == SDL_JoystickGetAxis( stick, a ) );
            axes &= ~(1u<<a);
        }
        else if ( event.type == SDL_JOYHATMOTION )
        {
            CHECK( event.jhat.which == index && event.jhat.hat == 0 && hat );
            CHECK( event.jhat.value == SDL_JoystickGetHat( stick, 0 ) );
            hat = 0;
        }
        else
        {
            int b = event.jbutton.button;
            unsigned *mask = event.type == SDL_JOYBUTTONDOWN ? &down : &up;
            CHECK( event.type == SDL_JOYBUTTONDOWN || event.type == SDL_JOYBUTTONUP );
            CHECK( event.jbutton.which == index && b < 12 && (*mask & (1u<<b)) );
            CHECK( event.jbutton.state == SDL_JoystickGetButton( stick, b ) );
            *mask &= ~(1u<<b);
        }
    }
    return result == 0 && !axes && !hat && !down && !up;
}

// Use the linked SDL library for both classes, including missing and malformed data.
static int test_pads( void )
{
    CHECK( SDL_InitSubSystem( SDL_INIT_JOYSTICK ) == 0 );
    CHECK( SDL_NumJoysticks( ) == 4 );
    SDL_Joystick *pads[4];
    for ( int i = 0; i < 4; ++i )
    {
        pads[i] = SDL_JoystickOpen( i );
        CHECK( pads[i] && SDL_JoystickIndex( pads[i] ) == i );
        CHECK( SDL_JoystickNumAxes( pads[i] ) == 6 && SDL_JoystickNumHats( pads[i] ) == 1 );
        CHECK( SDL_JoystickNumButtons( pads[i] ) == (i < 2 ? 12 : 11) );
        printf( "[%d] %s\n", i, SDL_JoystickName( i ) );
    }
    CHECK( !SDL_JoystickOpen( 4 ) );
    CHECK( changes( pads[0], 0, 0, 0, 0 ) );
    struct UniPadInfo *u = &uni.us_Pad[1];
    ObtainSemaphore( &uni.us_Sem );
    u->up_LX = -32768;
    u->up_LY = 32767;
    u->up_RX = 32767;
    u->up_RY = -32768;
    u->up_LT10 = 1;
    u->up_RT10 = 1023;
    u->up_Buttons = 0xfff0 | UNIPADB_DPAD_UP | UNIPADB_DPAD_RIGHT;
    ReleaseSemaphore( &uni.us_Sem );
    CHECK( changes( pads[0], 63, 1, 0xfff, 0 ) );
    CHECK( SDL_JoystickGetAxis( pads[0], 0 ) == -32768 && SDL_JoystickGetAxis( pads[0], 1 ) == -32768 );
    CHECK( SDL_JoystickGetAxis( pads[0], 2 ) == 32767 && SDL_JoystickGetAxis( pads[0], 3 ) == 32767 );
    CHECK( SDL_JoystickGetAxis( pads[0], 4 ) == 32 && SDL_JoystickGetAxis( pads[0], 5 ) == 32767 );
    CHECK( SDL_JoystickGetHat( pads[0], 0 ) == SDL_HAT_RIGHTUP );
    CHECK( changes( pads[0], 0, 0, 0, 0 ) );
    ObtainSemaphore( &uni.us_Sem );
    u->up_Buttons = UNIPADB_A | UNIPADB_MENU | UNIPADB_SHARE | 15;
    ReleaseSemaphore( &uni.us_Sem );
    CHECK( changes( pads[0], 0, 1, 0, 0x7fa ) );
    CHECK( SDL_JoystickGetHat( pads[0], 0 ) == SDL_HAT_CENTERED );
    ObtainSemaphore( &uni.us_Sem );
    u->up_Connected = 0;
    ReleaseSemaphore( &uni.us_Sem );
    CHECK( changes( pads[0], 63, 0, 0, 0x805 ) );
    CHECK( SDL_JoystickGetAxis( pads[0], 4 ) == 0 );
    ObtainSemaphore( &uni.us_Sem );
    u->up_Connected = 1;
    ReleaseSemaphore( &uni.us_Sem );
    CHECK( changes( pads[0], 63, 0, 0x805, 0 ) );
    ObtainSemaphore( &uni.us_Sem );
    uni.us_PadSize = 12;
    ReleaseSemaphore( &uni.us_Sem );
    CHECK( changes( pads[0], 63, 0, 0, 0x805 ) );

    struct XB360WPad *x = &xbox.pad[2];
    ObtainSemaphore( &xbox.sem );
    x->buttons = XB360W_BACK | XB360W_LS | XB360W_GUIDE | XB360W_DOWN | XB360W_LEFT;
    x->ly = -12345;
    x->rx = 456;
    x->lt = 128;
    x->rt = 255;
    ReleaseSemaphore( &xbox.sem );
    CHECK( changes( pads[3], 54, 1, 0x580, 0 ) );
    CHECK( SDL_JoystickGetAxis( pads[3], 1 ) == 12345 && SDL_JoystickGetAxis( pads[3], 2 ) == 456 );
    CHECK( SDL_JoystickGetAxis( pads[3], 4 ) == 16448 && SDL_JoystickGetAxis( pads[3], 5 ) == 32767 );
    CHECK( SDL_JoystickGetHat( pads[3], 0 ) == SDL_HAT_LEFTDOWN );
    ObtainSemaphore( &xbox.sem );
    xbox.numpads = 5;
    ReleaseSemaphore( &xbox.sem );
    CHECK( changes( pads[3], 54, 1, 0, 0x580 ) );
    ObtainSemaphore( &xbox.sem );
    xbox.numpads = XB360W_NUMPADS;
    ReleaseSemaphore( &xbox.sem );
    CHECK( changes( pads[3], 54, 1, 0x580, 0 ) );
    withdraw( &xbox.sem );
    CHECK( changes( pads[3], 54, 1, 0, 0x580 ) );
    SDL_QuitSubSystem( SDL_INIT_JOYSTICK );

    // A mapped pad owns port 1, while an unmapped slot remains visible.
    ObtainSemaphore( &uni.us_Sem );
    uni.us_PadSize = sizeof( *u );
    uni.us_Version = 1;
    ReleaseSemaphore( &uni.us_Sem );
    CHECK( SetVar( "SDL_AMIGA_JOYPORTS", "1", -1, GVF_LOCAL_ONLY ) );
    CHECK( SDL_InitSubSystem( SDL_INIT_JOYSTICK ) == 0 && SDL_NumJoysticks( ) == 2 );
    CHECK( strstr( SDL_JoystickName( 1 ), "UniPad" ) );
    SDL_QuitSubSystem( SDL_INIT_JOYSTICK );
    CHECK( SetVar( "SDL_AMIGA_JOYSTICK", "cd32", -1, GVF_LOCAL_ONLY ) );
    CHECK( SDL_InitSubSystem( SDL_INIT_JOYSTICK ) == 0 && SDL_NumJoysticks( ) == 1 );
    CHECK( strstr( SDL_JoystickName( 0 ), "Port 2" ) );
    SDL_QuitSubSystem( SDL_INIT_JOYSTICK );
    return 1;
}

// Publish synthetic records only on the dedicated test run.
int main( int argc, char **argv )
{
    if ( argc != 2 || strcmp( argv[1], "--fixture" ) || SDL_Init( SDL_INIT_VIDEO ) != 0 )
    {
        return 1;
    }
    int ok = !FindVar( "SDL_AMIGA_JOYSTICK", LV_VAR ) &&
             !FindVar( "SDL_AMIGA_JOYPORTS", LV_VAR ) && publish( );
    if ( ok )
    {
        ok = test_pads( );
        DeleteVar( "SDL_AMIGA_JOYSTICK", GVF_LOCAL_ONLY );
        DeleteVar( "SDL_AMIGA_JOYPORTS", GVF_LOCAL_ONLY );
        withdraw( &uni.us_Sem );
        withdraw( &xbox.sem );
    }
    SDL_Quit( );
    puts( ok ? "PASS gamepad" : "FAIL gamepad" );
    return ok ? 0 : 1;
}
