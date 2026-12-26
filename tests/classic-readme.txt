SDL12-RTG 1.2.15 classic 68k test kit
======================================

This is a local development build. Use a copy of your test system.
The static probes run directly from the extracted directory.
They do not require installation of SDL12RTG.library.

Select Soft for 68020 or newer without an FPU, including unknown boards.
Select FPU for a 68020 or newer with a working FPU.
Both use ordinary 68k instructions without AMMX.

PiStorm / Emu68 and Vampire / ApolloOS with RTG
----------------------------------------------
Use a 32-bit RTG Workbench with CGX or Picasso96. In AmigaShell,
change to the FPU or Soft drawer and run the following commands.

  Stack 1048576
  Set SDL_VIDEODRIVER CGX
  accelerator-static >RAM:board.log
  window-updates-static >RAM:pixels.log
  window-updates-static --bench >RAM:updates.log
  Unset SDL_VIDEODRIVER

The board probe reports Exec AttnFlags, pixel masks, pitch, RTG format,
frame counts and elapsed milliseconds. Divide ms by frames for ms per
operation. The three loops time a RAM copy, SDL_Flip submission and a
copy followed by SDL_Flip. They exclude game logic and display scanout.
The update probe checks the visible image including clipped rectangles.
For an explicit no-FPU check use accelerator-static --no-fpu in Soft.

Optional probes
  rtg-modes-static >RAM:modes.log
  ahi-static >RAM:audio.log

The modes probe also needs 32-bit fullscreen modes, hardware surfaces
and hardware blits. The audio probe checks silent AHI callbacks.
Record the board, firmware or core version, OS, CPU, FPU, monitor mode
and RTG driver with the logs. Copy logs from RAM before restarting.

AGA
---
Use AmigaOS 3.1 with AGA and graphics.library V40 or newer.
In the appropriate drawer run

  Stack 1048576
  Set SDL_VIDEODRIVER AGA
  aga-static >RAM:aga.log
  Unset SDL_VIDEODRIVER

Full frames on an unobstructed AGA screen use Mikael Kalms' public
domain bitmap converter with a width divisible by 32 and packed rows.
Use Set SDL_AMIGA_C2P system before starting a program to force system
conversion. Unset SDL_AMIGA_C2P restores the default on next launch.

The test opens private 8-plane screens. It checks palette and pixel
readback, overlapping windows, mode changes and shutdown. AGA currently
uses software surfaces and requires SDL_FULLSCREEN. No MiniGL,
windowed mode or hardware page flipping is provided by this driver.

Shared clients
--------------
To test the -shared programs, use only the matching SDL12RTG.library
from the same drawer on a private test volume. Quit other SDL clients
and ensure LIBS: resolves to that file after reboot. Both variants use
the same library name. Keep the matching libSDL12RTG.a import archive.

Source and build
----------------
See Source/COPYING and Source/CREDITS. Build with AmigaDev GCC 16,
vasmm68k_mot, GNU Make and Git for Windows from the Source drawer.

  Build.cmd
  Build.cmd -Shared
  Build.cmd -SoftFloat
  Build.cmd -SoftFloat -Shared

Compile the supplied C probes with m68k-amigaos-gcc -O2 -std=gnu99
-mcpu=68020 -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude -Iinclude/SDL
and either -msoft-float (Soft) or -mhard-float (FPU). Link the source
file followed by the matching libSDL.a or libSDL12RTG.a and -lm.
The included sources and binaries are for testing this revision.
