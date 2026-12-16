/* Native AHI lifecycle and PCM conversion checks. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>
#include <string.h>

struct Playback
{
    volatile Uint32 calls;
    int bad;
    Uint16 format;
    int length;
};

// Return the byte that represents silence at this offset in a PCM frame.
static Uint8 quiet( Uint16 format, int offset )
{
    if ( format == AUDIO_U8 || (format == AUDIO_U16LSB && (offset & 1)) ||
         (format == AUDIO_U16MSB && !(offset & 1)) )
    {
        return 0x80;
    }
    return 0;
}

// Verify the stream before the application writes anything. Leave it silent.
static void inspect( void *data, Uint8 *stream, int length )
{
    struct Playback *p = data;
    if ( length != p->length )
    {
        p->bad = 1;
    }
    for ( int i = 0; i < length; ++i )
    {
        if ( stream[i] != quiet( p->format, i ) )
        {
            p->bad = 1;
        }
    }
    ++p->calls;
}

// Check signedness and byte order with nonzero samples independently of AHI.
static int convert( Uint16 format, int channels )
{
    SDL_AudioCVT cvt = { 0 };
    Uint8 input[16], expected[16];
    int wide = (format & 255) == 16;
    Uint16 native = wide ? AUDIO_S16MSB : AUDIO_S8;
    for ( int i = 0; i < 16; ++i )
    {
        int source = wide && !(format & 0x1000) ? (i ^ 1) : i;
        expected[i] = i * 17;
        input[source] = expected[i] ^ quiet( format, source );
    }
    int result = SDL_BuildAudioCVT( &cvt, format, channels, 22050, native, channels, 22050 );
    if ( result < 0 || cvt.len_mult != 1 )
    {
        return 0;
    }
    cvt.buf = input;
    cvt.len = sizeof( input );
    if ( result && (SDL_ConvertAudio( &cvt ) || cvt.len_cvt != sizeof( expected )) )
    {
        return 0;
    }
    return !memcmp( input, expected, sizeof( expected ) );
}

// Require progress without assuming a particular AHI driver latency.
static int progress( struct Playback *p )
{
    Uint32 start = SDL_GetTicks( );
    Uint32 before = p->calls;
    while ( p->calls - before < 3 && SDL_GetTicks( ) - start < 2000 )
    {
        SDL_Delay( 5 );
    }
    return p->calls - before >= 3;
}

// Exercise automatic conversion and accepting the actual hardware format.
static int play( Uint16 format, int channels, int accept )
{
    struct Playback state = { 0 };
    SDL_AudioSpec want = { 0 }, got = { 0 };
    want.callback = inspect;
    want.userdata = &state;
    want.samples = 512;
    want.freq = 22050;
    want.channels = channels;
    want.format = format;
    Uint32 start = SDL_GetTicks( );
    if ( SDL_OpenAudio( &want, accept ? &got : NULL ) < 0 )
    {
        return 0;
    }
    Uint32 elapsed = SDL_GetTicks( ) - start;
    state.format = accept ? got.format : format;
    state.length = 512 * channels * ((format & 255) / 8);
    int ok = SDL_GetAudioStatus( ) == SDL_AUDIO_PAUSED && !state.calls;
    if ( accept )
    {
        ok &= got.format == ((format & 255) == 8 ? AUDIO_S8 : AUDIO_S16MSB) &&
              got.freq == want.freq && got.channels == channels && got.size == state.length;
    }
    if ( format == AUDIO_S16MSB && channels == 2 && !accept )
    {
        ok &= SDL_OpenAudio( &want, NULL ) < 0;
        SDL_ClearError( );
    }
    SDL_PauseAudio( 0 );
    ok &= SDL_GetAudioStatus( ) == SDL_AUDIO_PLAYING && progress( &state );
    if ( format == AUDIO_S16MSB && channels == 2 )
    {
        SDL_LockAudio( );
        Uint32 before = state.calls;
        SDL_Delay( 80 );
        ok &= before == state.calls;
        SDL_PauseAudio( 1 );
        SDL_UnlockAudio( );
        SDL_Delay( 80 );
        ok &= before == state.calls && SDL_GetAudioStatus( ) == SDL_AUDIO_PAUSED;
        SDL_PauseAudio( 0 );
        ok &= progress( &state );
    }
    start = SDL_GetTicks( );
    SDL_CloseAudio( );
    Uint32 closed = SDL_GetTicks( ) - start;
    ok &= !state.bad && SDL_GetAudioStatus( ) == SDL_AUDIO_STOPPED;
    printf( "%04x ch=%d obtained=%d callbacks=%lu open_ms=%lu close_ms=%lu ok=%d\n",
            format, channels, accept, (unsigned long)state.calls, (unsigned long)elapsed,
            (unsigned long)closed, ok );
    fflush( stdout );
    return ok;
}

// Reject unsupported requests in the worker and propagate its error to the caller.
static int reject( Uint16 format, int channels, const char *reason )
{
    SDL_AudioSpec want = { 0 };
    want.callback = inspect;
    want.format = format;
    want.channels = channels;
    want.freq = 22050;
    want.samples = 512;
    SDL_ClearError( );
    int result = SDL_OpenAudio( &want, NULL );
    printf( "rejected %04x ch=%d rc=%d error=%s\n", format, channels, result, SDL_GetError( ) );
    fflush( stdout );
    return result < 0 && SDL_GetAudioStatus( ) == SDL_AUDIO_STOPPED && strstr( SDL_GetError( ), reason );
}

// Check repeated failure recovery, PCM data, callback exclusion and shutdown.
int main( void )
{
    const Uint16 formats[] = { AUDIO_U8, AUDIO_S8, AUDIO_U16LSB, AUDIO_U16MSB, AUDIO_S16LSB, AUDIO_S16MSB };
    char name[16];
    int ok = SDL_Init( SDL_INIT_TIMER ) == 0 && SDL_AudioInit( "AHI" ) == 0;
    ok = ok && SDL_AudioDriverName( name, sizeof( name ) ) && !strcmp( name, "AHI" );
    ok = ok && reject( AUDIO_S16MSB, 4, "mono or stereo" ) && !SDL_AudioDriverName( name, sizeof( name ) );
    ok = ok && reject( AUDIO_S16MSB, 6, "mono or stereo" ) && reject( 0x8018, 2, "format" );
    for ( int i = 0; ok && i < 6; ++i )
    {
        for ( int channels = 1; ok && channels <= 2; ++channels )
        {
            ok = convert( formats[i], channels ) && play( formats[i], channels, 0 ) &&
                 play( formats[i], channels, 1 );
        }
    }
    if ( !ok )
    {
        printf( "FAIL AHI %s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    if ( ok )
    {
        puts( "PASS AHI audio" );
    }
    return ok ? 0 : 10;
}
