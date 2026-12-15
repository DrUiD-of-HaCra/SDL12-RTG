SDL12-RTG 1.2.14-r4 and 1.2.14-shared-r4
=========================================

Release files
-------------

AmigaShell Zip and LhA created the archives on the private Workbench
3.1 test system. UnZip and LhA extracted them into empty directories.
All four commands and Version returned 0. Version identified the
resident as SDL12RTG.library 1.5.

- static-files.sha256 covers 771 extracted files.
- shared-files.sha256 covers 716 extracted files.
- release/r4-SHA256SUMS.txt covers the distributed archives, Aminet
  descriptions, resident library and release notes.

Both trees matched their staging copies byte for byte. The public
headers and shared/SDL12RTG.def matched the r3 tag. Rebuilding the
extracted sources with AmigaDev GCC 16, -O2, 68020 + FPU and -mcrt=nix20
reproduced the static archive, import archive, resident library and all
eight example executables for each build byte for byte.

Archive tests
-------------

WinUAE, 68060 + FPU, cpu_speed=max, 16384 KiB JIT, Picasso96. Tests
used the extracted headers and static or import archive. The resident
in LIBS: on the private DH0 matched the extracted LHA.

Joystick/ and CD32/ contain independent runs. In each, both the baseline
and fork completed. The fork passed 1910 cases and all nine RAM blit
checksums matched. The comparison timings describe this emulator only.

- The joystick clients saw a right/up diagonal of 32767,-32768.
  Fire gave mask 1. CD32 Blue plus Play gave mask 6. The test checks
  SDL state directly because WinUAE IPC returned 404 for delivered EVT
  commands. joystick-samples uses synthetic lowlevel.library words.
- grab-iconv covers pointer confinement, raw relative movement, clicks,
  changes in window focus, opening a new window and fullscreen.
- thread-timer covers joins, task signals, error text, timed waits,
  condition signalling, active timer removal and repeated shutdown.
- classic-api covers the display, gamma, keyboard, Workbench and loader.
- presentation.c reads the RTG output of SDL_Flip and SDL_UpdateRect
  at 320x256 for each combination of 8, 16 and 32 bits, window and
  fullscreen, static and shared. Each of the 12 runs per configuration
  checked 163840 pixels. All reported zero errors.
- clients.sha256 identifies the 14 native test executables per run.

Additional checks
-----------------

examples/status.csv records the AmigaShell return codes. All eight
examples in each extracted package exited successfully. Interactive
programs received Esc, with Space in input-check and cursor-warp and A
in workbench-window. These are launch and exit checks. Separate native
tests above check the framebuffer and SDL event values.

two-posts.c used the static r3 ZIP and both extracted r4 libraries.
Two workers waited up to 500 ms. Two SDL_SemPost calls ran without a
task switch. Each label has three logs in examples/. The r3 build gave
one timeout and one count left in all three trials. Both r4 builds
returned success twice with zero counts left in all six trials. The
probe records observations and exits 0 on a completed trial. Check the
log values to distinguish the results. gate.sha256 identifies the probes.

Scope
-----

No physical Amiga was tested. SDL_KillThread sends Ctrl+C and joins.
A worker that ignores the break may block its caller indefinitely.
Software gamma is experimental. Keep gamma at 1.0 in production games.
