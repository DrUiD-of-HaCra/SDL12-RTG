SDL12-RTG: classic Amiga 68k SDL 1.2 fork
===========================================
Upstream: https://github.com/AmigaPorts/libSDL12
Upstream revision: 324f6bc150eea7fbf25a0fb9a4d26f1ef6b9d984
Fork: https://github.com/DrUiD-of-HaCra/SDL12-RTG
Branch: rtg-dev. Aminet release tag: 1.2.14-r1.
SDL version: 1.2.14. Original LGPL terms: COPYING.
Release r1 adds the Amiga-specific SDL_AmigaSetWindowZoomBox() extension.
Original port and author credits remain in README and the source headers.

Scope
-----
Classic AmigaOS 3.x / 68020-68060 with FPU, CGX/Picasso96 and AHI.
The default build is 68020 + hardware FPU; no AMMX/Apollo instructions.
It is not a no-FPU binary, OS4 port, or SDL2 compatibility layer.

Baseline tag rtg-baseline preserves the previously working compiler fixes,
classic build without Apollo assembly, and corrected 16-bit swap/tail copy.
New work accelerates ordinary SDL_BlitSurface opaque and color-key 32-bit
conversions for the XRGB/XBGR/RGBX/BGRX layouts. Separate specialized loops
handle surface alpha, surface alpha + key and pixel alpha into RGBX from
XRGB/ARGB or RGBX/RGBA, preserving generic SDL 1.2 rounding. Selection checks
the masks and blending mode; other formats retain upstream fallbacks.
An alpha-copy fix clears unused source bits and preserves per-pixel alpha
when source and destination alpha layouts differ with blending disabled.
Window/event repairs and the core 68k audio mixer fixes are also included.
This mixer is part of libSDL itself, not the separate SDL_mixer add-on.
CHANGE-INVENTORY.txt lists every changed file, commits and verification.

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

Shared library
--------------
Build.cmd -Shared builds SDL12RTG.library and the GCC import archive
libSDL12RTG.a. Install the resident file in LIBS: and link clients with
-lSDL12RTG. The shared Aminet package is SDL12-RTG_lib.lha (util/libs).
Applications built for the historical SDL.library use a different ABI.
See release/1.2.14-shared-r1/README.txt for ABI details,
toolchain requirements and installation instructions.

Validation / measurements
-------------------------
powershell -File tests/prepare-baseline.ps1
powershell -File tests/build-tests.ps1
powershell -File tests/run-tests.ps1
python tests/compare_results.py

The baseline is built from the local tag with the same compiler and flags.
Native tests run in an isolated WinUAE profile (Amiga SDL FORK TEST).
1910 regression cases cover RGB layout pairs, clipping, empty rectangles,
odd widths, padded/word-aligned rows, source/destination guards, color key,
alpha copy/endpoints, overlapping self-copy, and 16-bit swap tails. New cases
cover padded/clipped surface/pixel alpha, key+alpha, native IDCMP events,
816 audio mixer cases and SDL versus Intuition window flags/client geometry.
Nine 640x480 RAM-to-RAM benchmarks run through SDL_BlitSurface; baseline
and fork must have identical deterministic output checksums.
Each timed case runs for at least 0.4 seconds after a warmup blit.
See MEASUREMENTS.txt for the measurement history. The preserved, tracked
logs, CSVs and binary hashes for bb50f62 are in validation/2026-11-30-bb50f62/.
tests/results/comparison.json is disposable output from the latest local run.
Measurements are WinUAE 68060/JIT host wall time, NOT physical CPU timings.
They do not measure RTG upload or an entire application's frame time.
Unmodified paths can vary with host scheduling and JIT warmup.
Physical 68020/030/040/060 hardware validation remains outstanding.

Next measured priorities
------------------------
1. Profile CGX upload separately from RAM conversion before changing locks,
   dirty rectangles, buffering or screen synchronization.
2. Measure 8/16-bit palette conversion, stretch/scale and software audio
   mixing independently. No claim of improvements to these paths yet.
3. CPU-specific assembly requires real-machine measurements; keep a generic
   68020 path and never infer support from the emulator alone.

Window/event fixes (2026-11-30)
-------------------------------
Click events now use their own client coordinates even when mouse motion
was coalesced in the same event pump, including clicks at x=0/y=0.
Initial mouse position uses the same window border offsets. Refresh-window
IDCMP is registered and handled using BeginRefresh/EndRefresh plus the SDL
expose event (the classic Makefile previously omitted SDL_expose.c).
The Ctrl+Alt shortcut checks qualifier bits rather than logical booleans.
SDL_GetVideoInfo receives the desktop size at initialization.
Window size limits now include borders, while SDL dimensions remain client
dimensions. Resizable/no-frame changes recreate the native window and clear
old surface flags. Resizing waits for Intuition to accept the new geometry
before allowing the first draw, avoiding clipping to the old window layer.

Audio correctness fixes
-----------------------
The 68k mixer entry points now use bounded scalar C loops. The old S8 asm
did not sign-extend destination samples; 16-bit asm entered the loop with
a one-byte buffer; asm also changed operands declared input-only. Tests
cover signed clipping, both byte orders, volumes, zero/odd lengths and
untouched guard bytes. Rounding matches the scalar SDL mixer (division
toward zero). This is a correctness change; no audio speedup is claimed.
