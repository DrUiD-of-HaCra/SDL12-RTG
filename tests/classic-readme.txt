SDL12-RTG 1.2.15 classic 68k test kit
======================================

This is a local development build. Use a copy of your test system.
The static probes run directly from the extracted directory.
They do not require installation of SDL12RTG.library.

Select Soft for 68020 or newer without an FPU, including unknown boards.
Select FPU for a 68020 or newer with a working FPU.
The top-level Soft and FPU drawers use ordinary 68k instructions.
For PiStorm, use those versions. No Emu68 extension is required.

Optional Vampire AMMX build
---------------------------
The Accelerators ZIP also includes AMMX/Soft and AMMX/FPU. Use those
only on AC68080 systems with AMMX. Start with the top-level version
and repeat the same test from the matching AMMX drawer. Keep the two
shared libraries separate. The static probes require no installation.

  Stack 1048576
  Set SDL_VIDEODRIVER CGX
  accelerator-static >RAM:standard.log
  Unset SDL_VIDEODRIVER

Repeat in the matching AMMX drawer and save to RAM:ammx.log. Report
the core version and AttnFlags. The AMMX build uses vector copies with
CPU flag bit 10 and eight-byte aligned spans of at least 128 bytes.
Rows with gaps can use an aligned middle section after a short scalar
prefix if both addresses have the same alignment. The RAM test supplies
aligned buffers. If attn080=0, the 68k fallback was used. The test
checks 14 copies including guarded boundaries, tails and misalignment.
Use the optional binaries only with a core that supports LOAD, STORE,
UNPACK1632, PACK3216, PAND, VPERM, PCMPEQW, BSEL, PAVGB, PSUBW, PMULL
and PADDW. Do not force bit 10 on a physical system.

Run the following command first in the standard drawer, then in the
corresponding AMMX drawer with a different output filename.

  pixels-static >RAM:pixels-standard.log

Check for PASS pixels. The test verifies all RGB565 colours, row padding,
unaligned buffers and clipped fills. It reports separate RAM times for
32-bit fills and RGB565 to BGRX conversion. Each result is the total
in milliseconds for 32 frames at 320x200 or 16 frames at 640x480.
Use the same clock, memory type and system load for both runs.
Repeat this procedure with the row blitter test.

  blits-static >RAM:blits-standard.log

Use a different output filename in the AMMX drawer. Expect 480 guarded
blits and PASS blits. The test measures four RAM operations per line at
320x200 and 640x480 with padded rows. Compare each hash between builds.
The labels pack565, swap, key, half, pixel and copy identify XRGB to
RGB565, XRGB to BGRX, colour key, surface alpha 128, per-pixel alpha
and row copies. No screen presentation is included in these times.
WinUAE measurements do not establish native AMMX performance.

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

Run aga-static again with each setting to compare presentation times.
Use separate logs and keep the same screen standard and CPU settings.

  Set SDL_VIDEODRIVER AGA
  Set SDL_AMIGA_C2P bm_040
  aga-static >RAM:aga040.log
  Set SDL_AMIGA_C2P system
  aga-static >RAM:agasys.log
  Unset SDL_AMIGA_C2P
  Unset SDL_VIDEODRIVER

The default converter is Mikael Kalms' public domain bitmap routine.
The optional bm_040 variant uses bounded prefetch on 68040/060. Earlier
CPUs keep the default. Divide ms by calls for each update measurement.
The page checks include filling, reading pixels and waiting for display.
Report CPU, clock, board, cache, Chip and Fast RAM, OS and PAL or NTSC.

The test opens private 8-plane screens. It checks palette and pixel
readback, partial updates, overlapping windows, mode changes, two
alternating pages and shutdown. It requires enough Chip RAM for the
two pages and enough RAM for two chunky buffers. AGA requires fullscreen.
MiniGL and windowed mode require RTG.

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

For the optional vector libraries add -AMMX to each build command.

Compile the supplied C probes with m68k-amigaos-gcc -O2 -std=gnu99
-mcpu=68020 -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude -Iinclude/SDL
and either -msoft-float (Soft) or -mhard-float (FPU). Link the source
file followed by the matching libSDL.a or libSDL12RTG.a and -lm.
The included sources and binaries are for testing this revision.
