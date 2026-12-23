// SDL 1.2 CD Audio for AmigaOS. List the disc or preview one track.
// SPDX-License-Identifier: LGPL-2.1-or-later
#include <SDL/SDL.h>
#include <stdio.h>
#include <stdlib.h>

// List physical track numbers and play at most five seconds on request.
static int preview( SDL_CD *drive, int requested )
{
    CDstatus state = SDL_CDStatus( drive );
    if ( state == CD_ERROR )
    {
        fprintf( stderr, "%s\n", SDL_GetError( ) );
        return 1;
    }
    if ( state == CD_TRAYEMPTY )
    {
        puts( "Insert a CD and try again." );
        return 1;
    }

    const SDL_CDtrack *selected = NULL;
    for ( int i = 0; i < drive->numtracks; ++i )
    {
        const SDL_CDtrack *track = &drive->track[i];
        int minutes, seconds, frames;
        FRAMES_TO_MSF( track->length, &minutes, &seconds, &frames );
        printf( "%02d  %-5s  %02d:%02d.%02d\n", track->id,
                track->type == SDL_DATA_TRACK ? "data" : "audio", minutes, seconds, frames );
        if ( track->id == requested )
        {
            selected = track;
        }
    }
    if ( !requested )
    {
        puts( "Run cd-player with an audio track number to hear a five-second preview." );
        return 0;
    }
    if ( !selected || selected->type != SDL_AUDIO_TRACK )
    {
        puts( "Choose an audio track from the list." );
        return 1;
    }
    if ( state != CD_STOPPED )
    {
        puts( "Stop the current playback first." );
        return 1;
    }

    int length = selected->length < 5 * CD_FPS ? selected->length : 5 * CD_FPS;
    if ( SDL_CDPlay( drive, selected->offset, length ) < 0 )
    {
        fprintf( stderr, "%s\n", SDL_GetError( ) );
        return 1;
    }
    printf( "Playing track %d for %d frames.\n", requested, length );
    fflush( stdout );
    SDL_Delay( length * 1000 / CD_FPS );
    if ( SDL_CDStop( drive ) < 0 )
    {
        fprintf( stderr, "%s\n", SDL_GetError( ) );
        return 1;
    }
    puts( "Preview finished." );
    return 0;
}

// Initialize only the timer and CD subsystems. The drive supplies the audio.
int main( int argc, char **argv )
{
    char *end = NULL;
    long number = argc == 2 ? strtol( argv[1], &end, 10 ) : 0;
    if ( argc > 2 || (argc == 2 && (*end || number < 1 || number > SDL_MAX_TRACKS)) )
    {
        puts( "Usage: cd-player [track-number]" );
        return 1;
    }
    if ( SDL_Init( SDL_INIT_CDROM | SDL_INIT_TIMER ) < 0 )
    {
        fprintf( stderr, "%s\n", SDL_GetError( ) );
        return 1;
    }
    int result = 1;
    if ( SDL_CDNumDrives( ) > 0 )
    {
        printf( "Drive %s\n", SDL_CDName( 0 ) );
        SDL_CD *drive = SDL_CDOpen( 0 );
        if ( drive )
        {
            result = preview( drive, number );
            SDL_CDClose( drive );
        }
        else
        {
            fprintf( stderr, "%s\n", SDL_GetError( ) );
        }
    }
    else
    {
        puts( "No CD drive found. Check SDL_CDROM (device:unit)." );
    }
    SDL_Quit( );
    return result;
}
