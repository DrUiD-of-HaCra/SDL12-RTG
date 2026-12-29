SDL 1.2 shared for AGA and RTG (1.2.15-shared-r15)

SDL12RTG.library 1.16, GCC import archives, headers and source.
Both FPU and SoftFloat builds include 20 AmigaShell programs each.
PCM audio requires AHI. MiniGL needs RTG and compatible 3D drivers.

Installation
------------

Quit all clients and back up LIBS:SDL12RTG.library.
From SDL12RTG-shared copy ONE
version to LIBS: and restart if the old library remains resident.

With FPU
  Copy Libs/SDL12RTG.library LIBS:

Without FPU
  Copy Soft/Libs/SDL12RTG.library LIBS:

For a specific CPU, copy ONE matching resident under the runtime name.
For example, on a 68040 with an FPU, use
  Copy Variants/FPU/SDL12RTG_040.library LIBS:SDL12RTG.library

On an AC68080 with AMMX and software floating point, use
  Copy AMMX/Soft/SDL12RTG_AMMX.library LIBS:SDL12RTG.library

All variants report 1.16.
  Version LIBS:SDL12RTG.library FILE

Use the standard GCC stack ABI and the matching import archive.
For a named variant, use libSDL12RTG_SUFFIX.a and, if needed,
libGL_SUFFIX.a from the same directory as the selected resident.
For the default 020 build, choose the matching command below.
  m68k-amigaos-gcc -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/tests/aga.c SDK/lib/libSDL12RTG.a -lm -o aga-check
  m68k-amigaos-gcc -mcpu=68020 -msoft-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/tests/aga.c Soft/lib/libSDL12RTG.a -lm -o aga-check

Rebuild from SDK with .\build.ps1 -Shared -DevRoot C:\Ami\dev.
Add -SoftFloat for the Soft variant.
Build tools include AmigaDev GCC 16 and vasmm68k_mot.

Development blog
https://druid-of-hacra.github.io/devlog/sdl12-rtg-r15/

Changes in r15
--------------

- XRGB to RGB565 conversion packs two pixels at a time.
- RGB565 conversion preserves odd byte pitches and short rows.
- Color-key blits use an unrolled loop.
- The general RGBX alpha loop processes more pixels per iteration.
- AGA combines adjacent tiles before chunky-to-planar conversion.
- Gaps and unreported pixels keep their original contents.
- CPU builds cover the 68020, 68030, 68040 and 68060.
- Each CPU build comes in FPU and SoftFloat versions.
- Separate AC68080 AMMX builds include padded copies and fills.
- AMMX also handles selected pixel conversions, color keys and alpha.
- SDL12RTG.library 1.16 keeps the r14 vectors and GCC stack ABI.

Choosing a build
----------------

Use the top-level files on a 68020 or later with an FPU. Use the Soft
drawer on a CPU without an FPU or when unsure. Match the application's
floating-point options to its SDK. A Soft library cannot remove FPU
instructions already present in an application or another library.

The 020 build is the default. Choose a matching processor in
Variants/FPU or Variants/Soft. AMMX/FPU and AMMX/Soft are optional
builds for AC68080 systems with working AMMX. Confirm support on the
board before using them. PiStorm users should choose a standard build.

Try AGA
-------

  Stack 1048576
  Set SDL_VIDEODRIVER AGA
  Soft/Examples/aga-check
  Unset SDL_VIDEODRIVER

On a machine with RTG modes SDL chooses RTG first. The AGA driver
opens a private 8-plane screen. Request SDL_FULLSCREEN at 8 bpp and
set the palette with SDL_SetColors. Windowed video and MiniGL require RTG.
Most of the windowed examples need RTG.

Request SDL_DOUBLEBUF and check the returned flag. Use SDL_Flip for
each complete frame. Refresh surface->pixels after a successful flip.
When another window obscures the screen, retry after it moves away.
On 320x200 the extra page takes about 64 KB of Chip RAM and another
64 KB for the chunky buffer. SDL can fall back to a single buffer.

Mikael Kalms' converter handles full frames and partial updates on
visible packed screens with a width divisible by 32 and zero origin.
Use Set SDL_AMIGA_C2P system for system conversion or try
Set SDL_AMIGA_C2P bm_040 on 040/060. Unset SDL_AMIGA_C2P restores the
default next time. The standard binaries require no AMMX instructions.

In WinUAE on a 68040 at 50 MHz, updating a 320x64 strip as twenty
adjacent tiles took 6.21 ms per batch in r15 and 22.78 ms in r14.
These times measure SDL_UpdateRects and WaitBlit on a PAL AGA screen.
Real PiStorm and Vampire performance remains unverified.

Try a controller
----------------

Connect the pad before starting the game. Run Soft/Examples/gamepad-probe
to inspect the controls, or try input-check on RTG. USB pads require a
compatible USB stack and driver. Classic joysticks and CD32 pads use
lowlevel.library V40. Set SDL_AMIGA_JOYSTICK cd32 selects digital
directions on axes 0 and 1. Unset SDL_AMIGA_JOYSTICK restores the
default mapping. USB tests used synthetic states and emulated CD32
input. Physical USB transport remains unverified.

Examples
--------

- aga-check checks the fullscreen AGA driver.
- gamepad-probe reports lowlevel and USB controller states.
- cd-player lists CD tracks. Add a track number for a short preview.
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

Try CD Audio
------------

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
