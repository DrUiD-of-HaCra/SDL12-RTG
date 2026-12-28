**SDL 1.2.15-RTG r13** supports AGA and RTG on classic Amigas with a 68020 or later and AmigaOS 3.1+. Both CPU variants include 20 AmigaShell programs each.

Download **SDL12-RTG_lib.lha** for the SDK and both versions of SDL12RTG.library 1.14. Quit running SDL clients. Copy one resident from `Libs/` (FPU) or `Soft/Libs/` (no FPU) to `LIBS:` and restart if the old library remains resident. If using the standalone Soft download, rename it to `SDL12RTG.library`. Link with the corresponding import archive in `SDK/lib/` or `Soft/lib/`.

## Changes in r13

- AGA supports 8-bit fullscreen video on AmigaOS 3.1 or later.
- SDL checks for RTG modes before selecting CyberGraphX.
- Full AGA frames use Mikael Kalms' chunky-to-planar converter.
- Partial and obscured updates use graphics.library.
- SDL_AMIGA_C2P lets you force system conversion.
- The Soft drawer supports 68020 and later CPUs without an FPU.
- UniPad and xbox360w expose two sticks, two triggers and a D-pad.
- SDL detects up to four game controllers including CD32 and HID.
- SDL_AMIGA_JOYSTICK offers a CD32 layout for older games.
- input-check displays extended controller inputs.
- aga-check tests the palette, screen updates and overlapping windows.
- gamepad-probe reports controller states in AmigaShell.
- SDL12RTG.library 1.14 retains the r12 vector table.

## Try AGA

```text
Stack 1048576
Set SDL_VIDEODRIVER AGA
Soft/Examples/aga-check
Unset SDL_VIDEODRIVER
```

AGA supports 8-bit fullscreen video. MiniGL and windowed video require RTG. On the WinUAE 68030/50 profile, presenting a 320 x 200 frame took 19.06 ms with Kalms and 69.27 ms before integration. WinUAE did not reproduce 68040 or 68060 frequency scaling. USB tests used synthetic states. Physical boards and USB transport remain unverified.

[Development blog](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r13/) · [Release checks](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.15-shared-r13/validation/2026-12-26-r13) · [C2P measurements](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/8eff2179ffa8f483def2586bd1c465523cb55685/validation/2026-12-26-c2p) · [Gamepad notes](https://github.com/DrUiD-of-HaCra/SDL12-RTG/blob/8eff2179ffa8f483def2586bd1c465523cb55685/docs/SDL12-gamepads.md)

## SHA-256

    a74ef84fa1fa700dc75b2fe2829803eba4bc69c27b7a1b4baf58fe8ae97b425e  SDL12-RTG_lib.lha
    a442b2151f85344a0b8da155b497457fb81dd0b8150feefa9924ba485e0c5f7a  SDL12-RTG_lib.readme
    68f67ac343268bbe57a36ff434b61b836b6aeb35ff3e02a69f8679060cab1c10  SDL12RTG.library
    da1c542a8e046d1150451df27c31f05df1232c8ced5419b901d25eb15bf6a322  SDL12RTG-soft.library
