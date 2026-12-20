SDL 1.2 shared library for RTG Amigas (1.2.14-shared-r8)

SDL12RTG.library 1.9, GCC import archive, source and fifteen examples.
Requires AmigaOS 3.x, a 68020 or later with FPU and CyberGraphX or
Picasso96. Sound requires AHI with unit 0 configured.
Joystick support needs lowlevel.library V40 (AmigaOS 3.1).

Installation
------------

Quit clients using the old library. From SDL12RTG-shared in AmigaShell
run the following commands. Restart the system if the old version is
still resident.

  Copy Libs/SDL12RTG.library LIBS:
  Version LIBS:SDL12RTG.library FILE
  Stack 1048576
  Examples/hw-sprites
  Examples/hw-sprites --double

The new string functions require resident version 1.9 or later.
Use SDL12RTG.library 1.9 with the supplied GCC nix20 import archive.
Build a client on the cross-compiler host from SDL12RTG-shared using
the default GCC stack calling convention.

  m68k-amigaos-gcc -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/examples/hw-sprites.c SDK/lib/libSDL12RTG.a -lm -o hw-sprites

Rebuild from the SDK drawer with .\build.ps1 -Shared -DevRoot C:\Ami\dev.

Examples
--------

- hw-sprites compares window, fullscreen and page-flipped sprites.
- yuv-play accepts raw 160x120 I420 video or runs without a file.
- update-tiles redraws the changed tiles on a checkerboard.
- blit-modes compares three ways of drawing a transparent sprite.
- audio-tone plays a 440 Hz tone for one second.
- audio-mixer adds a second note after 800 ms.
- audio-wav plays an 8-bit or 16-bit mono or stereo PCM WAV file.
  Try Examples/audio-wav Examples/clip.wav for a half-second stereo test.
- condition wakes one worker and then the other two.
- worker-timer waits for five ticks of a 100 ms timer.
- input-check shows controller buttons. Space toggles mouse capture.
- cursor-warp moves the pointer back to the centre with Space.
- grab-iconv demonstrates pointer confinement and UTF-8 conversion.
- workbench-window shows keyboard events and iconification.
- gamma-ramp briefly demonstrates experimental software gamma.
- module-info resolves the SDL version function by name.

Press Esc or close the window to exit an interactive example.
See COPYING and CREDITS for the licence and original contributors.

Development blog
https://druid-of-hacra.github.io/sdl12-rtg/

Changes in r8
-------------

- SDL_Flip can exchange two Intuition screen bitmaps on exact-size
  fullscreen LUT8 and BGRA32 displays. No final frame blit is needed.
- Hardware sprites use the same bitmap format as the SDL drawing
  surface. This fixes incorrect colours on RGB16PC displays.
- Opaque blits between matching RGB565 hardware bitmaps can use RTG
  acceleration even on a byte-swapped display.
- Indexed hardware fills stop at the edge of the requested rectangle.
- Changing fullscreen modes releases the previous screen buffers and
  clears stale hardware palette flags.
- SDL_WM_ToggleFullScreen preserves software surfaces and pixels when
  switching between compatible true-colour RTG formats.
- SDL_GetVideoInfo reports total VRAM in KiB for the active Picasso96
  board when available. Zero means unknown.
- The CGX driver now distinguishes hardware bitmap blits from software
  transfers in the reported acceleration flags.
- SDL_SoftStretch samples the source directly, reuses repeated rows
  in RAM and speeds up equal-width and double-width scaling.
- Packed YUV overlays maintain row spacing when doubled inside a
  larger display surface.
- RGB24 overlays respect byte order and row padding on 68k.
- Indexed displays show the luma of planar and packed YUV overlays
  using a greyscale palette.
- SDL_strupr and SDL_strlwr convert strings in place.
- SDL_uitoa, SDL_ltoa, SDL_ultoa, SDL_lltoa and SDL_ulltoa work with
  the GCC nix20 runtime, including minimum signed values.
- SDL12RTG.library 1.9 appends six vectors. SDL_uitoa uses SDL_ultoa.
  Existing vectors keep their offsets.
- The hw-sprites example shows 32 moving sprites and prints the
  actual hardware, acceleration and page-flip flags.
- The yuv-play example generates a pattern or plays raw 160x120 I420
  video at a target rate of 25 frames per second.

Choosing a display mode
-----------------------

Run Examples/hw-sprites in a window, add --full for a single hardware
buffer or --double to request two fullscreen pages. Check SDL_DOUBLEBUF
in the returned flags. Windows and RGB16PC screens use a single buffer.
For direct CPU writes, lock each frame, read the current pixels and
pitch, then unlock before SDL_Flip. Redraw the full page. The next
writable page may still contain the frame from two flips ago.

At 640x480x32, presentation alone took 52.48 us with a hardware blit
and 9.44 us with page flipping. Including a copy from an application
buffer gave 661.82 and 600.24 us. At 320x200x8 the single hardware
buffer presented faster, 3.70 us against 10.07 us.

These are API timings from WinUAE, 68060 + FPU, 16 MiB JIT, Picasso96,
RTG vsync off. The programs target 68020 + FPU. The tests omit game
logic and do not predict frame rates on physical Amigas. See
MEASUREMENTS.txt in the source tree for both JIT configurations.

Using AHI
---------

Configure AHI unit 0. Start at low volume. AHI uses signed 8-bit or
signed big-endian 16-bit samples. Pass NULL for the obtained spec if
you want SDL to convert your PCM samples. Keep callback data alive
until SDL_CloseAudio returns. Release SDL_LockAudio before closing.

Experimental software gamma
----------------------------

Keep gamma at 1.0 in production games. A custom true-colour ramp makes
the CPU correct every updated pixel on every presentation, even when
the application sets the ramp only once. Use custom ramps for testing.
Software gamma is unavailable with page flipping.
