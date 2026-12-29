# SDL 1.2.15 on classic Amiga

Test build from 26 December 2026. [Initial tests](../validation/2026-12-25-classic/) · [Measurements after Kalms integration](../validation/2026-12-26-c2p/)

## Choosing a library

| Configuration | Build command | Output |
|---|---|---|
| 68020+ with FPU | `Build.cmd` | `build/libSDL-68020.a` |
| 68020+ with FPU, shared | `Build.cmd -Shared` | `build/shared-68020/` |
| 68020+ without FPU | `Build.cmd -SoftFloat` | `build/libSDL-68020-soft.a` |
| 68020+ without FPU, shared | `Build.cmd -SoftFloat -Shared` | `build/shared-68020-soft/` |

The Soft build has its own object directory and leaves the default `libSDL.a` in the project root untouched. Compile and link clients for machines without an FPU with `-mcpu=68020 -msoft-float -mcrt=nix20`. Check the game’s other dependencies too. Installing the Soft library cannot remove FPU instructions from existing binaries.

Link shared clients with the matching `libSDL12RTG.a`. Copy `SDL12RTG.library` from the same directory to the test system’s `LIBS:`. Both variants use the same name and vector table. Quit all clients before switching builds and restart the system if the previous version remains resident. The `-Install` switch replaces the active SDK variant. Tests use local build products.

## AGA

The driver uses Intuition and graphics.library V40 from AmigaOS 3.1. SDL tries CGX first when RTG modes are available. Otherwise it checks for AGA. On a machine with both, select AGA in AmigaShell before starting the application.

```text
Stack 1048576
Set SDL_VIDEODRIVER AGA
aga-static
Unset SDL_VIDEODRIVER
```

- Call `SDL_SetVideoMode( 320, 200, 8, SDL_FULLSCREEN | SDL_HWPALETTE )`. Set the palette with `SDL_SetColors` and respect `surface->pitch`.
- With one buffer, `SDL_Flip` submits the whole image. `SDL_UpdateRects` clips the requested rectangles. Kalms converts complete words directly into the bitplanes. At each edge the driver masks the changed bits to preserve pixels outside the rectangle. It uses system calls if a window obscures the image or the memory layout is incompatible.
- To request two pages, add `SDL_DOUBLEBUF` and check the returned surface flags. SDL falls back to one page if memory is short or the geometry is incompatible. The application buffer stays in RAM with `SDL_HWSURFACE` clear. AGA supports 8-bit fullscreen video. Windowed video and MiniGL require RTG.
- With two pages, unlock the surface and call `SDL_Flip` to present the frame. After a successful swap, read `surface->pixels` again. The new buffer holds the previous contents of that page. `SDL_UpdateRects` does not present in this mode. If the window is obscured, `SDL_Flip` returns -1 and keeps the buffer for a retry.
- Intuition manages two bitmaps. Once `ChangeScreenBuffer` accepts a swap, the game can immediately draw in RAM. On the next `SDL_Flip`, the driver waits for `dbi_SafeMessage` before writing to the old bitmap and for `dbi_DispMessage` before requesting another swap. Closing the screen or changing modes drains both messages. The [r14 measurements](../validation/2026-12-26-r14/README.txt) report game loop throughput. At 320×200 the extra page takes about 64,000 bytes of Chip RAM and another 64,000 bytes for the application buffer. At 640×400 each grows to 256,000 bytes. System structures require additional memory.
- PAL and NTSC tests cover 320×200, 319×199 with a pitch of 320, interlaced 640×400 and mode changes. They verify the ColorMap, RPort colour indices and actual bitmap swaps. The [r14 development results](../validation/2026-12-26-aga-r14/) come from WinUAE.

Mikael Kalms’s default `c2p1x1_8_c5_bm` converter supports eight independent bitplanes. It requires a fully visible window, a screen width divisible by 32, packed rows and an image origin of (0, 0). The driver locks the layer while checking visibility and converting pixels.

