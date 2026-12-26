/* Temporary WinUAE RPort check for the interactive input example. */
#include <cybergraphx/cybergraphics.h>
#include <proto/cybergraphics.h>
#include <intuition/intuition.h>
#define main fixture_main
#include "../../tests/gamepad.c"
#undef main

static int verified;

// Sample displayed positions of the right stick, left and right triggers and final lamp.
static void finish_frame( Uint32 ms )
{
    struct Library *CyberGfxBase = OpenLibrary( "cybergraphics.library", 40 );
    struct Window *win = SDL_AmigaWindowAddr( );
    SDL_Delay( ms );
    if ( CyberGfxBase && win )
    {
        ULONG dot = ReadRGBPixel( win->RPort, 223, 110 ) & 0xffffff;
        ULONG left = ReadRGBPixel( win->RPort, 148, 166 ) & 0xffffff;
        ULONG right = ReadRGBPixel( win->RPort, 196, 166 ) & 0xffffff;
        ULONG empty = ReadRGBPixel( win->RPort, 297, 166 ) & 0xffffff;
        ULONG share = ReadRGBPixel( win->RPort, 286, 185 ) & 0xffffff;
        ULONG inactive = ReadRGBPixel( win->RPort, 262, 185 ) & 0xffffff;
        printf( "RPort dot=%06lx lt=%06lx rt=%06lx empty=%06lx share=%06lx idle=%06lx\n",
                dot, left, right, empty, share, inactive );
        verified = dot == left && left == right && (dot>>16) >= 240 && empty == inactive &&
                   ((share>>8)&255) > 220 && (inactive>>16) < 100;
    }
    if ( CyberGfxBase )
    {
        CloseLibrary( CyberGfxBase );
    }
    SDL_Event event = { 0 };
    event.type = SDL_QUIT;
    SDL_PushEvent( &event );
}

#define SDL_Delay finish_frame
#define main input_example
#include "../../examples/input-check.c"
#undef main
#undef SDL_Delay

// Run the actual example with one visible sample on slot 1.
int main( void )
{
    if ( !publish( ) )
    {
        return 2;
    }
    ObtainSemaphore( &uni.us_Sem );
    uni.us_Pad[1].up_RX = 16384;
    uni.us_Pad[1].up_RY = -16384;
    uni.us_Pad[1].up_LT10 = 1023;
    uni.us_Pad[1].up_RT10 = 512;
    uni.us_Pad[1].up_Buttons = UNIPADB_SHARE;
    ReleaseSemaphore( &uni.us_Sem );
    int rc = input_example( );
    withdraw( &uni.us_Sem );
    withdraw( &xbox.sem );
    puts( !rc && verified ? "PASS gamepad RPort" : "FAIL gamepad RPort" );
    return rc || !verified;
}
