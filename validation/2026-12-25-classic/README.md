# SDL12-RTG 1.2.15 classic 68k checks

25 December 2026. [Build and test procedure](../../docs/Classic-68k.md) · [SHA-256](SHA256SUMS.txt)

WinUAE 6.0.2, Amiga SDL FORK TEST, Workbench 3.1, A1200 AGA, 2 MiB Chip, 128 MiB Z3 Fast, JIT disabled. RTG runs used Zorro III 32 MiB, Picasso96, BGRA32 (CGX format 12). AmigaDev GCC 16, -O2, 68020, nix20. The FPU and Soft variants use separate static libraries, resident libraries and import archives. The six libraries rebuilt from the extracted test ZIP matched the SHA-256 values of the packaged binaries.

| Directory | Emulator | Clients and checks |
|---|---|---|
| RTG | 68060 + FPU | Default suite, tag rtg-baseline and fork, 1910 regression cases and nine pixel checksums |
| Soft | 68020 without FPU, Exec AttnFlags 0003 | Both sides built with -msoft-float, 1910 regression cases, nine matching pixel checksums, RTG, AHI and forced AGA |
| AGA | 68060 + FPU, graphics card disabled | Automatic driver selection with the CGX library still installed |
| PiStorm3 | 68060 + FPU, throttle -745 | RTG board probes and indexed window updates |
| PiStorm4B | 68060 + FPU, throttle -635 | RTG board probes and indexed window updates |
| V4 | 68060 + FPU, throttle -100 | RTG board probes and indexed window updates |

The three throttle presets exercise ordinary 68k code on the same emulated CPU. They provide no measurement of PiStorm, Emu68, Vampire, AMMX or ApolloOS. The static and shared probes read RGB values through the window RastPort and verify the red strip and black borders. In the 320×200 tests the RGB565 surface used pitch 640 and the matching 32-bit surface used pitch 1280. Each loop reports elapsed milliseconds and iteration count separately for RAM copies, SDL_Flip calls, and a copy plus SDL_Flip. No game rendering or display scanout timing is included. Each AHI client checks 24 silent callback configurations.

The PAL AGA probes read the hardware palette and selected rows of the eight-plane window after full and clipped updates. The 319×199 case has pitch 320. The 640×400 case uses interlace. Both clients reopen 320×200 and verify window disposal. A single-pixel update at the last column had stalled inside WriteChunkyPixels on this system. The driver now handles narrow edges through WritePixel. Physical display timing, NTSC and hardware page flipping on AGA were outside these checks.

Each profile directory records the AmigaShell commands, input hashes and logs. WinUAE IPC returns 404 for absent settings including fpu_model on Soft and gfxcard_size on AGA. The test scripts explicitly disable those devices. The board label comes from the source throttle profile. SHA256SUMS in each profile covers the whole corresponding client directory, including optional programs.
