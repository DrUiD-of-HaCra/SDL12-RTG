/* Play a quiet 440 Hz square wave through AHI. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>

// Keep the oscillator phase across successive callback buffers.
static void tone( void *data, Uint8 *stream, int length )
{
    int *phase = data;
    Sint16 *samples = (Sint16 *)stream;
    for ( int i = 0; i < length / 2; ++i )
    {
        samples[i] = *phase < 11025 ? 2400 : -2400;
        *phase = (*phase + 440) % 22050;
    }
}

// Request native signed 16-bit mono samples for one second.
int main( void )
{
    SDL_AudioSpec want = { 0 };
    int phase = 0;
    want.freq = 22050;
    want.format = AUDIO_S16MSB;
    want.channels = 1;
    want.samples = 512;
    want.callback = tone;
    want.userdata = &phase;
    if ( SDL_Init( SDL_INIT_AUDIO ) < 0 || SDL_OpenAudio( &want, NULL ) < 0 )
    {
        puts( SDL_GetError( ) );
        SDL_Quit( );
        return 1;
    }
    SDL_PauseAudio( 0 );
    SDL_Delay( 1000 );
    SDL_CloseAudio( );
    SDL_Quit( );
    return 0;
}
