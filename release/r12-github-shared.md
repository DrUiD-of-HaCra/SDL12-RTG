**SDL 1.2.15-RTG r12** adds CD Audio for classic Amigas. List tracks with `Examples/cd-player` or preview track 2 with `Examples/cd-player 2`. Both packages include source and 18 examples for AmigaOS 3.x, 68020 or later with FPU and RTG graphics.

Quit clients using the old library, copy `Libs/SDL12RTG.library` to `LIBS:` and restart if the old library is still resident. Use the supplied SDK for new builds.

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

[Development blog](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r12/) | [Example source](https://github.com/DrUiD-of-HaCra/SDL12-RTG/blob/1.2.15-shared-r12/examples/cd-player.c) | [WinUAE validation](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.15-shared-r12/validation/2026-12-23-r12)

## SHA-256

    98172a4d0b04ba2dd69474f1e3df45526facd445827f3e9812ba816fcb72c31f  SDL12-RTG_lib.lha
    3efceb79e6dc9c254fd1c1f4973ec1691cd96e92044fb60e0fc372939578bf02  SDL12-RTG_lib.readme
    d3de7f516fc4e612f6c46daad57e3119e3c9cc171dfc804dcebb6eea984eea20  SDL12RTG.library
