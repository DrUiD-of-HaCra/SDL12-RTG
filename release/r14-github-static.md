**SDL 1.2.15-RTG r14** supports AGA and RTG on classic Amigas with a 68020 or later and AmigaOS 3.1+. Both CPU variants include 20 AmigaShell programs each.

Download **SDL12-RTG.zip** and relink with the bundled headers. Use `lib/libSDL.a` for an FPU build or `Soft/lib/libSDL.a` with `-msoft-float` for machines without an FPU.

## Changes in r14

- AGA fullscreen can use two chunky buffers and two planar pages.
- AGA lets the game draw in RAM while Intuition switches pages.
- Kalms C2P handles partial rectangles on visible packed screens.
- Masked edge writes preserve pixels outside each rectangle.
- SDL_AMIGA_C2P bm_040 enables a separate converter on 040 and 060.
- Packed software blits can copy consecutive rows in one call.
- Two lookup tables speed up RGB565 to BGRX conversion.
- The optional -AMMX source build targets AC68080 with AMMX.
- aga-check verifies alternating pages, hidden windows and mode changes.
- The AGA game tests compare Snake and Gravity with one and two pages.
- SDL12RTG.library 1.15 retains the r13 vector table.

## Try AGA

```text
Stack 1048576
Set SDL_VIDEODRIVER AGA
Soft/Examples/aga-check
Unset SDL_VIDEODRIVER
```

AGA supports 8-bit fullscreen video. MiniGL and windowed video require RTG. The PAL 320 x 200 game tests with two pages went from about 25 to 50 iterations per second in WinUAE. These timings include game logic and frame submission. The last swap can still be in flight. The SoftFloat Gravity harness uses double precision. Real PiStorm and Vampire results are pending.

[Development blog](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r14/) | [Release checks and games](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.15-r14/validation/2026-12-26-r14) | [C2P measurements](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/8eff2179ffa8f483def2586bd1c465523cb55685/validation/2026-12-26-aga-r14) | [RTG and AMMX tests](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/8eff2179ffa8f483def2586bd1c465523cb55685/validation/2026-12-26-games-rtg)

## SHA-256

    0e38e7f80adf334803dd07ceaa969aeabb1dfb76df796807493c73acfdf69272  SDL12-RTG.zip
    a70b4a3e2e42b68be3eed7191865bc3d6c00e625fab2f601d0d3b1260f5538bf  SDL12-RTG.readme
