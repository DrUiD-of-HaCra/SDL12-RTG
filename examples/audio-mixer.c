/* Mix two looping notes into a mono buffer. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <math.h>
#include <stdio.h>

struct Notes
{
    Sint16 low[512], high[512];
    int volume;
};

// The native mono format provides 512 signed samples per callback.
static void mix( void *data, Uint8 *stream, int length )
{
    struct Notes *notes = data;
    if ( length == sizeof( notes->low ) )
    {
        SDL_MixAudio( stream, (Uint8 *)notes->low, length, SDL_MIX_MAXVOLUME / 2 );
        SDL_MixAudio( stream, (Uint8 *)notes->high, length, notes->volume );
    }
}

// Prepare two whole numbers of cycles and enable the second note halfway.
int main( void )
{
    struct Notes notes = { 0 };
    SDL_AudioSpec want = { 0 };
    for ( int i = 0; i < 512; ++i )
    {
        double angle = 6.283185307179586 * i / 512;
        notes.low[i] = (Sint16)(6000 * sin( 10 * angle ));
        notes.high[i] = (Sint16)(6000 * sin( 15 * angle ));
    }
    want.freq = 22050;
    want.channels = 1;
    want.format = AUDIO_S16MSB;
    want.samples = 512;
    want.callback = mix;
    want.userdata = &notes;
    if ( SDL_Init( SDL_INIT_AUDIO ) < 0 || SDL_OpenAudio( &want, NULL ) < 0 )
    {
        puts( SDL_GetError( ) );
        SDL_Quit( );
        return 1;
    }
    SDL_PauseAudio( 0 );
    SDL_Delay( 800 );
    SDL_LockAudio( );
    notes.volume = SDL_MIX_MAXVOLUME / 2;
    SDL_UnlockAudio( );
    SDL_Delay( 800 );
    SDL_CloseAudio( );
    SDL_Quit( );
    return 0;
}
