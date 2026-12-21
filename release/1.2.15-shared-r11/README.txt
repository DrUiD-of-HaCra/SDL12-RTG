SDL 1.2 shared library for RTG Amigas (1.2.15-shared-r11)

SDL12RTG.library 1.12, GCC import archive, source and seventeen examples.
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

The MiniGL calls added in r10 require version 1.11 or later.
Use SDL12RTG.library 1.12 with the supplied GCC nix20 import archive.
Build a client on the cross-compiler host from SDL12RTG-shared using
the default GCC stack calling convention.

  m68k-amigaos-gcc -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/examples/hw-sprites.c SDK/lib/libSDL12RTG.a -lm -o hw-sprites

Rebuild from the SDK drawer with .\build.ps1 -Shared -DevRoot C:\Ami\dev.

Examples
--------

- minigl-cube shows a rotating cube. Add bench for a timed run.
- minigl tests the GL backend or software video.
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

Building the MiniGL example
---------------------------

From the same drawer on the compiler host, use these commands.
The first uses SDL_GL_GetProcAddress. The other two link libGL.a.

  m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/tests/minigl.c SDK/lib/libSDL12RTG.a -lm -o minigl
  m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/tests/minigl.c -DLINK_GL SDK/lib/libGL.a SDK/lib/libSDL12RTG.a -lm -o minigl-link
  m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/tests/minigl-cube.c SDK/lib/libGL.a SDK/lib/libSDL12RTG.a -lm -o minigl-cube

Include SDL/SDL_opengl.h for the supported subset. See SDL_glprocs.h
for the function list. GLU is not required. Use one current context.
Call SDL_MiniGL_Bind after each successful GL mode change if linking
libGL.a. Check for zero before drawing. Never reuse stale addresses.

Development blog
https://druid-of-hacra.github.io/devlog/sdl12-rtg-r11/

Changes in r11
-------------

- SDL_VERSION and SDL_Linked_Version now report SDL 1.2.15.
- SDL12RTG.library 1.12 keeps the r10 vector table and stack ABI.
- Blits within a software surface handle overlap in both directions.
- Joystick event handlers check control indices before writing state.
- SDL_JoystickOpen reports allocation failures.
- A pending resize follows the last requested size even when the
  window returns to its original dimensions.
- The mouse range follows the new size.
- Timers start before video and audio and shut down after them.
- SDL_DisplayFormatAlpha preserves BGRA channel order on BGRX displays.
- GCC byte swaps use the classic 68k path on supported targets.
- SDL_GetWMInfo returns -1 for an incompatible version, 0 when no
  window is available and 1 on success.
- The regression suite includes tests/migration.c.

Upgrading from r10
------------------

Initialize info.version with SDL_VERSION(&info.version) and check
SDL_GetWMInfo(&info) == 1 before using the window handle. An r10
shared client built with the 1.2.14 headers and import library
obtained a valid handle with resident library 1.12 in WinUAE.

The static and shared builds passed the migration tests. The main
suite passed 1910 cases and matched nine pixel checksums. One Wazp3D
cycle run stalled for an unknown reason. Both retries completed.

Trying MiniGL
-------------

  Stack 1048576
  Examples/minigl auto
  Examples/minigl blit
  Examples/minigl-cube
  Examples/minigl-cube bench

Press Esc to close the interactive cube. The benchmark reports draw,
swap and total loop times in milliseconds. These are client timings.
They include no guarantee that the display has finished each frame.

Use SDL_MapRGBA on the overlay. Respect the surface pitch even on a
16-bit display. SDL_Flip updates the whole overlay. Finish the frame
with one SDL_GL_SwapBuffers call. Classic uses RGBA4444 textures.
On Wazp3D an immediate GL read before swap can miss the last tile.
The full image test reads the native window after presentation.

GL requires a compatible minigl.library in LIBS: with dispatch ABI 5
and at least 840 bytes in the table. MiniGL Classic 29.1 needs Warp3D.
MiniGL 29.0 is too old. No third-party 3D drivers are included.

The example requests 320x200, 16 bpp, a 16-bit depth buffer and double
buffering. In auto mode the client logs any failure to create a GL mode
and calls SDL_SetVideoMode again for software rendering. Discard old
surface pointers. Release textures before switching modes, then resolve
functions and recreate textures after each new GL context.

Driver observations
-------------------

- With Classic 29.1 and Wazp3D the depth test worked. The driver
  returned zero for depth and double buffering. SDL reports these
  attributes as unavailable when Classic returns zero.
- For coloured triangles with vertex arrays, use a texture as shown
  in the example. A constant colour alone gave white on Wazp3D.
- QuarkTex NG 1.2 beta 2 reported 24 depth bits and no double buffer.
  The visible frame lagged by one swap in both display modes. The
  first swap left the background visible in the RGB sequence test.
- These observations are from WinUAE 6.0.2 x64, 68060 with FPU,
  16 MiB JIT and Picasso96. Physical hardware remains untested.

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
