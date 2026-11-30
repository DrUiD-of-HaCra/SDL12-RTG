SDL12-RTG: local classic Amiga 68k SDL 1.2 fork
===========================================
Upstream: https://github.com/AmigaPorts/libSDL12
Upstream revision: 324f6bc150eea7fbf25a0fb9a4d26f1ef6b9d984
Branch: rtg-dev. No remote fork has been published.
SDL version/API: 1.2.14, unchanged. Original LGPL terms: COPYING.
Original port and author credits remain in README and the source headers.

Scope
-----
Classic AmigaOS 3.x / 68020-68060 with FPU, CGX/Picasso96 and AHI.
The default build is 68020 + hardware FPU; no AMMX/Apollo instructions.
It is not a no-FPU binary, OS4 port, or SDL2 compatibility layer.

Baseline tag rtg-baseline preserves the previously working compiler fixes,
classic build without Apollo assembly, and corrected 16-bit swap/tail copy.
New work adds ordinary SDL_BlitSurface opaque 32-bit conversions for the
XRGB/XBGR/RGBX/BGRX layouts. Selection checks all RGB masks and excludes
alpha and color-key blending. Other formats retain upstream fallbacks.
An alpha-copy fix clears unused source bits and preserves per-pixel alpha
when source and destination alpha layouts differ with blending disabled.

Build / install from C:\Ami\Projects\SDL12-RTG
---------------------------------------------
Build.cmd                         build default library, no SDK change
Build.cmd -Install                build and install to dev/sdk/lib/libSDL.a
Build.cmd -Cpu 68060              select another CPU (020/030/040/060)
Toolchain: local AmigaDev GCC 16, -O2 -mhard-float -mcrt=nix20.
dev/Rebuild-SDL.cmd now builds this fork and installs it.
The previous SDK library is retained as libSDL-before-rtg-fork.a.
SDL is linked statically: rebuild each application to pick up the changes.
The old dev/sources/libSDL12-master directory remains as a reference.

Validation / measurements
-------------------------
powershell -File tests/prepare-baseline.ps1
powershell -File tests/build-tests.ps1
powershell -File tests/run-tests.ps1
python tests/compare_results.py

The baseline is built from the local tag with the same compiler and flags.
Native tests run in an isolated WinUAE profile (Amiga SDL FORK TEST).
942 regression cases cover RGB layout pairs, clipping, empty rectangles,
odd widths, padded/word-aligned rows, source/destination guards, color key,
alpha copy/endpoints, overlapping self-copy, and 16-bit swap tails.
Nine 640x480 RAM-to-RAM benchmarks run through SDL_BlitSurface; baseline
and fork must have identical deterministic output checksums.
Each timed case runs for at least 0.4 seconds after a warmup blit.
See MEASUREMENTS.txt and tests/results/comparison.json for recorded data.
Measurements are WinUAE 68060/JIT host wall time, NOT physical CPU timings.
They do not measure RTG upload or an entire application's frame time.
Unmodified paths can vary with host scheduling and JIT warmup.
Physical 68020/030/040/060 hardware validation remains outstanding.

Next measured priorities
------------------------
1. Alpha and color-key conversions into the RGBX RTG layout currently use
   generic loops. Add specialized paths only with alpha rounding, key and
   clipping reference tests; retain an unoptimized build for comparison.
2. Profile CGX upload separately from RAM conversion before changing locks,
   dirty rectangles, buffering or screen synchronization.
3. Measure 8/16-bit palette conversion, stretch/scale and software audio
   mixing independently. No claim of improvements to these paths yet.
4. CPU-specific assembly requires real-machine measurements; keep a generic
   68020 path and never infer support from the emulator alone.
