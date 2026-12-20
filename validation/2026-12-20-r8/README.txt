SDL12-RTG 1.2.14-r8 and 1.2.14-shared-r8
=========================================

Release files, 20 December 2026
-------------------------------

- AmigaShell Zip, UnZip and LhA created and extracted the archives on
  the test Workbench 3.1 volume. All four commands returned 0. Version
  identified SDL12RTG.library 1.9. The files in release/r8-SHA256SUMS.txt
  are relative to release/.
- The ZIP contains 827 files and the LHA contains 772. The two
  manifests list the extracted files. Each file matched the staging
  copy byte for byte. The ZIP also passed a CRC check.
- GCC 16 rebuilt libSDL.a, SDL12RTG.library, libSDL12RTG.a and the
  fifteen example programs from each package. Each result matched
  the distributed binary byte for byte.
- The six new shared vectors follow the complete r7 vector table.
  The classic-api-shared executable from the r7 validation ran with
  the 1.9 resident from the LHA. See r7-client.log and r7-client.sha256.
  The latter matches ../2026-12-19-r7/Joystick/clients.sha256.

Tests of the extracted packages
-------------------------------

WinUAE, Amiga SDL FORK TEST, Workbench 3.1, 68060 + FPU, cpu_speed=max,
32 MiB Zorro III RTG, Picasso96. Both controller runs and the examples
used cachesize=0 (JIT off). The separate r7 client check used a 16 MiB
JIT cache. GCC 16 built the clients for 68020 + FPU with -O2 and
-mcrt=nix20. The test volume's LIBS: held the extracted 1.9 resident.

- The environment labels in both comparison.json files reflect the
  actual profile. The comparison script defaults to a fixed 16 MiB
  JIT label. Only this label was corrected after the runs.
- Joystick/ and CD32/ contain independent runs. In each, SDLTests-fork
  passed 1910 regression cases. All nine pixel checksums matched
  rtg-baseline. Both linkages exercised the native controller path.
- Each run tested presentation.c at 8, 16 and 32 bits, windowed and
  fullscreen, with both libraries. SDL_Flip and SDL_UpdateRect produced
  zero mismatches across 163840 pixels per case, twelve cases per run.
- Each page-flip client checked six sequences of nine flips, including
  screen recreation. It checked the screen RastPort against the
  viewport, visible pixels, old drawing pages and locked flip refusal.
  RGB16PC and the window returned single buffers.
- Both variants passed the RTG mode, hardware surface, window update,
  blit, stretch and YUV tests. The YUV client checked 20 overlays at
  each of four depths. See the same directories for AHI callbacks,
  string conversions, input, thread, timer and Workbench checks.
- All fifteen AmigaShell examples from each archive ran with a 2 MiB
  stack. hw-sprites also ran with --full and --double. Only --double
  returned double=1. Each yuv-play generated 100 frames. See
  examples/status.csv for all 34 exit codes and examples/ for output.
  These tests do not measure physical audio output.

Timing data
-----------

The static library, GCC import archive and both page-flip clients have
the hashes recorded in ../2026-12-19-r8-pages/results.txt. The resident
differs in the linker and version dates only. Replacing both dates in
memory with 19 December reproduced the previous hash.

The presentation timings in the post use the static 68020 + FPU
binary, WinUAE 68060 + FPU, 16 MiB JIT and RTG vsync off. The CSV
also includes a run without JIT. The two workloads time presentation
alone and a copy from an external buffer followed by presentation.
Neither includes game rendering or measures a physical RTG card.
