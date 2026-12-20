SDL12-RTG r9 release checks, 21 December 2026
==============================================

Packages
--------

See release/r9-SHA256SUMS.txt for the two archives, Aminet readmes,
resident library and release notes. The static and shared manifests
in this directory describe all files after native extraction.

GCC 16, -O2 -mcpu=68020 -mhard-float -mcrt=nix20. A clean build
matched the local libSDL.a, libGL.a, libSDL12RTG.a and resident
library byte for byte. The shared vector table matches r8. The
Amiga Version command reported SDL12RTG.library 1.10.

Native Zip, LhA, UnZip and LhA extraction all returned zero. All 845
static and 788 shared files matched the staging trees. The ZIP also
passed a separate CRC check. The applications were linked from the
extracted SDKs or run directly from the extracted Examples drawers.

WinUAE 6.0.2 x64, 68060 + FPU, 128 MiB Z3, Picasso96, 32 MiB RTG.
Private copies of Workbench 3.1. Results apply to these configurations.
The runs were for correctness. Other emulator sessions were active.
Do not infer physical Amiga performance from the timings.

CPU and RTG
-----------

The cpu directory records the no-JIT SDL test profile. The baseline
was built from rtg-baseline for the same CPU target. The fork passed
1910 cases and all nine RAM blit checksums matched. See comparison.json
for the individual 640x480 measurements, separate from RTG presentation.

The static and shared suites also exercised hardware surfaces, direct
blits, page flipping, window updates, YUV, stretching, input, threads,
timers and AHI. The joystick suite used the second port. This run did
not retest the CD32 pad. The module example resolved SDL 1.2.14.

examples.csv lists AmigaShell return codes for all 16 examples in
each package plus the fullscreen and double-buffer sprite variants.
These smoke tests used the JIT profile without MiniGL. A zero code
does not measure audible output or validate every interactive action.

MiniGL
------

The minigl-* runs used 16 MiB JIT, 68060 FPU, host long double and
the default boot ROM mapping. The archived minigl examples are the
68020 proc clients. The four environments ran those same executables.
Each sha256.txt identifies the clients and resident library. The
68020 link clients use libGL.a with an explicit LIBS:minigl.library
path. The 68060 proc clients were run with both 3D drivers. The 68060
link clients were compiled only. All eight client builds matched the
previous integration test binaries. preGL.log uses an existing shared
client saved before the MiniGL changes.

- none has no MiniGL or Warp3D.
- nodriver has MiniGL Classic 29.1 but no Warp3D. Library startup fails.
- Warp uses MiniGL Classic 29.1 with software Wazp3D.
- Quark uses MiniGL 30.0 from QuarkTex NG 1.2 beta 2 with native code
  enabled. modules.txt confirms the DLL, OpenGL32 and Intel driver.

Expected failures in none and nodriver
--------------------------------------

Explicit opengl requests must fail without software substitution.
Their logs end in FAIL by design. Both auto clients logged the error
and passed after retrying SDL_SetVideoMode for software in the same
process. Both software clients also passed with the drivers present.
The errors runs checked rejection of SDL_OPENGLBLIT and an absent
explicit library path.

Graphics, input and repeated mode switches
-----------------------------------------

The scene requested 320x200x16, 16 depth bits and double buffering.
Five GL samples and five native RastPort samples after warm-up checked
depth overlap, colour, atlas transparency and blending. Classic returned
zero for depth and double buffering despite working occlusion. The
reported -1 means unavailable. Quark reported depth 24 and double
buffering 0. The request does not guarantee a double-buffered visual.

Each cycles run created 31 contexts. Ten rounds switched from CPU to
windowed GL, fullscreen GL, windowed GL and CPU with AHI running. A
fresh SDL_Init after SDL_Quit created the final GL context. Every
round had audio callbacks. The input runs checked focus loss and
regain, key down/up and a left click at client coordinates (100,80).

All four runs held Chip RAM, free VRAM and largest free blocks steady
after returning to CPU in rounds 1 through 10. Free Fast RAM held
steady except for a 24-byte drop at round 10 in Quark shared. In that
run the initial and final free Fast readings were both 124023312.

Known limitation, immediate presentation
-----------------------------------------

The separate minigl-swap shared client changes the clear colour on
every swap. It reads the window centre 60 ms later without GL readback.
Both windowed and fullscreen results reproduced the development runs.

- minigl-Warp-swap/swap.log passed with red, green, blue twice.
- minigl-Quark-swap/swap.log failed the immediate presentation check.
  Quark showed the background followed by red, green, blue, red, green.
  This is one frame of delay. A static picture after warm-up cannot
  detect it. SDL calls the driver once per frame without a second swap.
