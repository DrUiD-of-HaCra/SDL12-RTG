SDL12-RTG r6 development checks, 17 December 2026
=================================================

Run on the private Amiga SDL FORK TEST Workbench 3.1 volume with
Picasso96 and cpu_speed=max. AmigaDev GCC 16 built the executables
for 68020 + FPU with -O2 -mhard-float -mcrt=nix20. The emulated CPU
changes between runs. The binaries stay the same. These are elapsed
times under WinUAE. Physical Amiga performance remains unmeasured.

Correctness
-----------

- Rebuild the static and shared targets and run tests/prepare-baseline.ps1,
  tests/build-tests.ps1 -Shared and tests/run-tests.ps1 -Shared. The main
  regression compares the fork against rtg-baseline, with 68060 emulation
  and a 16384 KiB JIT cache. See results.txt for the recorded checks.
- tests/rtg-blit.c runs through both library interfaces. Each client
  checks 393216 pixels across XRGB, RGBX, ARGB and RGBA sources, with
  coverage of all 256 opacity values, colour keys and cached blit maps.
- The indexed cases use 40-byte source rows, 154-byte destination rows,
  offsets and widths 1 to 35. They compare the entire destination buffer
  including guards. The same test linked against the r5 ZIP fails at
  width 1 in both keyed and unkeyed modes. This failure is intentional
  in the r5 control log.
- The static client also ran on 68020 + 68882 with the C fallback forced
  in SDL_blit_1.c. The modified blitters compiled for 68030, 68040 and
  68060 as a separate build check.
- Link validation/2026-12-16-r5/presentation.c once per library and pass
  the bit depth and fullscreen flag as arguments. The program reads
  320x256 pixels from the window RPort after SDL_Flip and again after
  SDL_UpdateRect. Both builds of the
  blit-modes example ran separately.

Comparing r5 with r6
--------------------

timings.csv contains individual static runs. The 68060 order is r5, r6,
r6, r5 (a1, b1, b2, a2) both with and without JIT. Each other profile
runs r5 then r6 once. Each operation has a warmup and at least 400 ms
of timed work. The 68020 profile uses a 68882. Other profiles use the
matching FPU. binaries.sha256 lists the measured binaries relative to
the repository root.

1. Link tests/sdl-tests.c with each libSDL.a. Run with --bench and a
   CSV filename for nine 640x480 RAM tests. All nine pixel checksums
   must match tests/results/comparison.json in every run.
2. Link tests/rtg-blit.c with each libSDL.a. Run with --bench on a
   32-bit Workbench. These four timings use 320x200 surfaces and have
   no checksum column value. The separate default run checks pixels.
   indexed-ram expands a palette into RGBX in RAM. indexed-update
   measures a full indexed SDL_UpdateRect call including presentation.
   key-half skips alternating pixels. opacity-77 blends XRGB into RGBX
   with surface alpha 77.

The two check programs use the same source versions for each pair of
libraries. The test boot volume uses the current SDL12RTG.library 1.7
for the shared correctness checks. No system SDK installation is needed.
