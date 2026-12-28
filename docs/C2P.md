# Measuring chunky-to-planar conversion on AGA in SDL 1.2.15

## Development build after r13

The [comparison of converters inside SDL_Flip](../validation/2026-12-26-aga-r14/) uses one executable, seven screen sizes and five samples per mode. SDL reads `SDL_AMIGA_C2P` at initialization.

- The default `bm` path supports the 68020 and later, including rectangle updates. It converts a full-width strip in one call and narrower blocks one row at a time. For a partial word, the driver converts 32 pixels into a local array and merges the selected bits with the existing contents of each of the eight planes.
- `Set SDL_AMIGA_C2P bm_040` selects a second loop on the 68040 and 68060. Kalms’s original code reads ahead at offsets 32 and 48 from the start of the block. The adaptation skips those reads in the last block and uses `bm` for a single block. It needs no padding after the pixel buffer.
- `Set SDL_AMIGA_C2P system` selects the graphics.library reference path. If a window obscures a single-buffered screen, SDL uses the RPort and system clipping. Double buffering requires a fully visible window during the swap.

After building the SoftFloat library, repeat the runs for both processors from the project directory.

```powershell
.\tests\build-c2p.ps1 -Phase after
foreach ( $cpu in @( '68040', '68060' ) )
{
    foreach ( $phase in @( 'bm', 'bm_040' ) )
    {
        .\tests\run-classic.ps1 -Profile C2P -Cpu $cpu -MHz 50 -Phase $phase
    }
}
```

## Integration in r13, 26 December 2026

[Results at widths of 320 and 640 pixels](../validation/2026-12-26-c2p/README.md) · [Before integration](../validation/2026-12-26-c2p/before.csv) · [SDL_Flip comparison](../validation/2026-12-26-c2p/comparison.csv)

Both static and shared builds, with FPU or SoftFloat, included an [adaptation of Kalms’s routine](../video/amigaos/SDL_aga_kalms.s). It used both `c2p1x1_8_c5_bm` loops for planes with no row padding. The code accepts arguments on the GCC stack, starts at (0, 0) and needs no scratch buffer. Reads end at the last 32-pixel block. In r13 the `bm_040` variant with read-ahead was available only in the benchmark.

The [AGA driver](../video/amigaos/SDL_aga.c) used the converter for full updates from a contiguous 8-bit buffer with a width divisible by 32. It checked window visibility with the layer locked and waited for the blitter before writing. Where the layout or visibility prevented direct writes, it used graphics.library. Run `Set SDL_AMIGA_C2P system` before initialization to force system conversion or `Unset SDL_AMIGA_C2P` to restore the default at the next launch.

## First test before integration

[Raw logs, emulator settings and SHA-256 hashes](../validation/2026-12-25-c2p/) · [Timings in ms](../validation/2026-12-25-c2p/timings.csv)

## Results from 25 December 2026

All six converters passed image checks on four CPU models in both modes. For writes to the screen, `c2p1x1_8_c5_bm` had the lowest median in all eight comparisons. The following results come from the earlier test at maximum emulator speed.

The table shows median milliseconds per frame from a repeat run with a single WinUAE instance. WCP means `WriteChunkyPixels`. The columns from Flip through bm_040 measure screen writes. The last column divides Flip time by on-screen bm time.

| CPU | Mode | Flip | WCP | bm | bm_040 | bm Fast | bm Chip | Copy to Chip | Flip / bm |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 68020 | 320×200 | 13.57 | 13.25 | 4.14 | 5.01 | 4.50 | 4.32 | 0.24 | 3.28× |
| 68020 | 320×256 | 15.73 | 16.76 | 5.34 | 6.55 | 5.60 | 5.63 | 0.29 | 2.95× |
| 68030 | 320×200 | 14.46 | 14.40 | 5.00 | 5.78 | 4.78 | 4.79 | 0.42 | 2.89× |
| 68030 | 320×256 | 19.46 | 19.73 | 6.53 | 7.79 | 7.43 | 8.41 | 0.56 | 2.98× |
| 68040 | 320×200 | 13.83 | 13.52 | 4.68 | 4.85 | 4.84 | 4.82 | 0.26 | 2.95× |
| 68040 | 320×256 | 17.49 | 17.05 | 6.11 | 6.34 | 6.14 | 6.25 | 0.32 | 2.86× |
| 68060 | 320×200 | 15.03 | 14.12 | 5.29 | 5.72 | 5.59 | 6.00 | 0.26 | 2.84× |
| 68060 | 320×256 | 19.73 | 19.72 | 7.19 | 7.77 | 7.78 | 7.45 | 0.32 | 2.74× |

Another emulator was running during the first pass. The [additional 68020 log](../validation/2026-12-25-c2p/classic-C2P-68020/separate-planes.log) records non-contiguous planes at 320×200. The second started 142,728 bytes after the first and the third started 8,000 bytes after the second. Both `bitmap` variants displayed the image correctly. The planes were contiguous in the repeat run. The table and CSV exclude the first pass.

