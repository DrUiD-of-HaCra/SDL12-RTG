# AGA after r13, 26 December 2026

SDL 1.2.15 development build based on `d837113`. Tests ran on Workbench 3.1 in WinUAE 6.0.2 with JIT disabled. [Driver](../../video/amigaos/SDL_aga.c) · [Pixel readback test](../../tests/aga.c) · [Reproduction instructions](../../docs/Classic-68k.md)

## Changes

- The Kalms converter now handles partial updates. At the edges, the driver preserves bits outside the requested rectangle.
- `Set SDL_AMIGA_C2P bm_040` enables a loop with read-ahead on the 68040/060. The loop reads the last 32 pixels without looking ahead. The default remains `bm`.
- When an application requests `SDL_DOUBLEBUF`, the driver tries to allocate two Intuition pages and two application buffers. In this build it waits after each swap for confirmation that the new page is on display and the old one is safe to reuse. The [final r14 build](../2026-12-26-r14/README.txt) defers these waits.
- Tests cover mode changes, refusing a swap while the surface is locked, obscuring the window and retrying presentation.
- The NTSC profile also checks non-interlaced 640×200.

## Full frames in PAL

[Timings for all seven modes](c2p.csv) · [Measurement method](../../docs/C2P.md) · [Test client](../../tests/c2p-modes.c)

The table shows median `SDL_Flip` time in milliseconds over five calls after warm-up. A single C2PBench executable linked to the static SoftFloat library used one 8-bit page, source pixels in Fast RAM and bitplanes in Chip RAM. The profiles specified 50 MHz, `cpu_speed=real` and cycle-exact CPU, memory and blitter timing.

| Profile | Resolution | bm | bm_040 | Time saved |
|---|---|---:|---:|---:|
| 68040 | 320×200 | 35.60 | 34.17 | 4.03% |
| 68040 | 640×400 | 156.68 | 153.96 | 1.74% |
| 68060 | 320×200 | 35.56 | 34.73 | 2.35% |
| 68060 | 640×400 | 156.41 | 154.03 | 1.52% |

Across 14 comparisons, median time fell by 0.55% to 4.03%. In some runs the spread of the samples was comparable to the gap between the loops. In the [r13 tests](../2026-12-26-c2p/), WinUAE timings did not scale reliably with 040 or 060 clock settings. Automatic selection still needs measurements on physical boards.

## Partial updates

[All runs](updates.csv) · [Default converter](classic-AGA/aga-static.log) · [System converter](classic-AGA/aga-system-static.log)

These results come from the static client on a 68060 profile with FPU, PAL 320×200, `cpu_speed=max` and cycle-exact timing disabled. Each series ran for at least 200 ms. Dividing elapsed milliseconds by the number of `SDL_UpdateRects` calls gives the time per call, including the wait for the blitter. Host load affects this profile.

| Rectangle | Origin | bm | system | system / bm |
|---|---|---:|---:|---:|
| 320×64 | 0, 16 | 1.56 | 4.26 | 2.73 |
| 128×64 | 32, 32 | 0.93 | 1.86 | 2.00 |
| 259×64 | 7, 16 | 2.48 | 3.56 | 1.44 |

The test checks RPort colour indices for 36 spans with different boundaries, pixels outside the update, rectangles clipped at the edge and an obscured window. It also checks the format, pitch, palette and return from 640×400 to 320×200.

## Double buffering and regression tests

The static and shared clients ran with RTG disabled and `cpu_speed=max` on three profiles — [PAL 68060 with FPU](classic-AGA/aga-shared.log), [NTSC 68060 with FPU](classic-AGA-NTSC/aga-shared.log) and [PAL 68020 SoftFloat](classic-AGA-Soft/aga-shared.log). On the 68020 a request for `bm_040` leaves `bm` active. The NTSC logs show mode IDs `00011000`, `00019000` and `00019004`.

Each AGA run checks nine swaps at 320×200 and another nine at 640×400. The client reads a visible pixel, the last pixel, the ViewPort bitmap pointer and the previous contents of the application page. These timings include fills, readback, conversion and synchronization. They cannot predict game frame rates. At 319×199 with a pitch of 320 the client checks that SDL falls back to one buffer.

The [RTG regression suite](comparison.json) covered 1,910 cases and nine matching pixel checksums. The common page swap functions passed the [static](page-flip-static.log) and [shared](page-flip-shared.log) tests. The [SoftFloat regression suite](classic-Soft/sdl-tests.log) ran on a 68020 profile without an FPU.

Run `python tests/package-classic.py` to create the hardware test kit. The [tester’s guide](../../tests/classic-readme.txt) covers setup and logging. These runs did not test physical video output, a full game, USB controllers or real PiStorm or Vampire hardware.
