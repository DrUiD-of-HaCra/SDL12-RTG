// Exercise a generated two-track disc in the isolated WinUAE test profile.
#include <SDL/SDL.h>
#include <stdio.h>
#include <string.h>

// Log both the transport state and the position returned by the device.
static int status( SDL_CD *drive, CDstatus expected )
{
    CDstatus actual = SDL_CDStatus( drive );
    printf( "status=%d tracks=%d track=%d frame=%d\n", actual, drive->numtracks,
            drive->cur_track, drive->cur_frame );
    fflush( stdout );
    return actual == expected;
}

// Restrict transport commands to the test device and both expected track offsets.
static int exercise( int mixed, int eject )
{
    if ( SDL_Init( SDL_INIT_CDROM | SDL_INIT_TIMER ) < 0 )
    {
        return 0;
    }
    printf( "drives=%d\n", SDL_CDNumDrives( ) );
    const char *name = SDL_CDName( 0 );
    if ( !name || strcmp( name, "uaescsi.device:0" ) )
    {
        return 0;
    }
    printf( "drive=%s\n", name );
    SDL_CD *drive = SDL_CDOpen( 0 );
    if ( !drive || !status( drive, CD_STOPPED ) || drive->numtracks != 2 )
    {
        return 0;
    }
    for ( int i = 0; i <= 2; ++i )
    {
        SDL_CDtrack *track = &drive->track[i];
        printf( "id=%u type=%u offset=%lu length=%lu\n", track->id, track->type,
                (unsigned long)track->offset, (unsigned long)track->length );
    }
    if ( drive->track[0].offset != 150 || drive->track[0].length != 450 ||
         drive->track[1].offset != 600 || drive->track[1].length != 600 ||
         drive->track[2].offset != 1200 || drive->track[2].id != 0xaa ||
         drive->track[0].type != (mixed ? SDL_DATA_TRACK : SDL_AUDIO_TRACK) || drive->track[1].type )
    {
        return 0;
    }
    SDL_CD *other = SDL_CDOpen( 0 );
    if ( !other || SDL_CDStatus( NULL ) != CD_STOPPED )
    {
        return 0;
    }
    SDL_CDClose( other );
    if ( SDL_CDStatus( NULL ) != CD_STOPPED || SDL_CDPlayTracks( drive, mixed ? 0 : 1, 0, 0, 0 ) )
    {
        return 0;
    }
    SDL_Delay( 850 );
    if ( !status( drive, CD_PLAYING ) || drive->cur_track != 1 || SDL_CDPause( drive ) )
    {
        return 0;
    }
    SDL_Delay( 300 );
    if ( !status( drive, CD_PAUSED ) )
    {
        return 0;
    }
    int paused = drive->cur_frame;
    SDL_Delay( 400 );
    if ( !status( drive, CD_PAUSED ) || drive->cur_frame != paused || SDL_CDResume( drive ) )
    {
        return 0;
    }
    SDL_Delay( 750 );
    if ( !status( drive, CD_PLAYING ) || drive->cur_frame <= paused || SDL_CDStop( drive ) )
    {
        return 0;
    }
    SDL_Delay( 250 );
    if ( !status( drive, CD_STOPPED ) || SDL_CDPlay( drive, mixed ? 675 : 225, 225 ) )
    {
        return 0;
    }
    SDL_Delay( 650 );
    if ( !status( drive, CD_PLAYING ) || drive->cur_track != mixed || drive->cur_frame < 75 ||
         SDL_CDStop( drive ) )
    {
        return 0;
    }
    SDL_QuitSubSystem( SDL_INIT_CDROM );
    if ( SDL_InitSubSystem( SDL_INIT_CDROM ) || SDL_CDNumDrives( ) != 1 ||
         SDL_CDStatus( NULL ) != CD_ERROR )
    {
        return 0;
    }
    drive = SDL_CDOpen( 0 );
    if ( !drive || !status( drive, CD_STOPPED ) )
    {
        return 0;
    }
    if ( eject )
    {
        if ( SDL_CDEject( drive ) )
        {
            return 0;
        }
        SDL_Delay( 600 );
        printf( "eject accepted, subsequent status=%d\n", SDL_CDStatus( drive ) );
    }
    SDL_CDClose( drive );
    puts( "PASS close and reopen" );
    return 1;
}

// Check selection without issuing any transport commands.
static int check_selection( int empty )
{
    if ( SDL_Init( SDL_INIT_CDROM ) )
    {
        return 0;
    }
    printf( "drives=%d\n", SDL_CDNumDrives( ) );
    if ( !empty )
    {
        return SDL_CDNumDrives( ) == 0;
    }
    SDL_CD *drive = SDL_CDOpen( 0 );
    int ok = drive && status( drive, CD_TRAYEMPTY );
    if ( drive )
    {
        SDL_CDClose( drive );
    }
    return ok;
}

// Only the isolated runner asks the last client to unload the generated image.
int main( int argc, char **argv )
{
    int mixed = argc > 1 && !strcmp( argv[1], "mixed" );
    int eject = mixed && argc == 3 && !strcmp( argv[2], "unload-image" );
    int empty = argc > 1 && !strcmp( argv[1], "empty" );
    int disabled = argc > 1 && !strcmp( argv[1], "disabled" );
    int ok = empty || disabled ? check_selection( empty ) : exercise( mixed, eject );
    if ( !ok )
    {
        printf( "error=%s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    puts( ok ? "PASS CD audio" : "FAIL CD audio" );
    return !ok;
}
