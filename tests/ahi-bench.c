/* Time AHI startup and a fixed stereo mixing workload. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>
#include <string.h>

static Sint16 samples[1024];
static Sint16 output[1024];
static volatile Uint32 calls;

// Supply two quiet voices to the stereo device.
static void voices( void *data, Uint8 *stream, int length )
{
    SDL_MixAudio( stream, (Uint8 *)samples, length, SDL_MIX_MAXVOLUME / 2 );
    SDL_MixAudio( stream, (Uint8 *)samples, length, SDL_MIX_MAXVOLUME / 4 );
    ++calls;
}

// Keep device timings separate from the cost of mixing two voices in RAM.
int main( void )
{
    SDL_AudioSpec want = { 0 };
    if ( SDL_Init( SDL_INIT_TIMER ) < 0 )
    {
        return 1;
    }
    for ( int i = 0; i < 1024; ++i )
    {
        samples[i] = (i & 32) ? 128 : -128;
    }
    want.freq = 22050;
    want.format = AUDIO_S16MSB;
    want.channels = 2;
    want.samples = 512;
    want.callback = voices;
    for ( int trial = 0; trial < 5; ++trial )
    {
        Uint32 start = SDL_GetTicks( );
        if ( SDL_OpenAudio( &want, NULL ) < 0 )
        {
            printf( "FAIL open %s\n", SDL_GetError( ) );
            SDL_Quit( );
            return 1;
        }
        Uint32 opened = SDL_GetTicks( ) - start;
        start = SDL_GetTicks( );
        for ( int i = 0; i < 4096; ++i )
        {
            memset( output, 0, sizeof( output ) );
            voices( NULL, (Uint8 *)output, sizeof( output ) );
        }
        Uint32 mixed = SDL_GetTicks( ) - start;
        if ( output[0] != -96 || output[32] != 96 )
        {
            puts( "FAIL mix" );
            SDL_CloseAudio( );
            SDL_Quit( );
            return 1;
        }
        calls = 0;
        SDL_PauseAudio( 0 );
        SDL_Delay( 350 );
        start = SDL_GetTicks( );
        SDL_CloseAudio( );
        Uint32 closed = SDL_GetTicks( ) - start;
        Uint32 callbacks = calls;
        printf( "open_ms=%lu close_ms=%lu callbacks=%lu mix4096_ms=%lu\n",
                (unsigned long)opened, (unsigned long)closed, (unsigned long)callbacks, (unsigned long)mixed );
        fflush( stdout );
        if ( !callbacks )
        {
            SDL_Quit( );
            return 1;
        }
    }
    SDL_Quit( );
    return 0;
}
