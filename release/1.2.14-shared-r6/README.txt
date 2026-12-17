SDL 1.2 shared library for RTG Amigas (1.2.14-shared-r6)

SDL12RTG.library 1.7, GCC import archive, source and twelve examples.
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
  Examples/blit-modes

Use SDL12RTG.library 1.7 with the supplied GCC nix20 import archive.
Build a client on the cross-compiler host from SDL12RTG-shared using
the default GCC stack calling convention.

  m68k-amigaos-gcc -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/examples/blit-modes.c SDK/lib/libSDL12RTG.a -lm -o blit-modes

Rebuild from the SDK drawer with .\build.ps1 -Shared -DevRoot C:\Ami\dev.

Examples
--------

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

Changes in r6
-------------

- The 68k blitter blends red and blue together when drawing ARGB or
  RGBA sprites onto RGBX surfaces.
- Surface alpha uses the same calculation for XRGB and RGBX sources.
- Surface alpha 128 uses a rounded average. It also works when a
  colour key makes part of a sprite transparent.
- The 68020 and later palette loop expands eight indices at a time
  when drawing an 8-bit surface onto a 32-bit destination.
- Indexed blits now respect row padding when the destination pitch is
  not divisible by four. This fixes shifted rows with and without a key.
- Examples/blit-modes draws three gold discs on a checkerboard. Compare
  colour key, surface alpha 128 and a per-pixel fade from left to right.
- The rtg-blit test checks all 256 alpha values and padded rows. Run
  it with --bench to time RAM blits and window updates separately.
- SDL12RTG.library is now 1.7. Public headers and library vectors are
  unchanged from r5.

Performance
-----------

In WinUAE with a 68060 and JIT off, blending a 640x480 sprite in RAM
took 45.16 ms with per-pixel alpha, down from 70.87 ms in r5. Surface
alpha 128 took 21.03 ms, down from 65.19 ms. These are averages of
two runs per version using 68020 + FPU binaries.

An indexed 320x200 window update took 1.55 ms, down from 1.76 ms.
With JIT enabled, the same update averaged 0.134 ms versus 0.131 ms
in r5. Timings on a physical Amiga will depend on the machine.

A playtest of Roller showed a small overall improvement. The difference
was most noticeable in windowed mode. No frame rate was recorded.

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
