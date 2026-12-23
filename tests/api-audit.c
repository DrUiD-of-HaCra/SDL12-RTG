// SDL 1.2 public interfaces on AmigaOS. LGPL-2.1-or-later.
#include <SDL/SDL.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define CHECK( expr ) \
    do \
    { \
        if ( !(expr) ) \
        { \
            printf( "FAIL line %d: %s (%s)\n", __LINE__, #expr, SDL_GetError( ) ); \
            return 0; \
        } \
    } while ( 0 )

#ifdef TEST_INTERNAL
#include "../cdrom/SDL_syscdrom.h"

static CDstatus state;
static int position;
static int first_frame;
static int frame_count;

// Return a deterministic drive number for both open handles.
static int open_drive( int index )
{
    return index;
}

// Provide one data track, two audio tracks and a lead-out entry.
static int read_tracks( SDL_CD *drive )
{
    drive->numtracks = 3;
    for ( int i = 0; i <= 3; ++i )
    {
        drive->track[i].offset = 150 + 750 * i;
        drive->track[i].length = i == 3 ? 0 : 750;
        drive->track[i].type = i == 0 ? SDL_DATA_TRACK : SDL_AUDIO_TRACK;
    }
    return 0;
}

// Feed the SDL position lookup and control state machine.
static CDstatus drive_state( SDL_CD *drive, int *frame )
{
    if ( frame )
    {
        *frame = position;
    }
    return state;
}

// Capture the absolute play range after track selection.
static int play_frames( SDL_CD *drive, int start, int count )
{
    first_frame = start;
    frame_count = count;
    return 0;
}

// Simulate a device that rejects a transport command.
static int reject_command( SDL_CD *drive )
{
    return -1;
}

// No hardware or driver memory is owned by this test.
static void close_drive( SDL_CD *drive )
{
}

// Exercise the real SDL control layer against a private drive table.
static int simulated_disc( void )
{
    struct CDcaps saved = SDL_CDcaps;
    int count = SDL_numcds;
    SDL_CDcaps = (struct CDcaps){ NULL, open_drive, read_tracks, drive_state, play_frames,
                                  reject_command, reject_command, reject_command, reject_command, close_drive };
    SDL_numcds = 1;
    SDL_CD *one = SDL_CDOpen( 0 );
    SDL_CD *two = SDL_CDOpen( 0 );
    CHECK( one && two );
    SDL_CDClose( one );
    state = CD_PLAYING;
    position = 1655;
    CHECK( SDL_CDStatus( NULL ) == CD_PLAYING && two->cur_track == 2 && two->cur_frame == 5 );
    CHECK( SDL_CDPlayTracks( two, 0, 0, 0, 0 ) == 0 && first_frame == 900 && frame_count == 1490 );
    CHECK( SDL_CDPlay( two, 300, 75 ) == 0 && first_frame == 300 && frame_count == 75 );
    CHECK( SDL_CDPlay( two, INT_MAX, 5 ) == -1 );
    CHECK( SDL_CDPlayTracks( two, 1, 1, INT_MAX, 0 ) == -1 );
    CHECK( SDL_CDPlayTracks( two, 1, 1, 0, INT_MAX ) == -1 );
    CHECK( SDL_CDPlayTracks( two, 1, 0, -1, 0 ) == -1 );
    CHECK( SDL_CDPlayTracks( two, 1, -1, 1, 0 ) == -1 );
    CHECK( SDL_CDPause( two ) == -1 && SDL_CDStop( two ) == -1 );
    state = CD_PAUSED;
    CHECK( SDL_CDResume( two ) == -1 && SDL_CDStop( two ) == -1 );
    position = 2400;
    CHECK( SDL_CDStatus( two ) == CD_ERROR && two->status == CD_ERROR );
    state = CD_ERROR;
    CHECK( SDL_CDPause( two ) == -1 && SDL_CDResume( two ) == -1 && SDL_CDStop( two ) == -1 );
    CHECK( SDL_CDEject( two ) == -1 );
    SDL_CDClose( NULL );
    SDL_CDcaps = saved;
    SDL_numcds = count;
    puts( "PASS simulated CD transport and bounds" );
    return 1;
}
#endif

// Check uninitialized and unopened drives without controlling any real device.
static int cd_checks( void )
{
    CHECK( SDL_CDNumDrives( ) == -1 );
    CHECK( SDL_InitSubSystem( SDL_INIT_CDROM ) == 0 );
    int drives = SDL_CDNumDrives( );
    CHECK( drives >= 0 && !SDL_CDName( -1 ) && !SDL_CDOpen( -1 ) );
    CHECK( !SDL_CDName( drives ) && !SDL_CDOpen( drives ) );
    CHECK( SDL_CDStatus( NULL ) == CD_ERROR && SDL_CDPlay( NULL, 0, 1 ) == -1 );
    CHECK( SDL_CDPlayTracks( NULL, 0, 0, 0, 0 ) == -1 );
    CHECK( SDL_CDPause( NULL ) == -1 && SDL_CDResume( NULL ) == -1 );
    CHECK( SDL_CDStop( NULL ) == -1 && SDL_CDEject( NULL ) == -1 );
    SDL_CDClose( NULL );
#ifdef TEST_INTERNAL
    CHECK( simulated_disc( ) );
#endif
    SDL_QuitSubSystem( SDL_INIT_CDROM );
    CHECK( SDL_CDNumDrives( ) == -1 );
    printf( "PASS CD guards drives=%d\n", drives );
    return 1;
}

// Check the public string helpers and translated errors.
static int helpers( void )
{
    char buf[5];
    char *end = NULL;
    CHECK( SDL_strlcpy( buf, "abcdef", sizeof( buf ) ) == 6 && !strcmp( buf, "abcd" ) );
    CHECK( SDL_strrev( buf ) == buf && !strcmp( buf, "dcba" ) );
    CHECK( SDL_strncasecmp( buf, "DCxx", 2 ) == 0 && SDL_strncasecmp( buf, "DCxx", 3 ) != 0 );
    CHECK( SDL_strtoul( "123!", &end, 10 ) == 123 && *end == '!' );
    CHECK( SDL_strtoull( "4294967297!", &end, 10 ) == (((Uint64)1 << 32) + 1) && *end == '!' );
    SDL_ClearError( );
    SDL_Error( SDL_EFREAD );
    CHECK( *SDL_GetError( ) );
    SDL_ClearError( );
    puts( "PASS strings and errors" );
    return 1;
}

// Read the runner's baseline executable without changing its contents.
static int files( void )
{
    const char *path = "bin/SDLTests-baseline";
    SDL_RWops *rw = SDL_RWFromFile( path, "rb" );
    CHECK( rw && SDL_ReadBE32( rw ) == 0x3f3 );
    SDL_RWclose( rw );
    FILE *fp = fopen( path, "rb" );
    CHECK( fp );
    rw = SDL_RWFromFP( fp, 0 );
    CHECK( rw && SDL_ReadBE32( rw ) == 0x3f3 );
    SDL_RWclose( rw );
    CHECK( ftell( fp ) == 4 );
    fclose( fp );
    puts( "PASS file RWops" );
    return 1;
}

// Decode a four-sample PCM file, then mix two signed 16-bit samples.
static int sound( void )
{
    static const Uint8 wave[] = {
        'R','I','F','F', 40,0,0,0, 'W','A','V','E', 'f','m','t',' ',
        16,0,0,0, 1,0,1,0, 0x40,0x1f,0,0, 0x40,0x1f,0,0, 1,0,8,0,
        'd','a','t','a', 4,0,0,0, 0,64,128,255
    };
    SDL_AudioSpec spec;
    Uint8 *samples = NULL;
    Uint32 length = 0;
    SDL_RWops *rw = SDL_RWFromConstMem( wave, sizeof( wave ) );
    CHECK( rw && SDL_LoadWAV_RW( rw, 1, &spec, &samples, &length ) == &spec );
    int ok = spec.freq == 8000 && spec.channels == 1 && spec.format == AUDIO_U8 &&
             length == 4 && !memcmp( samples, wave + 44, 4 );
    SDL_FreeWAV( samples );
    CHECK( ok );
    CHECK( SDL_AudioInit( "AHI" ) == 0 );
    SDL_AudioQuit( );
    Uint8 a[] = { 1,0, 255,127 };
    Uint8 b[] = { 2,0, 10,0 };
    SDL_MixAudio( a, b, 4, SDL_MIX_MAXVOLUME );
    CHECK( a[0] == 3 && a[1] == 0 && a[2] == 255 && a[3] == 127 );
    puts( "PASS WAV and saturated mix" );
    return 1;
}

// Exercise explicit driver startup independently of SDL_InitSubSystem.
static int video_driver( void )
{
    CHECK( SDL_VideoInit( NULL, 0 ) == 0 );
    CHECK( SDL_ListModes( NULL, 0 ) && SDL_VideoModeOK( 320, 200, 32, 0 ) );
    SDL_VideoQuit( );
    puts( "PASS video driver" );
    return 1;
}

// Round-trip all endian widths and a BMP through client-owned memory.
static int streams( void )
{
    Uint8 bytes[2048] = { 0 };
    SDL_RWops *rw = SDL_AllocRW( );
    CHECK( rw );
    SDL_FreeRW( rw );
    rw = SDL_RWFromMem( bytes, sizeof( bytes ) );
    CHECK( rw );
    Uint64 wide = ((Uint64)0x12345678 << 32) | 0xabcdef01;
    CHECK( SDL_WriteLE16( rw, 0x1234 ) && SDL_WriteBE16( rw, 0x1234 ) );
    CHECK( SDL_WriteLE32( rw, 0x12345678 ) && SDL_WriteBE32( rw, 0x12345678 ) );
    CHECK( SDL_WriteLE64( rw, wide ) && SDL_WriteBE64( rw, wide ) );
    CHECK( bytes[0] == 0x34 && bytes[2] == 0x12 && bytes[12] == 1 && bytes[20] == 0x12 );
    SDL_RWclose( rw );
    rw = SDL_RWFromConstMem( bytes, 28 );
    CHECK( rw && SDL_ReadLE16( rw ) == 0x1234 && SDL_ReadBE16( rw ) == 0x1234 );
    CHECK( SDL_ReadLE32( rw ) == 0x12345678 && SDL_ReadBE32( rw ) == 0x12345678 );
    CHECK( SDL_ReadLE64( rw ) == wide && SDL_ReadBE64( rw ) == wide );
    SDL_RWclose( rw );
    SDL_Surface *src = SDL_CreateRGBSurface( 0, 4, 3, 24, 0xff0000, 0xff00, 0xff, 0 );
    CHECK( src && !SDL_FillRect( src, NULL, SDL_MapRGB( src->format, 12, 34, 56 ) ) );
    rw = SDL_RWFromMem( bytes, sizeof( bytes ) );
    CHECK( rw && !SDL_SaveBMP_RW( src, rw, 1 ) );
    rw = SDL_RWFromConstMem( bytes, sizeof( bytes ) );
    CHECK( rw );
    SDL_Surface *bmp = SDL_LoadBMP_RW( rw, 1 );
    CHECK( bmp && bmp->w == 4 && bmp->h == 3 );
    SDL_Surface *copy = SDL_ConvertSurface( bmp, src->format, 0 );
    CHECK( copy && !memcmp( src->pixels, copy->pixels, 12 ) );
    SDL_Rect rect = { 0, 0, 4, 3 };
    CHECK( SDL_LowerBlit( src, &rect, copy, &rect ) == 0 );
    CHECK( SDL_SetClipRect( copy, &rect ) );
    Uint8 r, g, b, a;
    Uint32 pixel = SDL_MapRGBA( copy->format, 42, 17, 88, 123 );
    SDL_GetRGB( pixel, copy->format, &r, &g, &b );
    CHECK( r == 42 && g == 17 && b == 88 );
    SDL_GetRGBA( pixel, copy->format, &r, &g, &b, &a );
    CHECK( r == 42 && g == 17 && b == 88 && a == 255 );
    SDL_GetClipRect( copy, &rect );
    CHECK( rect.w == 4 && rect.h == 3 );
    SDL_FreeSurface( copy );
    SDL_FreeSurface( bmp );
    SDL_FreeSurface( src );
    puts( "PASS RWops endian BMP surfaces" );
    return 1;
}

// Identify the filter through the getter without needing external input.
static int accept_event( const SDL_Event *event )
{
    return 1;
}

// Check event delivery, keyboard settings and the native window caption.
static int window_checks( void )
{
    SDL_Surface *screen = SDL_SetVideoMode( 320, 200, 32, 0 );
    char driver[64];
    CHECK( screen && SDL_VideoDriverName( driver, sizeof( driver ) ) );
    char *title = NULL;
    SDL_WM_SetCaption( "API test", "API" );
    SDL_WM_GetCaption( &title, NULL );
    CHECK( title && !strcmp( title, "API test" ) );
    SDL_Surface *converted = SDL_DisplayFormat( screen );
    CHECK( converted && converted->format->BitsPerPixel == screen->format->BitsPerPixel );
    SDL_FreeSurface( converted );
    int count, delay, interval;
    CHECK( SDL_GetKeyState( &count ) && count > SDLK_a );
    CHECK( !strcmp( SDL_GetKeyName( SDLK_a ), "a" ) );
    CHECK( !SDL_EnableKeyRepeat( 300, 35 ) );
    SDL_GetKeyRepeat( &delay, &interval );
    CHECK( delay == 300 && interval == 35 );
    SDL_SetModState( KMOD_LSHIFT );
    CHECK( SDL_GetModState( ) == KMOD_LSHIFT );
    SDL_SetModState( KMOD_NONE );
    SDL_SetEventFilter( accept_event );
    CHECK( SDL_GetEventFilter( ) == accept_event );
    SDL_Event event = { 0 };
    event.type = SDL_USEREVENT;
    event.user.code = 1234;
    CHECK( SDL_PushEvent( &event ) == 0 );
    CHECK( SDL_PeepEvents( &event, 1, SDL_PEEKEVENT, SDL_EVENTMASK( SDL_USEREVENT ) ) == 1 );
    CHECK( SDL_WaitEvent( &event ) && event.type == SDL_USEREVENT && event.user.code == 1234 );
    SDL_SetEventFilter( NULL );
    puts( "PASS events keyboard caption" );
    return 1;
}

// Return a failing status when any public API check fails.
int main( void )
{
    int ok = !SDL_Init( 0 ) && cd_checks( ) && helpers( ) && files( ) && sound( ) &&
             streams( ) && video_driver( ) && !SDL_InitSubSystem( SDL_INIT_VIDEO ) && window_checks( );
    SDL_Quit( );
    puts( ok ? "PASS API audit" : "FAIL API audit" );
    return ok ? 0 : 1;
}
