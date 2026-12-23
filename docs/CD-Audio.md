# CD Audio on AmigaOS 3.x

SDL12-RTG r12 uses the Exec device command HD_SCSICMD to control
one MMC-compatible optical drive. It defaults to uaescsi.device unit 0.
The device must implement audio playback commands. The drive handles audio
output independently of SDL audio and AHI. A working data mount alone does
not establish CD audio support.

## Try the example

From the extracted package run `Examples/cd-player` to list the disc,
then `Examples/cd-player 2` to preview track 2 for up to five seconds.
The [source](../examples/cd-player.c) uses the printed track number.
It refuses data tracks and leaves existing playback alone.

## Select the drive

Set the device name and unit in the AmigaShell that launches the game.
Use the actual device and unit from your CD mount configuration. For example,
if the drive is on unit 2 of scsi.device, run

```text
Set SDL_CDROM scsi.device:2
```

Use `Set SDL_CDROM disabled` to skip detection or `Unset SDL_CDROM`
to return to the default if no global variable exists. Selection happens
when initializing SDL_INIT_CDROM. Only the configured unit is probed.
The INQUIRY result must identify a CD/DVD device. A missing drive gives
zero drives. An empty drive can still be opened.

## Play a disc

Run CD operations and shutdown from the opening task. The driver owns a
single reply port and shares it between handles. The newest open handle
is the default for calls with NULL. Close handles when finished.
Quitting the subsystem also closes outstanding handles.

```c
if ( SDL_InitSubSystem( SDL_INIT_CDROM ) == 0 && SDL_CDNumDrives( ) > 0 )
{
    SDL_CD *drive = SDL_CDOpen( 0 );
    if ( drive )
    {
        if ( CD_INDRIVE( SDL_CDStatus( drive ) ) )
        {
            if ( SDL_CDPlayTracks( drive, 0, 0, 0, 0 ) < 0 )
            {
                fprintf( stderr, "%s\n", SDL_GetError( ) );
            }
            /* Keep the handle open while the game runs. */
        }
        SDL_CDClose( drive );
    }
}
SDL_QuitSubSystem( SDL_INIT_CDROM );
```

Read SDL_CDStatus before selecting tracks and after changing media.
SDL_CDPlayTracks uses zero-based track indices. SDL_CDPlay uses absolute
frames at 75 frames per second. Take the start from the track's offset,
which includes the MSF pregap. The entry at track[numtracks] marks lead-out.
The shared SDL 1.2 code clips ten frames from track-based playback.

## Validation

[The runner](../tests/run-cd-audio.ps1) uses a separate WinUAE profile
and a private DH0 in build/cdda. After building both libraries and preparing
the standard SDL test machine, run the three CD commands in the
[API audit](SDL-API-audit.md). These generate an empty drive, a mixed
data/audio disc and a two-track audio disc. Each populated image has
1,050 sectors of 2,352 bytes, with a track boundary at six seconds.
The sectors contain silence. Progress is observed through READ SUB-CHANNEL.

Only the final shared client in the mixed run requests unloading the image.
The emulator accepted the command and still reported the disc as stopped.
Actual tray movement, hardware audio routing and non-UAE controllers remain
untested. This backend does not implement native CD32 cd.device commands,
digital audio extraction or a software CD mixer.
