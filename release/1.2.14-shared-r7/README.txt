SDL 1.2 shared library for RTG Amigas (1.2.14-shared-r7)

SDL12RTG.library 1.8, GCC import archive, source and thirteen examples.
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
  Examples/update-tiles

Use SDL12RTG.library 1.8 with the supplied GCC nix20 import archive.
Build a client on the cross-compiler host from SDL12RTG-shared using
the default GCC stack calling convention.

  m68k-amigaos-gcc -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/examples/update-tiles.c SDK/lib/libSDL12RTG.a -lm -o update-tiles

Rebuild from the SDK drawer with .\build.ps1 -Shared -DevRoot C:\Ami\dev.

Examples
--------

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

Changes in r7
-------------

- SDL_UpdateRects joins consecutive rectangles in a software window
  when their union is a single strip. Complete rows can join too.
- The window path clips updates to the client area and skips empty
  rectangles. Pixels between separated tiles keep their old colours.
- Indexed window updates reuse a valid 8-to-32-bit colour mapping
  across multiple rectangles.
- The 68k palette loop expands 32 indices per iteration.
- Indexed blits to 32-bit surfaces process tightly packed rows as one
  block when neither surface has padding.
- Examples/update-tiles draws a moving band on a checkerboard and
  submits the changed tiles once per frame.
- The window-updates test reads back displayed pixels at 8, 16 and
  32 bpp. Use --bench to time five update patterns.
- The rtg-blit test checks conversions over 65535 pixels with padding
  on either surface and with tightly packed rows.
- SDL12RTG.library is now 1.8. The public headers and library vectors
  are unchanged from r6.

Window updates
--------------

Submit neighbouring tiles in row order in one SDL_UpdateRects call.
On a 320x200 indexed window, 64 adjacent 8x8 tiles took 10.50 us in
r7 and 45.21 us in r6. With three pixels between tiles, the same
call took 46.44 us in r7 and 44.24 us in r6. A full window update
took 114.68 us in r7 and 126.31 us in r6.

These are medians of four passes per implementation in one WinUAE
window, using the 68060 profile, 16 MiB JIT and a 32-bit Workbench.
The test used 68020 + FPU code. It timed SDL_UpdateRects alone.
Game frame rates and physical Amiga performance remain unmeasured.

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
