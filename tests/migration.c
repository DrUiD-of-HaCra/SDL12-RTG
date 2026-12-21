// Migration checks for SDL 1.2.15 on classic AmigaOS. LGPL-2.1-or-later.
#include <SDL/SDL.h>
#include <SDL/SDL_syswm.h>
#include <proto/exec.h>
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>
#include <intuition/intuition.h>
#include <stdio.h>
#include <string.h>
#ifdef TEST_INTERNAL
#include "../events/SDL_events_c.h"
#include "../joystick/SDL_sysjoystick.h"
#include "../joystick/SDL_joystick_c.h"
#endif

// Use volatile inputs to exercise the generated 68k instructions.
static int endian_values( void )
{
    volatile Uint16 a = 0x1234;
    volatile Uint32 b = 0x12345678;
    volatile Uint64 c = 0x123456789abcdef0ULL;
    return SDL_Swap16( a ) == 0x3412 && SDL_Swap32( b ) == 0x78563412 &&
           SDL_Swap64( c ) == 0xf0debc9a78563412ULL;
}

// Compare each move with a separate snapshot, including untouched row padding.
static int overlap( int depth )
{
    SDL_Surface *s = SDL_CreateRGBSurface( 0, 17, 7, depth, 0, 0, 0, 0 );
    Uint8 before[7 * 72], expected[7 * 72];
    if ( !s || s->pitch > 72 )
    {
        SDL_FreeSurface( s );
        return 0;
    }
    int bytes = s->pitch * s->h;
    int step = s->format->BytesPerPixel;
    for ( int i = 0; i < bytes; ++i )
    {
        before[i] = (Uint8)(i * 73 + 19);
    }
    int ok = 1;
    for ( int i = 0; i < 4; ++i )
    {
        SDL_Rect src = { i == 0, i == 2, 16, 6 };
        SDL_Rect dst = { i == 1, i == 3, 16, 6 };
        memcpy( s->pixels, before, bytes );
        memcpy( expected, before, bytes );
        for ( int row = 0; row < 6; ++row )
        {
            memcpy( expected + (dst.y+row) * s->pitch + dst.x * step,
                    before + (src.y+row) * s->pitch + src.x * step, 16 * step );
        }
        ok &= !SDL_BlitSurface( s, &src, s, &dst ) && !memcmp( expected, s->pixels, bytes );
    }
    SDL_FreeSurface( s );
    return ok;
}

// Verify the byte order of converted pixels on a native BGRA Workbench.
static int alpha_format( SDL_Surface *screen )
{
    if ( screen->format->Rmask != 0xff00 || screen->format->Bmask != 0xff000000 )
    {
        puts( "SKIP BGRA requires BGRX screen" );
        return 1;
    }
    SDL_Surface *src = SDL_CreateRGBSurface( 0, 2, 1, 32, 0xff0000, 0xff00, 0xff, 0xff000000 );
    if ( !src )
    {
        return 0;
    }
    Uint32 *pixels = src->pixels;
    pixels[0] = 0x7f123456;
    pixels[1] = 0xffabcdef;
    SDL_Surface *out = SDL_DisplayFormatAlpha( src );
    int ok = out && out->format->Amask == 255 && out->format->Rmask == 0xff00 &&
             out->format->Gmask == 0xff0000 && out->format->Bmask == 0xff000000 &&
             ((Uint32 *)out->pixels)[0] == 0x5634127f && ((Uint32 *)out->pixels)[1] == 0xefcdabff;
    struct Library *CyberGfxBase = OpenLibrary( "cybergraphics.library", 40 );
    struct Window *window = SDL_AmigaWindowAddr( );
    SDL_Rect dest = { 24, 24, 2, 1 };
    Uint8 rgb[8] = { 0 };
    if ( ok && CyberGfxBase && window && !SDL_FillRect( screen, NULL, 0 ) &&
         !SDL_BlitSurface( out, NULL, screen, &dest ) )
    {
        SDL_UpdateRect( screen, 24, 24, 2, 1 );
        ok = ReadPixelArray( rgb, 0, 0, 8, window->RPort, 24, 24, 2, 1, RECTFMT_RGB ) == 2 &&
             rgb[0] >= 8 && rgb[0] <= 9 && rgb[1] >= 25 && rgb[1] <= 26 &&
             rgb[2] >= 42 && rgb[2] <= 43 && rgb[3] == 171 && rgb[4] == 205 && rgb[5] == 239;
        printf( "RPort=%u,%u,%u %u,%u,%u\n", rgb[0], rgb[1], rgb[2], rgb[3], rgb[4], rgb[5] );
    }
    else
    {
        ok = 0;
    }
    if ( CyberGfxBase )
    {
        CloseLibrary( CyberGfxBase );
    }
    SDL_FreeSurface( out );
    SDL_FreeSurface( src );
    return ok;
}

#ifdef TEST_INTERNAL

