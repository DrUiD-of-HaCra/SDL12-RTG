## SDL12-RTG for classic AmigaOS

Build and run the [sixteen AmigaShell examples](examples/README.md) to try fullscreen page flipping, YUV playback, partial window updates, sprite blending, AHI audio, game controllers, relative mouse motion, threads, timers and Workbench integration.

Open [SDL12-RTG.code-workspace](SDL12-RTG.code-workspace) in VS Code, or open this repository as a project in your coding agent. The workspace includes build tasks for the static and shared libraries and a native WinUAE test task. The [project instructions](AGENTS.md) cover the toolchain, emulator, ABI, test evidence and current work. See the [static](release/1.2.15-r15/README.txt) and [shared](release/1.2.15-shared-r15/README.txt) installation instructions.

[Development blog](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r15/) · [Static r15](https://github.com/DrUiD-of-HaCra/SDL12-RTG/releases/tag/1.2.15-r15) · [Shared r15](https://github.com/DrUiD-of-HaCra/SDL12-RTG/releases/tag/1.2.15-shared-r15)

### SDL 1.2.15-RTG r15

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

See the [CPU, AMMX and AGA tests](validation/2026-12-29-r15-variants/README.md). Install one selected resident as `LIBS:SDL12RTG.library`.

### SDL 1.2.15-RTG r14

- [AGA fullscreen](docs/Classic-68k.md) supports `SDL_DOUBLEBUF` with two chunky buffers and two Intuition screen bitmaps. Check the returned flag and refresh the pixels pointer after each successful flip.
- SDL can draw the next chunky frame while Intuition displays the previous one. See [Snake and Gravity on WinUAE](validation/2026-12-26-r14/README.txt).
- [Kalms C2P](docs/C2P.md) now updates partial rectangles on compatible visible screens and preserves pixels outside each rectangle.
- Set `SDL_AMIGA_C2P` to `bm_040` to try the 040/060 converter. The default stays compatible with the 68020.
- Packed software blits can copy consecutive rows in one call.
- RGB565 to BGRX conversion uses two lookup tables. See the [RTG tests](validation/2026-12-26-games-rtg/README.md).
- An optional `-AMMX` source build targets AC68080. The standard downloads use generic 68k code. Physical board tests are pending.
- SDL12RTG.library 1.15 keeps the r13 vectors and GCC stack ABI.

### SDL 1.2.15-RTG r13

- [AGA](docs/Classic-68k.md) supports 8-bit fullscreen video on AmigaOS 3.1 or later. Available RTG modes still take priority.
- The [Kalms converter](docs/C2P.md) handles compatible full frames. Partial updates and covered windows use graphics.library.
- The optional `Soft` build supports 68020 and later CPUs without an FPU. Both downloads retain the FPU build.
- SDL12RTG.library 1.14 retains the r12 vector table.
- The [AGA timings](validation/2026-12-26-c2p/README.md) cover seven display sizes. WinUAE did not reproduce frequency scaling for 68040 or 68060.

- [UniPad and xbox360w](docs/SDL12-gamepads.md) expose both sticks, two triggers, a D-pad hat and individual buttons through the SDL 1.2 joystick API on AmigaOS 3.1 and later.
- SDL detects up to four controllers, including digital joysticks, CD32 pads and analogue HID ports through lowlevel.library. USB is optional.
- Set `SDL_AMIGA_JOYSTICK` to `cd32` in AmigaShell for games that expect digital directions on the first two axes. The [input-check example](examples/input-check.c) displays the extended controls.

### SDL 1.2.15-RTG r12

**My next project is SDL 2.0 for the Amiga!**

- [cd-player](examples/cd-player.c) lists tracks and previews five seconds of an audio track.
- SDL12RTG.library 1.13 keeps the r11 vector table.
- The [WinUAE tests](validation/2026-12-23-r12/README.txt) cover empty, audio and mixed discs.
- [CD Audio](docs/CD-Audio.md) supports one configurable MMC drive through HD_SCSICMD.
- The [public API audit](docs/SDL-API-audit.md) covers the static and shared builds.

### SDL 1.2.15-RTG r11

- The headers and SDL_Linked_Version now report 1.2.15. SDL12RTG.library 1.12 retains the r10 vector table and stack ABI.
- SDL_BlitSurface uses an overlap-safe copy in both directions on the same software surface.
- The joystick event handlers reject invalid control indices before writing state. Opening a joystick reports allocation failures.
- A queued SDL_VIDEORESIZE follows the last requested size even when it returns to the current dimensions. The mouse range follows that size.
- SDL initializes timers before video and audio and shuts them down after those subsystems.
- SDL_DisplayFormatAlpha preserves BGRA channel order on BGRX displays.
- The 68k byte swaps select the classic GCC instruction path and preserve the portable fallback.
- SDL_GetWMInfo returns 1 for a usable window, 0 when unavailable and -1 for a missing or incompatible version. Initialize info.version with SDL_VERSION and check for exactly 1 before using the handle.
- The [migration probe](tests/migration.c) runs in the standard suite. See the [upstream comparison](docs/SDL-1.2.15-audit.md) and [WinUAE validation](validation/2026-12-21-r11/README.txt).

### Changes in r10

- The Amiga driver supports SDL_OPENGLBLIT with a 32-bit RGBA software surface, clipped updates and explicit SDL_GL_SwapBuffers presentation.
- MiniGL now exposes 46 GL functions, including matrix transforms, indexed drawing and texture updates. Shared clients need SDL12RTG.library 1.11 for the new entry points. The resident vector table is unchanged.
- The [textured cube](tests/minigl-cube.c) runs interactively or measures 180 frames with the `bench` argument. See the [SDK guide](docs/MiniGL-SDK.md) and [WinUAE results](validation/2026-12-21-r10/README.txt).
- The [SDL 1.2.15 comparison](docs/SDL-1.2.15-audit.md) lists the remaining differences from upstream. In r10 SDL reported 1.2.14.

### Changes in r9

- The CGX driver opens MiniGL on demand for SDL_OPENGL. The same executable can use software video without any 3D libraries.
- SDL_GL_GetProcAddress exposes 31 OpenGL functions with the client stack ABI. The optional libGL.a caches those addresses after SDL_MiniGL_Bind().
- SDL12RTG.library 1.10 adds the backend without changing the existing vector table.
- The [MiniGL example](tests/minigl.c) tests a textured scene, depth, alpha and input in a native SDL window. See the [build instructions](release/1.2.15-r12/README.txt).
- The [RGB test](tests/minigl-swap.c) shows one frame of presentation latency with QuarkTex NG 1.2 beta 2. See the [release checks](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.14-r9/validation/2026-12-21-r9).

### Changes in r8

- SDL_strupr and SDL_strlwr use SDL's in-place conversions on classic AmigaOS.
- SDL_uitoa, SDL_ltoa, SDL_ultoa, SDL_lltoa and SDL_ulltoa work with the bundled runtime, including signed minima and bases 2 through 36.
- SDL12RTG.library 1.9 appends six vectors. SDL_uitoa uses SDL_ultoa. Install the matching resident library before using these functions in a shared client.
- SDL_WM_ToggleFullScreen preserves software surfaces and their pixels when the window and private screen use matching true-colour RTG formats. It returns zero for locked or hardware surfaces and incompatible modes. Clients should reacquire the native window pointer after a successful switch.
- SDL_GetVideoInfo reports total VRAM in KiB for the active Picasso96 board when available. Zero means unknown.
- The CGX driver reports hardware blits for supported bitmap formats and no longer advertises accelerated software-to-hardware blits.
- Offscreen hardware surfaces follow the SDL backing bitmap's pixel format. This fixes incorrect sprite colours on RGB16PC displays.
- Matching RGB565 hardware bitmaps can use accelerated opaque blits on a byte-swapped display.
- The [surface benchmark](tests/surface-bench.md) verifies displayed pixels and compares drawing, full flips and partial updates. [WinUAE comparisons](validation/2026-12-19-r8-surfaces/comparison.csv) show the largest consistent sprite gains at 32 bpp.
- [rtg-modes](tests/rtg-modes.c) checks window switching, mouse grab, hardware fills, locks, accelerated blits and the flags returned for SDL_DOUBLEBUF.
- SDL_Flip can exchange two Intuition screen bitmaps on exact-size 8-bit LUT8 and 32-bit BGRA32 fullscreen displays. Check SDL_DOUBLEBUF in the returned flags. Windows and RGB16PC displays keep the single-buffer path.
- Hardware fills on indexed surfaces respect the last pixel of the requested rectangle.
- Recreating a fullscreen surface releases its previous screen buffers and clears stale hardware palette flags.
- [hw-sprites](examples/hw-sprites.c) redraws 32 opaque sprites and prints the actual acceleration and page-flip flags.
- [page-flip](tests/page-flip.c) checks the active bitmap, preserved back page, locked flips and mode changes. [Presentation timings](validation/2026-12-19-r8-pages/timings.csv) separate the cost of copying a complete frame from the cost of presenting it.
- Software YUV overlays respect RGB24 byte order and row padding on 68k.
- Doubled packed YUV overlays keep the correct row spacing inside a larger surface.
- Indexed YUV displays use a greyscale palette and the luma channel for both planar and packed formats.
- [yuv](tests/yuv.c) checks five overlay formats at four pixel depths by reading the displayed pixels.
- [yuv-play](examples/yuv-play.c) plays raw I420 frames or generates a moving test pattern.
- SDL_SoftStretch samples source pixels directly, reuses repeated rows in RAM and has fast paths for identical and doubled widths.
- [stretch](tests/stretch.c) checks offsets, padding, guards and sampling. [WinUAE measurements](validation/2026-12-19-r8-dev/timings.csv) compare scaling in RAM against r7.

### Changes in r7

- SDL_UpdateRects combines consecutive software window updates that cover a single horizontal or vertical strip. It can combine complete tile rows before expanding an indexed palette and uploading pixels to RTG.
- The same path clips updates to the client area and skips empty rectangles. Gaps between tiles retain their previous pixels.
- Indexed window updates can reuse one 8-to-32-bit colour mapping across separated rectangles. SDL falls back to normal blitting when the mapping changes.
- Indexed blits to 32-bit surfaces process tightly packed rows as one block. The 68k loop handles 32 pixels at a time.
- [rtg-blit](tests/rtg-blit.c) checks conversions larger than 65535 pixels with tightly packed rows and with padding on just one surface.
- [update-tiles](examples/update-tiles.c) sends just the changed tiles in one call per frame.
- [window-updates](tests/window-updates.c) checks the displayed pixels and compares SDL with direct CGX palette transfers on a 32-bit RTG Workbench.
- [WinUAE measurements](MEASUREMENTS.txt) show the largest gain for adjacent tiles. [Individual timings](validation/2026-12-19-r7-batch/timings.csv) include slower results for separated tiles on the 68060.
- The shared library is at revision 1.8. The public headers and vectors are unchanged.

### Changes in r6

- The 68k RGBX blitter calculates red and blue together for per-pixel and surface alpha.
- Surface alpha 128 uses a rounded average, including on sprites with a colour key.
- Indexed blits to 32-bit surfaces now preserve row padding when the pitch is not divisible by four, with or without a colour key.
- The 68020 and later palette lookup loop expands eight indices at a time.
- [blit-modes](examples/blit-modes.c) shows three ways to draw a sprite over an indexed background.
- [rtg-blit](tests/rtg-blit.c) checks alpha rounding and padded rows in both library variants. Its optional `--bench` mode times RAM blits and window updates separately.
- [WinUAE measurements](MEASUREMENTS.txt) compare the [individual runs](validation/2026-12-17-r6-dev/timings.csv) against r5. Indexed updates took less time with JIT off. With JIT on, their average time rose slightly.
- The shared library is at revision 1.7. Public headers and vectors are unchanged.

### Changes in r5

- A private Exec signal reports the AHI worker's startup result to SDL_OpenAudio. The caller can read the failure with SDL_GetError and retry.
- The AHI worker releases partially allocated buffers and requests when opening fails.
- A second SDL_OpenAudio call reports an error while the first device remains open.
- SDL_PauseAudio waits for an active callback to finish before pausing playback.
- Paused buffers contain native silence.
- Unsigned 16-bit callbacks start with the correct midpoint in either byte order.
- SDL_CloseAudio wakes the worker and collects each outstanding request once.
- The fixed shutdown delay is gone.
- [audio-tone](examples/audio-tone.c) generates a 440 Hz tone.
- [audio-wav](examples/audio-wav.c) plays a PCM WAV file.
- [audio-mixer](examples/audio-mixer.c) mixes two voices and changes the volume under SDL_LockAudio.
- The shared library is at revision 1.6. Public headers and vectors are unchanged.

### Changes in r4

- Digital joysticks now report the full SDL axis range from -32768 to 32767.
- SDL checks both ports through lowlevel.library V40 and skips detected mice.
  An idle, unidentified device on port 2 stays available as a two-button
  joystick. A second stick on port 1 must be recognized at initialization.
- Opening a joystick no longer waits for 20 ticks.
- CD32 pads report seven independent buttons, including simultaneous Blue
  and Play. Button indices 0 to 6 are Red, Blue, Play, Yellow, Green, Forward
  and Reverse.
- Quitting the joystick subsystem releases any handles still open.
- CGX mode selection skips empty results and releases the mode list after use.
- With input grabbed and the cursor hidden, mouse motion continues at the
  window edge. Both SDL_MOUSEMOTION and SDL_GetRelativeMouseState receive
  the movement. Visible grabs still confine the native pointer.
- Thread startup and join use private Exec signals. The task that calls
  SDL_WaitThread can differ from the task that created the worker.
- SDL_GetError keeps its returned text separate for each SDL thread.
- Recursive mutexes use Exec signal semaphores and check ownership on unlock.
- Consecutive SDL_SemPost calls wake distinct waiters in queue order.
- Condition waits release and reacquire the caller's mutex, including on
  timeout. A broadcast wakes the tasks already waiting on that condition.
- Timers use a dedicated worker and keep running when the video event
  thread shuts down. SDL_Quit releases the clock for the next SDL_Init.
- Timer callbacks now respect the rounded 10 ms interval. Changes to other
  timers during a callback no longer discard its returned interval.
- The [input-check example](examples/input-check.c) demonstrates the mouse
  and game controllers.
- The [worker-timer example](examples/worker-timer.c) uses a timer to wake
  a worker and retrieves its result with SDL_WaitThread.
- The [condition example](examples/condition.c) demonstrates how to wake
  one worker or all waiting workers and check progress with a timeout.
- The shared build is SDL12RTG.library 1.5 with unchanged vectors.

**AmigaOS thread shutdown.** SDL_KillThread sends a Ctrl+C break and waits
for the worker to return. A worker that ignores the break can block the
caller indefinitely. Prefer an explicit stop request, wake any sleeping
worker and join it with SDL_WaitThread before releasing shared data.
SDL_RemoveTimer cancels future calls. A callback already in progress may
still be using its parameter, so keep that data alive until it returns.

### Changes in r3

Tests with applications and games revealed several display issues.
This release fixes them in SDL.

- Correct 32-bit colours. SDL now reports the channel order used by the
  Picasso96 bitmap, so applications using SDL_MapRGB or the surface
  masks display red and blue correctly on a BGRA Workbench.
- Faster 32-bit updates. At the default gamma, full frames, partial
  updates and window repaints avoid an extra red/blue conversion.
- Faster 8-bit and 16-bit presentation on a 32-bit Workbench. When SDL
  converts a software surface for display, SDL_Flip now converts each
  frame once. This saves a second pass over every pixel.
- Faster 16-bit windows. A dedicated RGB565 to BGRX conversion reduces
  CPU work and preserves all 65,536 colours.
- Faster 16-bit fullscreen transfers. On RGB16PC screens, Picasso96
  handles byte order while transferring RGB565 software surfaces.

Both library builds passed 320x256 display tests in 8, 16 and 32 bits
per pixel, in windows and fullscreen. All pixels matched after SDL_Flip
and SDL_UpdateRect on an emulated 68060 with JIT disabled.

**Performance warning for r2.** True-color software gamma is experimental. Keep gamma at 1.0 in production games. A custom ramp adds CPU work to every screen update, even when set only once. [Release notes and measured cost](release/r2-notes.txt)

Disclaimer
==========

The Simple DirectMedia Layer (SDL for short) is a cross-platfrom library
designed to make it easy to write multi-media software, such as games and
emulators.

The Simple DirectMedia Layer library source code is available from:
http://www.libsdl.org/

This library is distributed under the terms of the GNU LGPL license:
http://www.gnu.org/copyleft/lesser.html


Introduction
------------

This is one of the ports of SDL to the AmigaOS3/68k platform. I cannot
comment much on the origins of the code contributions to this port. I've
kept the files I got into my hands, along with the various existing Makefiles.

The main purpose of this branch (based on SDL 1.2.14, AFAIK) was to provide 
some bugfixes and performance improvements. Towards the latter point, most of
the blitting functions have been rewritten in 68k ASM. Also, some of the routines
can switch to AMMX usage (where applicable). 

This SDL version should work on all Amigas with RTG (Picasso96 or CyberGraphX).


Building
--------

Several Makefiles for different targets are present in this codebase. The one
I was using for the AMMX enabled builds is "Makefile". The compilers I've 
successfully used were gcc2.95 and gcc6.3.1b (20171120).

The static libSDL.a can be built by

    make CPU=68040 PREFX=/path/to/amiga-gcc/root

If no PREFX is defined during make, the default will be /opt/m68k-amigaos. Change the prefix path
as necessary. Compiler, Assembler and Linker binary names might need adjusting, too.
Please also have a look at VFLAGS. The old cross-compile toolchain I had was putting
the AmigaOS includes into "os-include". The recently released GCC6 toolchain by Bebbo
refers to "sys-include" instead.

My regular AMMX build is for libnix. If ixemul or clib2 is desired, then please refer to 
the other Makefiles to mix up an appropriate environment.


Usage
-----

When compiling SDL programs, I usually set the following flags to gcc: 

    -noixemul -O3 -fomit-frame-pointer -m68020-60 -mhard-float 

-mhard-float should only be used for binaries compiled for systems that has an FPU installed. For FPU-less setups use -msoft-float

The Linker commands should include -noixemul and -lSDL
