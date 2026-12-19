r7 development tests, 19 December 2026
======================================

WinUAE, cpu_speed=max, Picasso96, 32-bit Workbench. All clients target
68020 + FPU with AmigaDev GCC 16, -O2 and -mcrt=nix20. The emulated CPU
changes. These host timings do not predict frame rates on physical Amigas.

Correctness
-----------

Run tests/prepare-baseline.ps1, tests/build-tests.ps1 -Shared and
tests/run-tests.ps1 -Shared after building the two libraries. The suite
uses a 68060 profile with a 16384 KiB JIT cache. It verifies all nine
baseline pixel checksums and checks that 200 adjacent tiles covering
a 320x200 indexed screen require exactly one full palette expansion.

tests/window-updates.c is also run separately on each CPU profile,
static and shared. Each client reads the RPort after three lists of
updates on 319x200 windows at 8, 16 and 32 bpp. That is 574200 pixels
per client per profile. Source pixels outside the requested rectangles
change too, so any accidental writes across gaps show up on readback.
The checks cover the physical palette, row padding, consecutive rows,
an unmerged prefix, a buffer flush, empty rectangles, overlaps, reversed
order and clipping. The client also checks that the original list is
intact. Use the r7 build for these checks. Earlier versions did not
clip invalid rectangles before the low-level shadow blit.

Timing
------

Link tests/window-updates.c separately with the extracted static r6
library and the local static r7 build. Run both with --bench. Run r7
with --lut to measure direct WriteLUTPixelArray calls with a prebuilt
colour table. Each client uses a 320x200 indexed window and hides the
cursor. A readback verifies the full-frame colour pattern outside the
timed interval. The benchmarks exclude drawing the source image.
They include any conversion and submission needed by each method.

- frame updates the entire window.
- small updates one 32x16 rectangle.
- strip updates sixteen adjacent 16x16 tiles in a row.
- grid updates 64 adjacent 8x8 tiles covering one 64x64 square.
- sparse updates 64 8x8 tiles separated by three pixels.

timings.csv records at least 400 ms after warmup per case. The order
column gives the application launch order within each session.
The 68020 and 68040 profiles have one run per method. The 68060 has
two runs per method, two extra SDL runs per version in reverse order
and four more per version with JIT in the control session. The table
in MEASUREMENTS.txt uses arithmetic means of these per-run times.
The LUT timings are for comparison only. SDL retains its r6 cached
true-colour window surface for refresh and palette handling.

The control runs only use the binaries in binaries.sha256. A separate
experiment bypassing single-rectangle bounds checks was excluded.
One launch of that experimental binary timed out. A fresh six-launch
session completed successfully. Bypassing clipping showed no consistent
advantage, so the development build keeps the single-rectangle check.