// Back invalid indices with storage so a failing older library remains observable.
static int joystick_bounds( void )
{
    SDL_Joystick joy = { 0 };
    Sint16 axes[2] = { 0 };
    Uint8 hats[2] = { 0 }, buttons[2] = { 0 };
    struct balldelta balls[2] = { { 0 } };
    joy.axes = axes;
    joy.hats = hats;
    joy.buttons = buttons;
    joy.balls = balls;
    int posted = 0;
    for ( int i = 0; i <= 1; ++i )
    {
        joy.naxes = joy.nhats = joy.nballs = joy.nbuttons = i;
        posted |= SDL_PrivateJoystickAxis( &joy, i, 123 );
        posted |= SDL_PrivateJoystickHat( &joy, i, SDL_HAT_UP );
        posted |= SDL_PrivateJoystickBall( &joy, i, 3, -5 );
        posted |= SDL_PrivateJoystickButton( &joy, i, SDL_PRESSED );
        if ( axes[i] || hats[i] || balls[i].dx || balls[i].dy || buttons[i] )
        {
            return 0;
        }
    }
    SDL_Event event;
    return !posted && SDL_PeepEvents( &event, 1, SDL_PEEKEVENT, SDL_JOYEVENTMASK ) == 0;
}

// A pending intermediate size must not survive a return to the original size.
static int resize_queue( void )
{
    SDL_Event events[2];
    SDL_PeepEvents( events, 2, SDL_GETEVENT, SDL_VIDEORESIZEMASK );
    SDL_PrivateResize( 400, 300 );
    SDL_PrivateResize( 320, 200 );
    SDL_PrivateResize( 320, 200 );
    int x, y;
    SDL_PrivateMouseMotion( 0, 0, 390, 290 );
    SDL_GetMouseState( &x, &y );
    return x == 319 && y == 199 && SDL_PeepEvents( events, 2, SDL_GETEVENT, SDL_VIDEORESIZEMASK ) == 1 &&
           events[0].resize.w == 320 && events[0].resize.h == 200;
}
#endif

static volatile Uint32 first_tick, last_tick, calls;

// Sample the SDL clock from the AHI worker, leaving the output silent.
static void clock_sample( void *data, Uint8 *stream, int length )
{
    (void)data;
    memset( stream, 0, length );
    last_tick = SDL_GetTicks( );
    if ( !calls )
    {
        first_tick = last_tick;
    }
    ++calls;
}

// Shut down the active audio device and video before the timer.
static int lifecycle( void )
{
    SDL_AudioSpec want = { 22050, AUDIO_S16SYS, 2, 0, 512, 0, 0, clock_sample, NULL };
    if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER ) || SDL_OpenAudio( &want, NULL ) )
    {
        SDL_Quit( );
        return 0;
    }
    SDL_PauseAudio( 0 );
    for ( int i = 0; i < 100 && calls < 4; ++i )
    {
        SDL_Delay( 20 );
    }
    SDL_Quit( );
    printf( "AHI calls=%lu ticks=%lu..%lu\n", (unsigned long)calls,
            (unsigned long)first_tick, (unsigned long)last_tick );
    return calls >= 4 && last_tick > first_tick && !SDL_WasInit( 0 );
}

// Report all independent checks in one run.
int main( void )
{
    const SDL_version *v = SDL_Linked_Version( );
    printf( "headers=%d runtime=%d.%d.%d\n", SDL_COMPILEDVERSION, v->major, v->minor, v->patch );
    int ok = SDL_COMPILEDVERSION == 1215 && v->major == 1 && v->minor == 2 && v->patch == 15;
    int swap = endian_values( );
    int move = overlap( 8 ) && overlap( 16 ) && overlap( 24 ) && overlap( 32 );
    printf( "swap=%d overlap=%d\n", swap, move );
    ok &= swap && move;
    if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) )
    {
        puts( SDL_GetError( ) );
        return 1;
    }
    SDL_Surface *screen = SDL_SetVideoMode( 320, 200, 32, SDL_SWSURFACE );
    if ( !screen )
    {
        SDL_Quit( );
        return 1;
    }
    SDL_SysWMinfo info = { 0 };
    int invalid = SDL_GetWMInfo( &info );
    SDL_VERSION( &info.version );
    int valid = SDL_GetWMInfo( &info );
    info.version.patch = 14;
    ok &= SDL_GetWMInfo( &info ) == 1;
    int alpha = alpha_format( screen );
    printf( "wm-invalid=%d wm-valid=%d alpha=%d\n", invalid, valid, alpha );
    ok &= invalid == -1 && valid == 1 && info.data && alpha;
#ifdef TEST_INTERNAL
    int bounds = joystick_bounds( );
    int resize = resize_queue( );
    printf( "bounds=%d resize=%d\n", bounds, resize );
    ok &= bounds && resize;
#endif
    SDL_QuitSubSystem( SDL_INIT_VIDEO );
    Uint32 ticks = SDL_GetTicks( );
    SDL_Delay( 30 );
    ok &= SDL_WasInit( 0 ) == SDL_INIT_TIMER && SDL_GetTicks( ) > ticks;
    SDL_Quit( );
    ok &= lifecycle( );
    ok &= SDL_Init( SDL_INIT_TIMER ) == 0;
    SDL_Quit( );
    puts( ok ? "PASS SDL 1.2.15" : "FAIL SDL 1.2.15" );
    return !ok;
}
