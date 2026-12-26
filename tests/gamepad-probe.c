/* Read-only AmigaOS gamepad diagnostic. See docs/SDL12-gamepads.md. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <exec/execbase.h>
#include <libraries/lowlevel_ext.h>
#include <proto/exec.h>
#include <proto/lowlevel.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "../joystick/amiga/unipad.h"
#include "../joystick/amiga/xbox360w.h"

_Static_assert( sizeof( struct UniPadInfo ) == 28, "UniPad slot layout" );
_Static_assert( offsetof( struct UniPads, us_Pad ) == 54, "UniPad state layout" );
_Static_assert( sizeof( struct XB360WPad ) == 20, "Xbox slot layout" );
_Static_assert( offsetof( struct XB360WState, pad ) == 82, "Xbox state layout" );

// Hold the class only while taking a snapshot. It may go away between reads.
static void *lock_state( const char *name )
{
    Forbid( );
    struct SignalSemaphore *sem = FindSemaphore( (STRPTR)name );
    if ( sem )
    {
        ObtainSemaphoreShared( sem );
    }
    Permit( );
    return sem;
}

// Read the original UniPad fields, including the higher resolution triggers.
static void report_unipad( void )
{
    struct UniPads *state = lock_state( UNIPADSTATE_NAME );
    if ( !state )
    {
        puts( UNIPADSTATE_NAME " absent" );
        return;
    }
    struct UniPadInfo pads[UNIPADSTATE_PADS];
    int version = state->us_Version;
    int count = state->us_NumPads;
    int size = state->us_PadSize;
    if ( version < 1 || count > UNIPADSTATE_PADS || size != sizeof( pads[0] ) )
    {
        ReleaseSemaphore( &state->us_Sem );
        printf( "Unsupported UniPad ABI v%d slots=%d size=%d\n", version, count, size );
        return;
    }
    memcpy( pads, state->us_Pad, count * sizeof( pads[0] ) );
    ReleaseSemaphore( &state->us_Sem );
    printf( UNIPADSTATE_NAME " v%d slots=%d\n", version, count );
    for ( int i = 0; i < count; ++i )
    {
        const struct UniPadInfo *p = &pads[i];
        if ( p->up_Connected )
        {
            printf( "  [%d] port=%d keys=%04x L=%d,%d R=%d,%d LT/RT=%d,%d (0..1023)\n",
                    i, p->up_Port, p->up_Buttons, p->up_LX, p->up_LY, p->up_RX, p->up_RY,
                    p->up_LT10, p->up_RT10 );
        }
    }
}

// Read the Xbox class directly without writing to either motor.
static void report_xbox( void )
{
    struct XB360WState *state = lock_state( XB360W_SEMNAME );
    if ( !state )
    {
        puts( XB360W_SEMNAME " absent" );
        return;
    }
    struct XB360WPad pads[XB360W_NUMPADS];
    int version = state->version;
    int count = state->numpads;
    if ( version < XB360W_VERSION || count > XB360W_NUMPADS )
    {
        ReleaseSemaphore( &state->sem );
        printf( "Unsupported Xbox ABI v%d slots=%d\n", version, count );
        return;
    }
    memcpy( pads, state->pad, count * sizeof( pads[0] ) );
    ReleaseSemaphore( &state->sem );
    printf( XB360W_SEMNAME " v%d slots=%d\n", version, count );
    for ( int i = 0; i < count; ++i )
    {
        const struct XB360WPad *p = &pads[i];
        if ( p->connected )
        {
            printf( "  [%d] port=%d keys=%04x L=%d,%d R=%d,%d LT/RT=%d,%d (0..255)\n",
                    i, p->port, p->buttons, p->lx, p->ly, p->rx, p->ry, p->lt, p->rt );
        }
    }
}

// Decode the controller type independently of the direction and button bits.
static const char *port_type( ULONG data )
{
    switch ( data & JP_TYPE_MASK )
    {
        case JP_TYPE_GAMECTLR:
            return "CD32";
        case JP_TYPE_JOYSTK:
            return "stick";
        case JP_TYPE_MOUSE:
            return "mouse";
        case JP_TYPE_NOTAVAIL:
            return "unavailable";
        case (ULONG)JP_TYPE_ANALOGUE:
            return "analog";
        default:
            return "unknown";
    }
}

// Read the ordinary ports first, then request analogue samples without changing modes.
static void report_ports( struct Library *LowLevelBase )
{
    ULONG ports[4];
    for ( int i = 0; i < 4; ++i )
    {
        ports[i] = ReadJoyPort( i );
    }
    for ( int i = 0; i < 4; ++i )
    {
        ULONG analog = ports[i];
        if ( (analog&JP_TYPE_MASK) != (ULONG)JP_TYPE_ANALOGUE )
        {
            analog = ReadJoyPort( i | JP_ANALOGUE_PORT_MAGIC );
        }
        printf( "  lowlevel[%d]=%08lx %s", i, ports[i], port_type( ports[i] ) );
        if ( (analog&JP_TYPE_MASK) == (ULONG)JP_TYPE_ANALOGUE )
        {
            printf( " analog=%lu,%lu", analog & JP_XAXIS_MASK, (analog&JP_YAXIS_MASK) >> 8 );
        }
        putchar( '\n' );
    }
}

// Show what an unmodified SDL 1.2 game can read from the same controllers.
static void report_sdl( void )
{
    int count = SDL_NumJoysticks( );
    printf( "SDL joysticks=%d\n", count );
    for ( int i = 0; i < count; ++i )
    {
        SDL_Joystick *stick = SDL_JoystickOpen( i );
        if ( !stick )
        {
            printf( "  SDL[%d] open failed: %s\n", i, SDL_GetError( ) );
            continue;
        }
        SDL_JoystickUpdate( );
        printf( "  SDL[%d] %s axes=", i, SDL_JoystickName( i ) );
        for ( int a = 0; a < SDL_JoystickNumAxes( stick ); ++a )
        {
            printf( "%s%d", a ? "," : "", SDL_JoystickGetAxis( stick, a ) );
        }
        for ( int h = 0; h < SDL_JoystickNumHats( stick ); ++h )
        {
            printf( " hat=%x", SDL_JoystickGetHat( stick, h ) );
        }
        printf( " buttons=" );
        for ( int b = 0; b < SDL_JoystickNumButtons( stick ); ++b )
        {
            printf( "%d", SDL_JoystickGetButton( stick, b ) );
        }
        putchar( '\n' );
        SDL_JoystickClose( stick );
    }
}

// Sample once or at half-second intervals for about ten seconds.
int main( int argc, char **argv )
{
    if ( SDL_Init( SDL_INIT_JOYSTICK ) < 0 )
    {
        fprintf( stderr, "SDL_Init failed: %s\n", SDL_GetError( ) );
        return 1;
    }
    struct Library *base = OpenLibrary( "lowlevel.library", 40 );
    printf( "Exec %d.%d\n", SysBase->LibNode.lib_Version, SysBase->LibNode.lib_Revision );
    if ( base )
    {
        printf( "lowlevel.library %d.%d\n", base->lib_Version, base->lib_Revision );
    }
    else
    {
        puts( "lowlevel.library V40 unavailable" );
    }
    int samples = argc == 2 && !strcmp( argv[1], "--watch" ) ? 21 : 1;
    for ( int i = 0; i < samples; ++i )
    {
        if ( i )
        {
            SDL_Delay( 500 );
        }
        printf( "--- sample %d ---\n", i + 1 );
        report_unipad( );
        report_xbox( );
        if ( base )
        {
            report_ports( base );
        }
        report_sdl( );
        fflush( stdout );
    }
    if ( base )
    {
        CloseLibrary( base );
    }
    SDL_Quit( );
    return 0;
}
