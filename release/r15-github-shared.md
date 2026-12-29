Download **SDL12-RTG_lib.lha** for the shared library, SDK, import archives, examples and sources. **SDL12RTG-r15-residents.zip** contains just the ten resident builds with installation and license files.

Close SDL clients and back up your installed library. Copy one selected file as `LIBS:SDL12RTG.library`. For example, on a 68040 with an FPU, run this from the extracted directory.

```text
Copy Variants/FPU/SDL12RTG_040.library LIBS:SDL12RTG.library
```

Restart if the old version remains resident. Check for 1.16 with `Version LIBS:SDL12RTG.library FILE`. Developers should use the matching `libSDL12RTG_XXX.a` import archive from the full SDK.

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

The [archive checks](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.15-shared-r15/validation/2026-12-29-r15) cover both extracted distributions. Packaged and freshly linked AGA clients passed on WinUAE with a 68020 without an FPU and a 68060 with one. The [CPU and AMMX results](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.15-shared-r15/validation/2026-12-29-r15-variants) include the 20 variant clients. AMMX verification used a private emulator decoder. Hardware timings remain open.

[Installation](https://github.com/DrUiD-of-HaCra/SDL12-RTG/blob/1.2.15-shared-r15/release/1.2.15-shared-r15/README.txt) | [Companion release](https://github.com/DrUiD-of-HaCra/SDL12-RTG/releases/tag/1.2.15-r15) | [Twenty tiles on AGA](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r15/)

## SHA-256

```text
134a8e05f897057d7047227993d91aa646283d2bfe7f93ce7a2a731b40fdcebf  SDL12-RTG_lib.lha
4a9612e54621e8eac51b249e114d4fa81c5bbd095ca3847d61683339a77fa3f0  SDL12-RTG_lib.readme
b8a75b4e87916d849752c1c527e3cc98f9502f139b3b081a1c103610f666e7cf  SDL12RTG-r15-residents.zip
```
