**SDL 1.2.15-RTG r14** supports AGA and RTG on classic Amigas with a 68020 or later and AmigaOS 3.1+. Both CPU variants include 20 AmigaShell programs each.

Download **SDL12-RTG_lib.lha** for the SDK and both versions of SDL12RTG.library 1.15. Quit running SDL clients. Copy one resident from `Libs/` (FPU) or `Soft/Libs/` (no FPU) to `LIBS:` and restart if the old library remains resident. If using the standalone Soft download, rename it to `SDL12RTG.library`. Link with the corresponding import archive in `SDK/lib/` or `Soft/lib/`.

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

[Development blog](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r14/) | [Release checks and games](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.15-shared-r14/validation/2026-12-26-r14) | [C2P measurements](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/8eff2179ffa8f483def2586bd1c465523cb55685/validation/2026-12-26-aga-r14) | [RTG and AMMX tests](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/8eff2179ffa8f483def2586bd1c465523cb55685/validation/2026-12-26-games-rtg)

## SHA-256

    60035e9b414a6652aab5e36ae42b4a16991c7fd3555e63a437bac34937a2e92f  SDL12-RTG_lib.lha
    c67ee94d78572cb48590d1da0670c2b9e35aba9f3a1fa90d73e662fe9ffb1be7  SDL12-RTG_lib.readme
    c4391ad3f0086ea6bee3838ad27f4e82e3258ce6341e3094bbd25b817413bb94  SDL12RTG.library
    26219fca88e44b736da94a9e6c8f777a5868cebb8a11b743152c252a36d91b93  SDL12RTG-soft.library
