#include <SDL/SDL.h>
#include <stdio.h>

static volatile Uint32 count;

// Count callbacks without generating audible samples.
static void count_audio( void *data, Uint8 *buf, int len )
{
    ++count;
}

// Time three normal opens before requesting four channels.
int main( void )
{
    SDL_AudioSpec want = { 0 };
    if ( SDL_Init( SDL_INIT_AUDIO | SDL_INIT_TIMER ) < 0 )
    {
        return 1;
    }
    want.freq = 22050;
    want.format = AUDIO_S16MSB;
    want.samples = 512;
    want.channels = 2;
    want.callback = count_audio;
    for ( int i = 0; i < 4; ++i )
    {
        if ( i == 3 )
        {
            want.channels = 4;
        }
        printf( "opening %d channels\n", want.channels );
        fflush( stdout );
        Uint32 start = SDL_GetTicks( );
        if ( SDL_OpenAudio( &want, NULL ) < 0 )
        {
            printf( "error after %lu ms: %s\n", (unsigned long)(SDL_GetTicks( )-start), SDL_GetError( ) );
            break;
        }
        Uint32 elapsed = SDL_GetTicks( ) - start;
        count = 0;
        SDL_PauseAudio( 0 );
        SDL_Delay( 300 );
        start = SDL_GetTicks( );
        SDL_CloseAudio( );
        printf( "open=%lu ms callbacks=%lu close=%lu ms\n", (unsigned long)elapsed,
                (unsigned long)count, (unsigned long)(SDL_GetTicks( )-start) );
    }
    SDL_Quit( );
    return 0;
}
