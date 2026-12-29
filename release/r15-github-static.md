Download **SDL12-RTG.zip** for the static libraries, headers, examples and sources. Link against `lib/libSDL.a` on a 68020 or later with an FPU, or `Soft/lib/libSDL.a` without one. For a CPU-specific build, select the matching archive, for example `Variants/Soft/libSDL_030.a`. Use the corresponding MiniGL archive for OpenGL programs.

AmigaOS 3.1 or later with AGA or RTG is required. Select FPU or SoftFloat for your system. Use the AMMX builds only with a compatible AC68080 core.

## Changes in r15

- XRGB to RGB565 conversion packs two pixels at a time.
- RGB565 conversion preserves odd byte pitches and short rows.
- Color-key blits use an unrolled loop.
- The general RGBX alpha loop processes more pixels per iteration.
- AGA combines adjacent tiles before chunky-to-planar conversion.
- Gaps and unreported pixels keep their original contents.
- CPU builds cover the 68020, 68030, 68040 and 68060.
- Each CPU build comes in FPU and SoftFloat versions.
- Separate AC68080 AMMX builds include padded copies and fills.
- AMMX also handles selected pixel conversions, color keys and alpha.
- SDL12RTG.library 1.16 keeps the r14 vectors and GCC stack ABI.

## Verification

The [archive checks](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.15-r15/validation/2026-12-29-r15) cover both extracted distributions. Packaged and freshly linked AGA clients passed on WinUAE with a 68020 without an FPU and a 68060 with one. The [CPU and AMMX results](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.15-r15/validation/2026-12-29-r15-variants) include the 20 variant clients. AMMX verification used a private emulator decoder. Hardware timings remain open.

[Installation](https://github.com/DrUiD-of-HaCra/SDL12-RTG/blob/1.2.15-r15/release/1.2.15-r15/README.txt) | [Companion release](https://github.com/DrUiD-of-HaCra/SDL12-RTG/releases/tag/1.2.15-shared-r15) | [Twenty tiles on AGA](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r15/)

## SHA-256

```text
934df57189cbc16eb7dc69fc0df03e8f76b8b36162b3ebef5668bebac850b5e5  SDL12-RTG.readme
50b9dff76e78f78284d1e48262b582469540747ea5702f243ba68a6ed110e006  SDL12-RTG.zip
```
