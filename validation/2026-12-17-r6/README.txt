SDL12-RTG 1.2.14-r6 and 1.2.14-shared-r6
=========================================

The release archives were created and extracted by AmigaShell Zip,
UnZip and LhA on the private Workbench 3.1 volume. All four commands
returned 0. Version identified SDL12RTG.library 1.7. The release
checksums in release/r6-SHA256SUMS.txt are relative to release/.

- The ZIP contains 794 files and the LHA contains 739. The extracted
  trees matched the staging trees byte for byte. The two manifests
  use paths relative to the extraction directory.
- Both source trees rebuilt the distributed libraries, GCC import
  archive and all 24 example programs byte for byte.
- The public headers and shared/SDL12RTG.def match r5.
- The shipped libraries match the development benchmarks. See
  ../2026-12-17-r6-dev/ for the timings and binary hashes.

Regression tests
----------------

WinUAE, 68060 + FPU, cpu_speed=max, 16384 KiB JIT, Picasso96. GCC 16
built clients for 68020 + FPU with -O2 and -mcrt=nix20 using headers,
libraries and test sources from the extracted packages. The shared
client used the extracted resident in the test volume's LIBS: drawer.

- Joystick/ and CD32/ each hold a full run. Each comparison against
  rtg-baseline passed 1910 cases and matched all nine pixel checksums.
- Both library variants passed the rtg-blit checks for alpha blending
  and indexed blits with a padded pitch in each run.
- Each run tested presentation.c with 8-, 16- and 32-bit modes in a
  window and fullscreen, static and shared. The program read 163840
  pixels per case from the RPort after SDL_Flip and SDL_UpdateRect.
  All twelve cases per run had zero mismatches.
- Both controller configurations exercised the native input path.
  See the mode directories for the AHI, worker, API and module checks.
- All twelve examples from each archive ran in AmigaShell. The return
  codes in examples/status.csv confirm that each program exited normally.
  These checks do not measure speaker output.

The Roller observation in the release notes is qualitative. No game
frame time was used to calculate the benchmark results.
