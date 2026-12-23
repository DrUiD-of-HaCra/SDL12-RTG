**SDL 1.2.15-RTG r12** adds CD Audio for classic Amigas. List tracks with `Examples/cd-player` or preview track 2 with `Examples/cd-player 2`. Both packages include source and 18 examples for AmigaOS 3.x, 68020 or later with FPU and RTG graphics.

Relink with `lib/libSDL.a` and the headers from `SDL12-RTG.zip`.

**My next project is SDL 2.0 for the Amiga!**

## Changes in r12

- CD Audio works through HD_SCSICMD on a compatible MMC drive.
- SDL_CDROM selects a device and unit. The default is uaescsi.device:0.
- The driver reports audio and data tracks, lengths and playback position.
- Games can play tracks or frame ranges, pause, resume and stop playback.
- Closing the CD subsystem releases handles left open by the application.
- Invalid drive indices and play ranges now report errors.
- Pause, resume and stop propagate device errors.
- Examples/cd-player lists the disc or previews one audio track.
- New tests cover RWops, BMP, WAV, events, threads and 26 libc macros.
- SDL12RTG.library 1.13 keeps the r11 shared vector table.

## Try CD Audio

  Stack 1048576
  Examples/cd-player
  Examples/cd-player 2

The first command after Stack lists tracks. The second plays up to five
seconds of track 2. Choose an audio track and start at low volume.
The drive provides the audio output independently of AHI.

For a drive on scsi.device unit 2, run Set SDL_CDROM scsi.device:2
before starting the program. Set SDL_CDROM disabled skips detection.
See docs/CD-Audio.md in the source drawer for details.

Both builds passed the CD transport tests with silent CUE images in
WinUAE. The mixed image starts with a data track. The emulator accepted
eject but still reported a stopped disc. Physical playback and tray
movement remain unverified.

[Development blog](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r12/) | [Example source](https://github.com/DrUiD-of-HaCra/SDL12-RTG/blob/1.2.15-r12/examples/cd-player.c) | [WinUAE validation](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.15-r12/validation/2026-12-23-r12)

## SHA-256

    1e1bc535b39e7ed7d275889021a665b1d0ed727116543c999df1bb336246433f  SDL12-RTG.zip
    bf937df99d10ef92201a66fca4aec90946f4c664ab91cc957c828dc81b7c84e9  SDL12-RTG.readme
