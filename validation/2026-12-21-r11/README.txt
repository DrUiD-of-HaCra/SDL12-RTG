SDL 1.2.15-RTG r11 release, 21-22 December 2026
======================================================

Release validation on WinUAE, AmigaOS 3.1 and Picasso96. No physical
hardware measurements. The base revision was r10 at 18fbf3bd.

Build and compatibility
-----------------------
- AmigaDev GCC 16, 68020 with FPU, -O2 -mhard-float -mcrt=nix20.
  Clean and incremental builds produced identical static, import,
  resident and GL libraries. All 15 examples built in both variants.
- build.sha256 identifies the local products. The MiniGL SDK ZIP passed
  CRC checks. Both SDL archives, libGL.a, SDL12RTG.library 1.12 and
  SDL_version.h in the ZIP matched the working build byte for byte.
- The shared definition file matched the r10 SDK byte for byte.
  The sets of defined global SDL_ names (nm types T, D, B and R)
  matched r10 in libSDL.a (352) and libSDL12RTG.a (210).
- client-r10.c used the released r10 headers and import library. It
  read 1.2.15 and obtained the native window with the 1.2.14 structure
  on both CPU profiles. The existing r10 cube also ran 180 frames
  on Wazp3D with glError=0. See probe-Warp/r10-cube.log.

CPU and RTG tests
-----------------
- cpu/ contains the final run of tests/run-tests.ps1 -Shared -CD32
  on 68060 with FPU and JIT disabled. The baseline from rtg-baseline
  and the fork passed 1910 cases and matched on all nine pixel sums.
  See comparison.json and the static and shared CD32 joystick logs.
- The migration clients tested a 320x200x32 BGRX window. Both obtained
  RGB (9,26,43) and (171,205,239) from RPort and observed ticks during
  AHI callbacks. The static client also tested internal joystick bounds
  and resize events. r10-before.log records the expected failure of an
  earlier, shorter probe on r10 before applying the fixes.
- probe-020/ and joystick-020/ used 68020 + 68882 without JIT. The
  migration tests and ordinary joystick input passed. probe-Warp/
  used 68060 with 16 MiB JIT and included a 68060 migration client.
- endian.cpp and the two disassemblies cover C++11 header compilation
  for 68020 and 68060. The portable branch also compiled with the
  ColdFire macro defined on 68020. No ColdFire execution was tested.

MiniGL and outstanding observations
-----------------------------------
- WinUAE 68060 with 16 MiB JIT, 320x200x16. The MiniGL SDK tests used
  the extracted ZIP. minigl-Warp/ (Wazp3D, MiniGL Classic 29.1) and
  minigl-Quark/ (QuarkTex NG 1.2 beta 2, MiniGL 30.0) completed the
  cycle runs, including input, overlays and cube tests.
- One earlier Wazp3D run stopped progressing at shared software mode
  after the static cycles. The test session was closed manually.
  See warp-interrupted.log. Two consecutive retries completed in
  warp-retry/ and minigl-Warp/. The cause remains unknown.
- The separate shared RGB swap test passed in minigl-Warp-swap/.
  minigl-Quark-swap/ still failed as in r10. The immediate readback
  returned the previous frame, one swap behind the expected colour.
- minigl-none/ and minigl-nodriver/ are negative tests. Explicit GL
  requests end in FAIL as expected. Software fallback in the same
  process and the no-blit checks passed.

Text logs use LF line endings with trailing whitespace removed.
Binary hashes refer to the original build products.

Release packages, 22 December
-----------------------------
Native Zip and LhA created both archives in the isolated SDL machine.
Native UnZip and LhA extracted 859 static and 802 shared files. Every
file matched its staging copy. ZIP CRC, the two sets of headers, source
trees, resident version and shared vector definitions were checked.
See release/r11-SHA256SUMS.txt for the download hashes.

packages/cpu/ contains the new 68060 run without JIT using the
extracted libraries and headers. Both migration clients, the CD32
checks, 1910 regression cases and nine pixel checksums passed.
The module-info examples reported SDL 1.2.15. The packaged MiniGL clients
ran in software and with automatic fallback. packages/minigl-*/
contains the runs of the extracted examples without MiniGL and on
the Warp and Quark profiles described above. The separate RGB swap
limitation documented above still applies.
