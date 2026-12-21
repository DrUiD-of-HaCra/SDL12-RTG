SDL12-RTG r10 release checks, 21 December 2026
==================================================

GCC 16, -O2 -mcpu=68020 -mhard-float -mcrt=nix20. The SDK was built
locally with build.ps1, build.ps1 -Shared and tests/build-minigl.ps1.
The clients used the extracted SDK. SDL12RTG.library reports 1.11.
The resident vector list is unchanged.

CPU profile
-----------

WinUAE, 68060 + FPU, JIT off, Picasso96. The standard -Shared runner
compared the fork with rtg-baseline. Both finished successfully.
The fork passed 1910 cases and all nine 640x480 RAM checksums matched.
See cpu/comparison.json for hashes and timings. These blit measurements
exclude presentation. Other emulator profiles were running concurrently.

MiniGL profiles
---------------

WinUAE 68060 + FPU, JIT 16384 KiB, host long double, Workbench 3.1,
Picasso96, 320x200x16 GL request, 16 depth bits and double buffering.
Use tests/run-minigl.ps1 -Driver NAME -Cycles for each profile.
The per-profile sha256.txt includes binaries available on that machine.
The 68020 proc and link clients and the 68060 proc clients were exercised
on the GL drivers. The cube measurements use 68020 clients.

- none and nodriver cover missing MiniGL and missing Warp3D. Explicit
  opengl logs end in FAIL as required. Auto and no-blit logs confirm a
  successful software retry in the same process after a GL error.
- Warp uses MiniGL Classic 29.1 and Wazp3D. Quark uses MiniGL 30.0
  with QuarkTex NG 1.2 beta 2. Both passed static and shared rendering,
  input, indexed drawing, AHI callbacks, mode switches and SDL restart.
  Resolving all 46 functions does not exercise every legal argument.
- The blit probe checked pitch 1280 and a 32-bit RGBA surface in both
  windowed and fullscreen modes. Five colour bands cover 20 tiles.
  The native RPort checks the complete image after swaps. A development
  probe on Wazp3D read the old background from the last tile before
  swap. Do not rely on immediate GL readback as proof of presentation.
  The partial update probe checks GL and RPort for clipping, both sides
  of a tile boundary, transparent and half-alpha pixels, untouched
  background and a transformed red triangle drawn after nested locks.
  Both BLIT clients returned to software. Initial and final memory
  readings matched in all four blit logs.
- The separate -SwapOnly shared probe checks a different clear colour
  on every frame. minigl-Warp-swap passed. minigl-Quark-swap failed
  in both modes with the background followed by the previous frame.
  This reproduces the one-frame delay seen in r9.

Cube bench
----------

Two warm-up draws and the textured and background pixel checks precede
180 frames of 12 triangles each. Times are guest SDL_GetTicks totals in
ms for drawing calls, swap calls and the whole loop including event
polling. The driver may queue work. These are emulator observations.
They do not estimate frame rates on physical Amiga hardware.

Driver     Client   Draw   Swap   Total
Wazp3D     static    143      2     154
Wazp3D     shared    132      2     137
QuarkTex   static     60      8     112
QuarkTex   shared     60      6     109

Memory
------

The cycles probe creates 31 GL contexts including one after SDL_Quit.
Each of ten rounds returns to software with AHI running. See cycles
logs for Chip, Fast, largest Fast block, VRAM and largest VRAM block.
The first static cycles process ended with 61416 fewer Fast bytes on
Warp and 59952 fewer on Quark. The shared processes ended at their
initial readings. The cold-start difference cannot be attributed to
a particular allocation from system-wide free memory alone.

For the additional repeat logs, start a fresh copy of the same profile
and run minigl-68020-static-proc cycles three times in succession with
a 1 MiB stack. On Warp the second and third processes lost 1536 and 24
Fast bytes. On Quark both later processes ended at their initial counts.
There was no repeated drop of the size seen on the first launch.

Release archives
----------------

A clean rebuild matched libSDL.a, libGL.a, libSDL12RTG.a and the
resident library byte for byte. Amiga Zip and LhA created the archives.
Native extraction reproduced all 853 static and 796 shared files.
The ZIP also passed its CRC check. The manifests list each file.
See release/r10-SHA256SUMS.txt for the download hashes.

Both packages contain 17 executable examples. The extracted minigl
and minigl-cube binaries matched the tested 68020 clients. The
packages directory records a second run from the extracted binaries.
Both clients passed the opengl, blit, input, cycles and cube bench
checks on Warp and Quark, with the same profiles as above. With no
MiniGL installed, auto and no-blit returned to software successfully.
The separate RGB timing limitation documented above still applies.
