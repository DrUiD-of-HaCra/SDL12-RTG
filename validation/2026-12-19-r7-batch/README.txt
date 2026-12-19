r7 indexed blits and window updates, 19 December 2026
=====================================================

This follows the earlier 2026-12-19-r7-dev tests. All clients target
68020 + FPU with AmigaDev GCC 16, -O2 and -mcrt=nix20. The machine is
WinUAE on Windows with cpu_speed=max, Workbench 3.1, Picasso96 and a
32-bit screen (CGX format 12). See timings.csv for CPU, FPU and JIT
cache size in KiB. Times depend on host load.

Checking the pixels
-------------------

After build.ps1 and build.ps1 -Shared, run these PowerShell scripts.

    .\tests\prepare-baseline.ps1
    .\tests\build-tests.ps1 -Shared
    .\tests\run-tests.ps1 -Shared

The main suite runs on the 68060 profile with JIT. Each of the four
profiles also runs rtg-blit and window-updates, both static and shared.
Both clients use the public API. The resident library and the import
archive come from the same local build. See binaries.sha256.

- rtg-blit checks 257x257 indexed conversions with tightly packed rows
  and with padding on just one side. It checks every destination pixel,
  row padding and the words before and after the output.
- window-updates reads 319x200 pixels from the window RPort after five
  updates at 8 bpp and three each at 16 and 32 bpp. This gives 701800
  pixel checks per client per profile. An extra blit to RGB565 forces
  remapping before repeating a sparse update with a physical palette.
- update-tiles runs for four seconds per client on the JIT profile.

Standalone timings
------------------

Run window-updates and rtg-blit with --bench in AmigaShell using
Stack 1048576. The same test sources are linked against the unpacked
static r6 library, static r7 and shared r7 in that order. The r6
clients are only used for timing. Each case warms the mapping before
timing at least 400 ms. Each has one sample per profile and binary.

The window client submits a 320x200 indexed image to SDL_UpdateRects.
It checks the full frame by reading the RPort outside the timed loop.
The cases are a full frame, a 32x16 rectangle, a strip of sixteen
16x16 tiles, a grid of 64 adjacent 8x8 tiles and a sparse grid with
three-pixel gaps. Each of the last three updates covers 4096 pixels.

The blit client times indexed-ram (SDL_BlitSurface to RGBX in RAM),
indexed-update (SDL_UpdateRect including presentation), key-half and
opacity-77. The last two are controls for host timing variability.

Paired timings
--------------

A separate local benchmark compares implementations in a single
process. It uses the window-updates --bench pattern and the static
r7 runtime throughout. Each pass selects the matching SDL_UpdateRects
and 8-to-32-bit Blit1to4 implementation after warming the mapping.

- r6-code uses both functions from r6.
- early-r7-code uses the first r7 tile merging code with the r6 blit.
- r7-code uses the local r7 library for both operations.

The three versions share one window, palette, pixel buffer and timer.
Each case runs four passes of at least 250 ms per version, reversing
order on alternate passes. MEASUREMENTS.txt reports medians of the
four per-call times, calculated as 1000 * ms / frames in microseconds.
Only the standalone tests load independently built clients. Neither
method times game logic or drawing the source image. There are no
physical Amiga results.
