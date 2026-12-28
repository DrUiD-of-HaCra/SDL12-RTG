# AGA game tests and RTG benchmarks after r13

SDL 1.2.15 development build, 26 December 2026. [Reproduce the tests](../../docs/Classic-68k.md) · [Game data](games.csv) · [RTG comparison](rtg.csv)

These tests used the first double-buffered AGA implementation. For the later change to when SDL waits for a page swap, see the [final r14 results](../2026-12-26-r14/README.txt).

## Changes

- SDL copies matching surfaces in one call when the rows are contiguous. It copies rows individually when the pitches differ and retains the existing overlap handling for rectangles on the same surface.
- The 68k RGB565 → BGRX converter uses two tables of 256 32-bit entries each. The test checks all 65,536 colours and verifies that pixels outside the rectangle stay unchanged.
- The `-AMMX` option builds a separate set of libraries. On an AC68080 with AMMX, the code can copy aligned 32-byte blocks with LOAD and STORE instructions.
- The hardware test clients check 14 combinations of size and alignment, including the first and last bytes and the surrounding guard bytes. A separate benchmark uses two aligned 320×200×32 buffers.

## Games on AGA

The tests use Jason Pepas’s MIT-licensed [Snake](https://gist.github.com/cellularmitosis/6e54ea6d0965bff16ac947c19bc06d3c) and [Gravity](https://gist.github.com/cellularmitosis/3249c675314c97f97e60ea6546f21354). The [build script](../../tests/build-aga-games.ps1) checks the source hashes. The [test client](../../tests/aga-games.c) runs each game’s `init`, `update` and `draw` functions in 8-bit fullscreen AGA modes. Snake uses a board size and starting position chosen for the test. Gravity keeps its original physics and restarts when the object leaves the screen. The client queues synthetic keyboard and mouse events through SDL.

The tests ran on WinUAE 6.0.2 with Workbench 3.1, PAL, no RTG, JIT disabled and `cpu_speed=max`. Both static clients used `-O2 -mcpu=68020 -mcrt=nix20`, with hardware floating point on the 68060 profile and SoftFloat on the 68020. The external game sources stay in the local build directory. Logs and hashes are available for the [68060](classic-AGA-Games/) and [68020](classic-AGA-Soft-Games/).

**Gravity on SoftFloat.** The original `float` build stalled on its first movement update. In a separate diagnostic run before `SDL_Init`, the last message marked the start of a multiplication of two `volatile float` values, both 159. The [in-game trace](first-math.log) and [pre-initialization trace](basic-math.log) leave the cause in the system or runtime unresolved. The final 68020 run used `GAME_SOFT_DOUBLE` for Gravity alone, switching its coordinates, arithmetic and trigonometry to `double`. SDL and Snake were unchanged.

The table gives average game loop iterations per second after warm-up, with the frame limiter disabled. Each run timed 48 iterations of game logic, drawing and presentation. Two-page runs also waited for Intuition. Single-page throughput can exceed the PAL refresh rate. These figures measure submission throughput and depend on host load. They cannot establish how many complete frames a monitor displayed or how a physical CPU would perform.

| WinUAE CPU | Game | 320×200, one page | 320×200, two pages | 640×400, one page | 640×400, two pages |
|---|---|---:|---:|---:|---:|
| 68060 | Snake | 142.01 | 25.13 | 46.47 | 19.83 |
| 68060 | Gravity | 191.24 | 25.09 | 45.98 | 21.81 |
| 68020 | Snake | 200.00 | 25.13 | 53.99 | 21.07 |
| 68020 | Gravity | 150.94 | 25.09 | 50.42 | 25.28 |

Image checksums matched across CPU profiles for each game and resolution. For each pair of runs, the client checked the image in RAM and sampled RPort pixels on all four warm-up frames and the last frame. Readback took place outside the timed loop. The [log comparison script](../../tests/compare_aga_games.py) rejects mismatched pairs, incorrect modes and incomplete runs.

## Shared optimizations for PiStorm and Vampire

The same [accelerator client](../../tests/accelerator.c) ran separate loops for copying, presentation and both operations together before and after the change. Each loop ran for at least 400 ms. Additional alignment tests came later. The table shows milliseconds per combined copy and presentation at 320×200 in a Workbench window on a P96 BGRA32 screen. Each value is the elapsed time for that loop divided by its iteration count.

| Profile | Client | RGB565 before | RGB565 after | 32-bit before | 32-bit after |
|---|---|---:|---:|---:|---:|
| PiStorm3 | static | 24.47 | 17.57 | 3.13 | 2.82 |
| PiStorm3 | shared | 24.35 | 17.65 | 3.13 | 2.82 |
| PiStorm4B | static | 23.88 | 17.29 | 3.11 | 2.80 |
| PiStorm4B | shared | 24.24 | 17.57 | 3.11 | 2.80 |
| V4 | static | 19.76 | 16.64 | 2.95 | 2.71 |
| V4 | shared | 18.82 | 16.83 | 2.96 | 2.72 |

The [original runs](before/) and [runs after the change](after/) used standard 68k code without AMMX. All three WinUAE profiles used a 68060 with FPU, JIT disabled and `cpu_speed=max`, with different `cpu_throttle` settings. Each result comes from a single series, so small differences may reflect host load. In the V4 shared run, RGB565 presentation alone went from 16.16 to 16.36 ms while the combined copy and presentation time fell by 10.55%. Changes in 32-bit presentation time alone ranged from a 1.35% decrease to a 2.18% increase.

## What the tests establish

The [AMMX build on the V4 profile](classic-V4-AMMX/) and the [SoftFloat build on the 68020](classic-Soft-AMMX/) selected the fallback path with `attn080=0`. The [PiStorm4B run](classic-PiStorm4B/) used the standard library. The [RTG regression suite](regression/comparison.json) covered 1,910 cases and nine pixel checksums.

The specialized archives, resident libraries and static clients compiled and contained the expected AMMX instruction sequence. WinUAE did not execute it. Measuring the benefit requires tests on Emu68 and AC68080 hardware. The [hardware test instructions](../../tests/classic-readme.txt) explain how to compare the same set of binaries. After building the variants described in the guide, run `python tests/package-classic.py --ammx` to generate the kit locally.
