SDL 1.2 shared library for RTG Amigas (1.2.14-shared-r4)

SDL12RTG.library 1.5, GCC import archive, source and eight examples.
Requires AmigaOS 3.x, a 68020 or later with FPU and CyberGraphX or
Picasso96. Joystick support needs lowlevel.library V40 (AmigaOS 3.1).

Installation
------------

Quit clients using the old library. From SDL12RTG-shared in AmigaShell
run the following commands. Restart the system if the old version is
still resident.

  Copy Libs/SDL12RTG.library LIBS:
  Version LIBS:SDL12RTG.library FILE
  Stack 1048576
  Examples/condition

Use SDL12RTG.library 1.5 with the supplied GCC nix20 import archive.
Build a client on the cross-compiler host from SDL12RTG-shared using
the default GCC stack calling convention.

  m68k-amigaos-gcc -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/examples/condition.c SDK/lib/libSDL12RTG.a -lm -o condition

Rebuild from the SDK drawer with .\build.ps1 -Shared -DevRoot C:\Ami\dev.

Examples
--------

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

Changes in r4
-------------

- Digital sticks now reach -32768 and 32767 on each axis. A diagonal
  gives full movement on both axes. Opposite directions cancel out.
- SDL checks both ports through lowlevel.library V40 and skips mice.
  Port 2 remains available when the device type is still unknown.
  A second stick on port 1 must be recognized at initialization.
- SDL_JoystickOpen no longer waits for 20 ticks.
- Digital sticks report two buttons. CD32 pads report seven, in order
  Red, Blue, Play, Yellow, Green, Forward and Reverse. Blue and Play
  can now be pressed together.
- Quitting the joystick subsystem releases open joystick handles.
- CGX mode selection skips empty results and releases each mode list.
- Grab input and hide the cursor for continuous relative mouse motion.
  SDL_MOUSEMOTION and SDL_GetRelativeMouseState keep reporting movement
  beyond the window edge. A visible grab still confines the pointer.
- Worker startup and join use private Exec signals. SDL_WaitThread can
  run in a different task from the one that created the worker.
- Each SDL thread has its own buffer for the text from SDL_GetError.
- Recursive mutexes use Exec signal semaphores and check ownership.
- Two consecutive SDL_SemPost calls can wake two different waiters.
- Condition variables queue waiting tasks. SDL_CondSignal wakes one
  and SDL_CondBroadcast wakes all. Timed waits use timer.device and
  reacquire the caller's mutex before returning.
- A dedicated timer worker keeps running when the video event thread
  shuts down. SDL_Quit releases the clock for the next SDL_Init.
- Timers respect the 10 ms rounding interval. Adding or removing another
  timer during a callback no longer discards the returned interval.
- The input-check example shows mouse motion and controller buttons.
- The worker-timer example wakes a worker on five timer ticks.
- The condition example signals one worker and broadcasts to two more.
- The shared library revision is 1.5. The public headers and library
  vectors are unchanged from r3.

Thread and timer lifetime
-------------------------

SDL_KillThread sends Ctrl+C and waits. A worker that ignores the break
can block the caller indefinitely. Ask workers to stop, wake them and
call SDL_WaitThread before freeing their data. SDL_RemoveTimer cancels
future calls. Keep callback data alive until any active call returns.

Experimental software gamma
----------------------------

Keep gamma at 1.0 in production games. A custom true-colour ramp makes
the CPU correct every updated pixel on every presentation, even when
the application sets the ramp only once. Use custom ramps for testing.
