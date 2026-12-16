/* Play a PCM WAV using SDL's automatic format conversion. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>
#include <string.h>

struct Clip
{
    Uint8 *next;
    Uint32 left;
    int drained;
};

// Leave the end of the last buffer silent. Allow both AHI buffers to drain.
static void play( void *data, Uint8 *stream, int length )
{
    struct Clip *clip = data;
    if ( !clip->left )
    {
        ++clip->drained;
        return;
    }
    Uint32 bytes = clip->left < (Uint32)length ? clip->left : (Uint32)length;
    memcpy( stream, clip->next, bytes );
    clip->next += bytes;
    clip->left -= bytes;
}

// Keep the WAV allocation alive until the playback task has stopped.
int main( int argc, char **argv )
{
    SDL_AudioSpec want = { 0 };
    struct Clip clip = { 0 };
    Uint8 *samples = NULL;
    if ( argc != 2 )
    {
        puts( "Usage: audio-wav path/to/sample.wav" );
        return 1;
    }
    if ( SDL_Init( SDL_INIT_AUDIO ) < 0 || !SDL_LoadWAV( argv[1], &want, &samples, &clip.left ) )
    {
        puts( SDL_GetError( ) );
        SDL_Quit( );
        return 1;
    }
    clip.next = samples;
    want.samples = 512;
    want.callback = play;
    want.userdata = &clip;
    if ( SDL_OpenAudio( &want, NULL ) < 0 )
    {
        puts( SDL_GetError( ) );
        SDL_FreeWAV( samples );
        SDL_Quit( );
        return 1;
    }
    SDL_PauseAudio( 0 );
    int done = 0;
    while ( !done )
    {
        SDL_Delay( 20 );
        SDL_LockAudio( );
        done = clip.drained >= 2;
        SDL_UnlockAudio( );
    }
    SDL_CloseAudio( );
    SDL_FreeWAV( samples );
    SDL_Quit( );
    return 0;
}
