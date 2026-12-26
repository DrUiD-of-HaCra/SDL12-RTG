SDL12-RTG: classic Amiga 68k SDL 1.2 fork
===========================================
Upstream: https://github.com/AmigaPorts/libSDL12
Upstream revision: 324f6bc150eea7fbf25a0fb9a4d26f1ef6b9d984
Fork: https://github.com/DrUiD-of-HaCra/SDL12-RTG
Branch: rtg-dev. Previous packages: 1.2.15-r13 and 1.2.15-shared-r13.
SDL version: 1.2.15. Original LGPL terms: COPYING.
Release r1 adds the Amiga-specific SDL_AmigaSetWindowZoomBox() extension.
Original port and author credits remain in README and the source headers.

Classic 68k test builds (2026-12-26)
-----------------------------------
- The current source implements SDL 1.2.15. Earlier release notes below
  describe the corresponding historical builds.
- Build.cmd -SoftFloat targets 68020 without a hardware FPU. Add -Shared
  for build/shared-68020-soft/SDL12RTG.library and libSDL12RTG.a.
- AGA provides 8-plane fullscreen software video on AmigaOS 3.1.
  CGX remains the first choice when an RTG mode exists. Use
  Set SDL_VIDEODRIVER AGA in AmigaShell to select AGA explicitly.
- Full AGA frames use Mikael Kalms' public domain bitmap converter on
  unobstructed windows with packed rows and width divisible by 32.
- Visible packed rectangles use Kalms with masked edge words.
- Obscured or incompatible updates use the system fallback.
- SDL_DOUBLEBUF requests two chunky buffers and two Intuition pages.
- AGA waits before reusing a planar page. RTG swaps stay synchronous.
- SDL_AMIGA_C2P bm_040 enables a separate converter on 040/060.
- Packed copies and RGB565 conversion use new generic 68k paths.
- The experimental -AMMX build is for AC68080 with AMMX only.
- SDL12RTG.library 1.15 retains the r13 vector table.
- Set SDL_AMIGA_C2P system before launch to force system conversion.
- See docs/Classic-68k.md for build commands, limitations and the RTG
  probes for PiStorm and Vampire. The WinUAE throttle profiles exercise
  generic 68k code. Physical board tests are still pending.

Classic SDL 1.2 APIs (2026-12-10)
--------------------------------
The static library and SDL12RTG.library 1.3 support pointer warping, custom
Intuition cursors and Workbench AppIcons. Double-clicking an AppIcon reopens
the window and preserves the SDL surface. SDL_GetWMInfo exposes the current
Intuition Window pointer. Enabled SDL_SYSWMEVENT messages carry the IDCMP
class in the existing data field. Keyboard Unicode conversion uses the
system keymap and optional codesets.library V6, with a Latin-1 fallback.
WARNING: True-color software gamma is experimental. Keep gamma at 1.0 in
production games. A custom ramp adds CPU work to every updated pixel during
CGX presentation. See release/r2-notes.txt for measured presentation times.
Native double-buffered screen flips do not support this correction.
The CPU feature queries cover all SDL 1.2 entry points. SDL_LoadObject,
SDL_LoadFunction and SDL_UnloadObject support libnix modules with named
exports. Link shared clients with the matching libSDL12RTG.a.
Native regression logs are in tests/results/classic-api-{static,shared}.log.

CGX input grab and iconv (2026-12-09)
------------------------------------
The static build and SDL12RTG.library 1.2 support SDL_WM_GrabInput.
The CGX input handler confines the pointer to the active window's client
area. The requested mode survives focus changes and window recreation.
SDL_iconv_open, SDL_iconv and SDL_iconv_close are resident exports.
SDL_iconv_string in the shared import archive allocates its result in the
client runtime. Release it with SDL_free. Link against the matching
libSDL12RTG.a and copy SDL12RTG.library to LIBS: on the target system.
tests/build-tests.ps1 -Shared and tests/run-tests.ps1 -Shared exercise
both linkage modes using the same native grab-iconv client.

Scope
-----
Classic AmigaOS 3.x / 68020-68060, CGX/Picasso96 or AGA, and AHI.
The default build is 68020 + hardware FPU; no AMMX/Apollo instructions.
The optional soft-float build uses separate objects and archives.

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
The default build links SDL statically.
The old dev/sources/libSDL12-master directory remains as a reference.

Shared library for AmigaOS 3.x
------------------------------
Build.cmd -Shared                    build SDL12RTG.library and libSDL12RTG.a
Build.cmd -Shared -Install           also stage both files in the local SDK
Products are in build/shared-68020/ by default. -Cpu selects the target.
Copy SDL12RTG.library to LIBS: on the Amiga. Rebuild clients with the r1
headers, the normal GCC stack calling convention and -lSDL12RTG. The
import archive opens the library and resolves symbols by name at startup.
The packaged shared-r1 resident library version is 1.1. SDL_Linked_Version reports SDL 1.2.14.
Programs compiled for the historical SDL.library use a different ABI.

Each opening process has its own SDL state. Worker processes receive the
opener's A4 data base. Public RWops and FILE callbacks use the client's
C runtime. The list of exported entry points is in shared/SDL12RTG.def.
Applications that use AmigaOS library/device bases directly must acquire
their own references. DruidFire does this for CGX and timer.device.

The GCC 16.2-rc26 libnix startup object loses the library base in its
symbol resolver. shared/libnix/init_shared.c uses the corrected upstream
startup from AmigaPorts/libnix at f014ad6547031a418bbf3f02113b350c8f99c352
(sources/startup/init_shared.c, upstream public-domain runtime). The local
expunge routine also returns zero while clients still hold the library.
Source: https://github.com/AmigaPorts/libnix/tree/f014ad6547031a418bbf3f02113b350c8f99c352

Aminet package SDL12-RTG_lib.lha (util/libs). Installation instructions: release/1.2.14-shared-r2/README.txt.

From Projects/DruidFire, Build.cmd -Shared -Test builds both front ends and
runs the CLI Dhrystone benchmark and graphical selftest in an isolated
WinUAE profile. run.ps1 -SharedCpu 68020 -UiTest checks the interface.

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
