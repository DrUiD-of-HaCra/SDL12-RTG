SDL 1.2 shared for AGA and RTG (1.2.15-shared-r13)

SDL12RTG.library 1.14, GCC import archives, headers and source.
Both FPU and SoftFloat builds include 20 AmigaShell programs each.
PCM audio requires AHI. MiniGL needs RTG and compatible 3D drivers.

Installation
------------

Quit clients using SDL12RTG.library. From SDL12RTG-shared copy ONE
version to LIBS: and restart if the old library remains resident.

With FPU
  Copy Libs/SDL12RTG.library LIBS:

Without FPU
  Copy Soft/Libs/SDL12RTG.library LIBS:

Both files report 1.14. Check the source drawer when installing.
  Version LIBS:SDL12RTG.library FILE

Use the standard GCC stack ABI and the matching import archive.
  m68k-amigaos-gcc -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/tests/aga.c SDK/lib/libSDL12RTG.a -lm -o aga-check
  m68k-amigaos-gcc -mcpu=68020 -msoft-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/tests/aga.c Soft/lib/libSDL12RTG.a -lm -o aga-check

Rebuild from SDK with .\build.ps1 -Shared -DevRoot C:\Ami\dev.
Add -SoftFloat for the Soft variant.
Build tools include AmigaDev GCC 16 and vasmm68k_mot.

Development blog
https://druid-of-hacra.github.io/devlog/sdl12-rtg-r13/

Changes in r13
--------------

- AGA supports 8-bit fullscreen video on AmigaOS 3.1 or later.
- SDL checks for RTG modes before selecting CyberGraphX.
- Full AGA frames use Mikael Kalms' chunky-to-planar converter.
- Partial and obscured updates use graphics.library.
- SDL_AMIGA_C2P lets you force system conversion.
- The Soft drawer supports 68020 and later CPUs without an FPU.
- UniPad and xbox360w expose two sticks, two triggers and a D-pad.
- SDL detects up to four game controllers including CD32 and HID.
- SDL_AMIGA_JOYSTICK offers a CD32 layout for older games.
- input-check displays extended controller inputs.
- aga-check tests the palette, screen updates and overlapping windows.
- gamepad-probe reports controller states in AmigaShell.
- SDL12RTG.library 1.14 retains the r12 vector table.

Choosing a build
----------------

Use the top-level files on a 68020 or later with an FPU. Use the Soft
drawer on a CPU without an FPU or when unsure. Match the application's
floating-point options to its SDK. A Soft library cannot remove FPU
instructions already present in an application or another library.

Try AGA
-------

  Stack 1048576
  Set SDL_VIDEODRIVER AGA
  Soft/Examples/aga-check
  Unset SDL_VIDEODRIVER

On a machine with RTG modes SDL chooses RTG first. The AGA driver
opens a private 8-plane screen. Request SDL_FULLSCREEN at 8 bpp and
set the palette with SDL_SetColors. Windowed video, MiniGL and hardware
page flipping require RTG. Most of the windowed examples need RTG.

Kalms handles full, unobscured frames with a width divisible by 32,
a zero origin and packed rows. Each plane can have its own address.
Set SDL_AMIGA_C2P system before startup to use graphics.library for
all updates. Unset SDL_AMIGA_C2P restores the default next time.

On the WinUAE 68030/50 profile, SDL_Flip at 320x200 took 19.06 ms
with Kalms and 69.27 ms before integration. This measures presentation
only. WinUAE 6.0.2 did not reproduce clock scaling for 68040 or 68060.
Physical board results are still needed.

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