Run `Set SDL_AMIGA_C2P bm_040` in AmigaShell before SDL initialization to select the 040/060 variant. The 020 and 030 keep using `bm`. Use `Set SDL_AMIGA_C2P system` to force system conversion or `Unset SDL_AMIGA_C2P` to restore the default at the next launch. The [C2P measurements](C2P.md) explain the profiles and emulator limits.

## SDL 1.2 games on AGA

The [game tests](../validation/2026-12-26-games-rtg/) use two MIT-licensed programs by Jason Pepas, [Snake](https://gist.github.com/cellularmitosis/6e54ea6d0965bff16ac947c19bc06d3c) and [Gravity](https://gist.github.com/cellularmitosis/3249c675314c97f97e60ea6546f21354). With `-Fetch`, the script downloads only the specified C files to `build/aga-games`. You can also place them there manually as `snake.c` and `gravity.c`. The script checks their SHA-256 hashes before compiling.

```powershell
.\tests\build-aga-games.ps1 -Fetch
.\tests\build-aga-games.ps1 -SoftFloat
.\tests\run-classic.ps1 -Profile AGA -Games
.\tests\run-classic.ps1 -Profile AGA -Games -SoftFloat
python tests/compare_aga_games.py
```

The [test client](../tests/aga-games.c) uses both games’ initialization, update and drawing functions in 8-bit fullscreen AGA modes at 320×200 and 640×400. It sets the playfield size and queues repeatable turns and clicks through SDL. After four warm-up frames, it times 48 iterations of input, game logic, drawing and presentation with the original frame limiter disabled. Only two-page runs include page swap waits. The client samples RPort pixels and compares image checksums for both variants on the four warm-up frames and the last frame. It also checks that the game received the requested number of pages.

**Gravity without an FPU.** In a control run, a simple `float` multiplication stalled before `SDL_Init`. For the Gravity test alone, the `-SoftFloat` script defines `GAME_SOFT_DOUBLE` to use `double` for coordinates, arithmetic and trigonometry. This leaves the SDL API and the downloaded source unchanged. The two profiles therefore cannot compare the cost of identical hardware and software floating-point operations.

## PiStorm and Vampire

Both use the common 68k path. SDL can copy a rectangle with contiguous rows in one operation. For native Workbench RGB565 → BGRX conversion, the two source-byte lookup tables occupy 2 KiB in total and leave the low bits of each component zero. Choose Soft if you are unsure about the FPU. The [RTG results](../validation/2026-12-26-games-rtg/rtg.csv) separate copy time, presentation time and the combined operation.

Use the standard library on PiStorm. The optional `-AMMX` build targets Vampire systems with AMMX and goes into a separate directory. It checks bit 10 of `ExecBase->AttnFlags` as described in the [VControl documentation](https://github.com/flype44/VControl/blob/master/DOCUMENTATION.md) before enabling AMMX. Software can change that flag, so confirm that the core supports AMMX first. Packed copies take the standard path when the bit is clear, either buffer lacks 8-byte alignment or the copy is smaller than 128 bytes. It copies 32-byte blocks and uses `SDL_memcpy` for the tail. Overlapping regions on the same surface retain SDL’s separate overlap handling.

The experimental AMMX build requires a core with all instructions in the [test kit notes](../tests/classic-readme.txt). The SDL software paths include the following operations.

- RGB565 to BGRX uses four pixels per group on rows of at least 32 pixels with both addresses aligned to eight bytes. The two tables handle other rows and the final one to three pixels. The unused byte and low colour bits stay zero.
- `SDL_FillRect` repeats an 8-, 16- or 32-bit pixel in 32-byte blocks. A scalar prefix aligns the stores. Each span needs at least 128 bytes after alignment. Contiguous rows form one span. Clipped rows with a pitch divisible by eight can be filled independently. The 24-bit path stays scalar.
- XRGB to RGB565 uses `PACK3216` for groups of four pixels on rows of at least 32 pixels. If the source is four bytes off an eight-byte boundary after aligning the destination, `VPERM` assembles pairs from overlapping loads inside the row. Scalar code handles the edges.
- Opaque 32-bit conversions shift or reverse channel order in pairs. Colour-key blits compare both 16-bit halves of each key and preserve matching destination pixels.
- Per-surface and per-pixel alpha target RGBX output from XRGB/ARGB and RGBX/RGBA. Surface alpha 128 uses rounded byte averages. Combined colour key and alpha retain the scalar path.
- Padded copies use an aligned middle section of at least 128 bytes per row when both pointers can be aligned together. Overlapping self-blits retain SDL's overlap handler.

Run `blits-static` in the matching directories to check these cases. The [row blit results](../validation/2026-12-29-ammx-blits/README.md) include ordinary and cycle-exact WinUAE profiles. CE uses a configurable AMMX issue cost on the 68060 interpreter. Only physical hardware can establish the speedup on a particular Apollo core.

Run `pixels-static` in the matching standard and AMMX drawers to compare RAM fills and conversion. The test verifies all RGB565 colours, clipped fills, padding and tails. It reports total milliseconds for 32 frames at 320x200 and 16 frames at 640x480. See the [functional test results](../validation/2026-12-29-ammx-pixels/README.md).

After building the standard variants as described below, add the Vampire test kit with these commands.

```powershell
.\build.ps1 -AMMX
.\build.ps1 -AMMX -Shared
.\build.ps1 -AMMX -SoftFloat
.\build.ps1 -AMMX -SoftFloat -Shared
.\tests\build-classic.ps1 -AMMX
.\tests\build-classic.ps1 -AMMX -SoftFloat
.\tests\run-classic.ps1 -Profile V4 -AMMX
.\tests\run-classic.ps1 -Profile Soft -AMMX
python tests/package-classic.py --ammx
```

The `build/SDL12-Accelerators-test.zip` archive contains [instructions for testers](../tests/classic-readme.txt), standard FPU and Soft directories and their AMMX equivalents. To compare builds on a board, run the static clients in the matching directories. Look for `aligned 320x200x32` and the following `ram` measurement. Record the core version, mode, clock speed and memory type.

The PiStorm3, PiStorm4B and V4 profiles borrow only `cpu_throttle` from local approximations. WinUAE uses a 68060 with FPU, JIT disabled, Workbench 3.1, P96 and a 32-bit BGRA screen. These runs test client behaviour at different CPU speeds. They cannot validate the 68080 core, Emu68, ApolloOS or board drivers.

`accelerator-static` and `accelerator-shared` read pixels from the RPort and report the format, masks and pitch. Each measurement uses a separate loop lasting at least 400 ms. Divide milliseconds by frames. The `ram` loop copies between two surfaces in RAM. The `present` loop times `SDL_Flip`. The `copy+present` loop copies and calls `SDL_Flip` in the same iteration. The timings exclude game logic and the wait for physical display.

## Reproducing the tests

Run these commands in PowerShell from the project directory with AmigaDev GCC 16 and the private SDL test machine.

```powershell
.\build.ps1
.\build.ps1 -Shared
.\build.ps1 -SoftFloat
.\build.ps1 -SoftFloat -Shared
.\tests\prepare-baseline.ps1 -SoftFloat
.\tests\build-tests.ps1 -Shared
.\tests\run-tests.ps1 -Shared
.\tests\build-classic.ps1
.\tests\build-classic.ps1 -SoftFloat
foreach ( $profile in @( 'AGA', 'Soft', 'PiStorm3', 'PiStorm4B', 'V4' ) )
{
    .\tests\run-classic.ps1 -Profile $profile
}
.\tests\run-classic.ps1 -Profile AGA -NTSC
.\tests\run-classic.ps1 -Profile AGA -SoftFloat
python tests/package-classic.py
```

With `-SoftFloat`, the baseline script builds both variants of the tagged source. The Soft test requires the FPU bits in AttnFlags to be clear, final PASS markers, 1,910 regression cases and nine matching pixel checksums. The AHI probes use silence and count callback invocations. Results go to `tests/results/classic-*` and the kit to `build/SDL12-Classic-test.zip`.