## Configuration

Four WinUAE profiles ran the same static `C2PBench` linked with `libSDL-68020-soft.a`. All used AGA, Kickstart 3.1, 2 MiB Chip RAM, 128 MiB Z3 Fast RAM, `cpu_speed=max`, `cachesize=0` (JIT disabled), `cycle_exact=false` and `gfxcard_size=0`. EClock ran at 709,379 Hz. Compare methods within a given emulator run. These figures cannot represent a physical accelerator’s clock speed or a real Amiga’s Chip RAM bandwidth.

The client used `-mcpu=68020 -msoft-float -mcrt=nix20`. The converters use integer operations. At startup, `___initlibraries` checks `AFB_68881` before clearing FPCR and FPSR with two `fmove.l` instructions. The 68020 and 68030 profiles used `fpu_model=0` and reported `AttnFlags` of `0003` and `0007` respectively. The 68040 and 68060 profiles had the FPU enabled.

## What the client checks

- `screen` times a full 320×200 or 320×256 frame on a private 8-bit AGA screen. It compares `SDL_Flip`, `WriteChunkyPixels` alone and direct writes by `bm` and `bm_040`. Each screen test includes `WaitBlit` and excludes image generation, palette changes and vertical synchronization.
- `fast` times conversion and output to Fast RAM to approximate the cost of conversion without Chip RAM access.
- `chip` times conversion directly into a separate Chip RAM buffer. The `copy` test moves an existing planar image from Fast to Chip RAM with eight `memcpy` calls. This is a separate operation. Adding `fast` and `copy` times would give a misleading estimate of direct conversion.
- The test buffers have 40 bytes per row and 10,240 bytes between plane starts. In 200-line mode the test also checks that the gaps remain untouched. The `normal` variants require a regular layout and run only on controlled buffers. The `bitmap` variants read the plane addresses and `BytesPerRow` from the system `BitMap` structure.
- Each series starts by clearing the destination and running one warm-up conversion. Before and after timing, the client compares every row in all eight planes against a reference computed bit by bit. It also checks 33 `ReadPixel` samples on screen or guard bytes at both ends of a buffer. A deterministic generator gives every method identical pixels. SDL uses its own Fast RAM buffer.
- Five series alternate the order of methods. Each runs for at least 50 ms according to `ReadEClock` or until it reaches 512 frames. Each `TIME` log entry gives height, method, destination, series number, frame count and elapsed ticks. The CSV reports the median, minimum and maximum of the per-series mean frame times.

## Sources and limitations

In the [Legal section](https://github.com/Kalmalyzer/kalms-c2p/blob/d8ecf79a3325615305dd800ae7704b518e0d9dda/readme.txt#L43-L56), Mikael Kalms placed the files outside `others/` in the public domain, allowing modification, redistribution and commercial use. The test uses only `normal/c2p1x1_8_c5_{gen,030,030_2,040}.s` and `bitmap/c2p1x1_8_c5_{bm,bm_040}.s`. Only the benchmark client linked the original routines.

- The adapter calls the regular `_init` for linear variants and skips `_smcinit`. Assembly fixes the plane size. The `030_2` variant needs an extra scratch buffer.
- Some loops read ahead. The test reserves 64 extra bytes after the source and raises `CHUNKYYMAX` to 258 for the scratch buffer.
- The `bitmap` variants require a width divisible by 32, an X position divisible by 8 and contiguous input rows. Direct writes bypass system layers and clipping. These results cover fully visible frames. The original implementation needed a system fallback for arbitrary rectangles, row pitches and window layouts.

## Reproducing the test

Run the following in PowerShell from the project root with Git on PATH and the SDL machine prepared by `tests/run-tests.ps1`. The `Amiga SDL FORK TEST C2P` profile uses its own DH0 copy in `dev/sdl-c2p-machine`.

```powershell
git clone https://github.com/Kalmalyzer/kalms-c2p.git build/kalms-c2p
git -C build/kalms-c2p checkout --detach d8ecf79a3325615305dd800ae7704b518e0d9dda
.\build.ps1 -SoftFloat
.\tests\build-c2p.ps1
foreach ( $cpu in @( '68060', '68020', '68030', '68040' ) )
{
    .\tests\run-classic.ps1 -Profile C2P -Cpu $cpu
}
python tests/compare_c2p.py
```

On an Amiga with AGA, AmigaOS 3.1, Fast RAM and a 68020 or later, copy `build/c2p/C2PBench` and run it from AmigaShell. Save the CPU model, clock rate, memory type, cache settings and expansion hardware configuration with the log.

```text
Stack 1048576
Set SDL_VIDEODRIVER AGA
C2PBench >RAM:C2P.log
Unset SDL_VIDEODRIVER
```
