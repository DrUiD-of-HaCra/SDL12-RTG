# Kalms conversion in SDL 1.2.15 for AGA, 26 December 2026

[Original results](before.csv) · [Before and after](comparison.csv) · [Integration notes](../../docs/C2P.md) · [Client source](../../tests/c2p-modes.c)

The Kalms converter sped up `SDL_Flip` by a factor of 2.16 to 3.63 across 56 WinUAE comparisons. The selected `bm` variant was considerably faster than `bm_040` on the 68020 and 68030. It reads only bytes within the frame, including at the end of the image.

**68040 and 68060 timing limits.** WinUAE 6.0.2 reported the requested clock rates, but an independent control loop took almost the same time at 25, 50, 66 and 100 MHz. Use these rows to check correctness and compare the two paths in the emulator. They cannot predict performance on boards at those frequencies. The 68030 measurements responded to clock changes. The 68020 test used one profile with Fast RAM. All figures come from the emulator.

## Presentation time after integration (ms)

| CPU | Profile MHz | 320×200 | 320×240 | 320×256 | 640×256 | 640×400 | 640×480 | 640×512 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 68020 | 14 | 61.73 | 73.85 | 78.53 | 156.17 | 245.03 | 293.80 | 314.02 |
| 68030 | 33 | 27.75 | 33.33 | 35.97 | 79.90 | 118.56 | 147.16 | 159.56 |
| 68030 | 50 | 19.06 | 23.51 | 25.29 | 56.25 | 82.59 | 103.67 | 112.28 |
| 68040 | 25 | 35.67 | 43.29 | 46.41 | 105.39 | 156.44 | 194.51 | 210.29 |
| 68040 | 50 | 35.67 | 43.31 | 46.44 | 105.37 | 156.48 | 194.21 | 210.48 |
| 68060 | 50 | 35.62 | 43.31 | 46.64 | 105.37 | 156.43 | 194.44 | 210.24 |
| 68060 | 66 | 35.68 | 43.44 | 46.55 | 105.36 | 156.51 | 194.44 | 210.24 |
| 68060 | 100 | 35.79 | 43.27 | 46.43 | 105.35 | 156.40 | 194.65 | 210.24 |

## Presentation throughput after integration (frames per second)

Throughput is 1,000 divided by the median time in milliseconds. It excludes game logic, drawing in RAM, vertical synchronization and the wait for both fields to appear on a physical display in interlaced modes.

| CPU | Profile MHz | 320×200 | 320×240 | 320×256 | 640×256 | 640×400 | 640×480 | 640×512 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 68020 | 14 | 16.2 | 13.5 | 12.7 | 6.4 | 4.1 | 3.4 | 3.2 |
| 68030 | 33 | 36.0 | 30.0 | 27.8 | 12.5 | 8.4 | 6.8 | 6.3 |
| 68030 | 50 | 52.5 | 42.5 | 39.5 | 17.8 | 12.1 | 9.6 | 8.9 |
| 68040 | 25 | 28.0 | 23.1 | 21.5 | 9.5 | 6.4 | 5.1 | 4.8 |
| 68040 | 50 | 28.0 | 23.1 | 21.5 | 9.5 | 6.4 | 5.1 | 4.8 |
| 68060 | 50 | 28.1 | 23.1 | 21.4 | 9.5 | 6.4 | 5.1 | 4.8 |
| 68060 | 66 | 28.0 | 23.0 | 21.5 | 9.5 | 6.4 | 5.1 | 4.8 |
| 68060 | 100 | 27.9 | 23.1 | 21.5 | 9.5 | 6.4 | 5.1 | 4.8 |

## Presentation time before integration (ms)

| CPU | Profile MHz | 320×200 | 320×240 | 320×256 | 640×256 | 640×400 | 640×480 | 640×512 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 68020 | 14 | 201.67 | 242.45 | 259.99 | 524.89 | 806.70 | 978.36 | 1048.10 |
| 68030 | 33 | 90.51 | 108.38 | 116.16 | 239.97 | 363.95 | 446.01 | 479.86 |
| 68030 | 50 | 69.27 | 83.81 | 90.10 | 190.01 | 284.14 | 351.71 | 380.05 |
| 68040 | 25 | 82.77 | 100.27 | 107.37 | 227.69 | 346.69 | 423.91 | 456.07 |
| 68040 | 50 | 83.20 | 100.39 | 107.09 | 228.03 | 346.72 | 424.00 | 456.04 |
| 68060 | 50 | 83.37 | 100.41 | 107.24 | 228.00 | 346.65 | 424.17 | 456.13 |
| 68060 | 66 | 83.21 | 100.31 | 107.32 | 228.06 | 346.40 | 424.09 | 455.74 |
| 68060 | 100 | 82.84 | 100.40 | 107.28 | 228.01 | 346.62 | 424.24 | 455.82 |

## SDL_Flip speedup

Each value is the median time before integration divided by the median time afterwards. A value of 3 means the operation took one third as long.

| CPU | Profile MHz | 320×200 | 320×240 | 320×256 | 640×256 | 640×400 | 640×480 | 640×512 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 68020 | 14 | 3.27 | 3.28 | 3.31 | 3.36 | 3.29 | 3.33 | 3.34 |
| 68030 | 33 | 3.26 | 3.25 | 3.23 | 3.00 | 3.07 | 3.03 | 3.01 |
| 68030 | 50 | 3.63 | 3.57 | 3.56 | 3.38 | 3.44 | 3.39 | 3.38 |
| 68040 | 25 | 2.32 | 2.32 | 2.31 | 2.16 | 2.22 | 2.18 | 2.17 |
| 68040 | 50 | 2.33 | 2.32 | 2.31 | 2.16 | 2.22 | 2.18 | 2.17 |
| 68060 | 50 | 2.34 | 2.32 | 2.30 | 2.16 | 2.22 | 2.18 | 2.17 |
| 68060 | 66 | 2.33 | 2.31 | 2.31 | 2.16 | 2.21 | 2.18 | 2.17 |
| 68060 | 100 | 2.31 | 2.32 | 2.31 | 2.16 | 2.22 | 2.18 | 2.17 |

## Clock scaling check

The table shows the median of five runs of a tight loop with 262,144 dependent integer additions. This checks whether the emulator responds to the clock setting. It cannot convert elapsed time to actual MHz.

| CPU | Profile MHz | Loop before (ms) | Loop after (ms) |
|---|---:|---:|---:|
| 68020 | 14 | 38.66 | 40.43 |
| 68030 | 33 | 17.36 | 17.59 |
| 68030 | 50 | 10.43 | 10.58 |
| 68040 | 25 | 19.16 | 19.18 |
| 68040 | 50 | 19.16 | 19.18 |
| 68060 | 50 | 19.17 | 19.18 |
| 68060 | 66 | 19.16 | 19.16 |
| 68060 | 100 | 19.18 | 19.16 |

## Method

- The private Amiga SDL FORK TEST C2P profile used Workbench 3.1, PAL AGA at 8 bits per pixel, 2 MiB Chip RAM, 128 MiB Z3 Fast RAM, no RTG and JIT disabled. Settings included `cpu_speed=real`, `cpu_frequency` in Hz and enabled `cpu_cycle_exact`, `cpu_memory_cycle_exact` and `blitter_cycle_exact`. Each `emulator.txt` records the IPC readings. The 020 and 030 profiles ran without an FPU.
- AmigaDev GCC 16 built the static C2PBench client for the 68020 with `-O2 -msoft-float -mcrt=nix20`. Both builds used the same client source and original benchmark routines. Subdirectories contain SHA-256 hashes for the sources, library and client. The earlier build used the Soft library saved on 25 December. The later one used the library with the integrated converter.
- Before integration, the client measured the old `SDL_Flip` and two original routines that wrote directly to the screen. After integration it measured the new `SDL_Flip` including layer handling. Both builds waited for the blitter to finish. Warm-up verified every byte of the eight planes and sampled 33 pixels with `ReadPixel`. The client then timed five full frames per method and mode using `ReadEClock` at 709,379 Hz. The test image repeated 16 distinct rows vertically.
- Each TIME line in `C2PBench.log` gives width, height, method and five timings in ticks. The CSV columns `bm_ms` and `bm_040_ms` refer to the original routines. The `flip_after_ms` column measures the integrated SDL path.
- The host script encountered a temporary lock on `finished.txt` after the 68020/14 run with the integrated converter. The run had a `DONE` marker, complete results ending in `PASS C2P`, a configuration readback and matching checksums. The script now retries reads after an I/O error.

## Additional checks

- [Forcing system C2P in the same binary](classic-C2P-68030-50-system/C2PBench.log) on the 68030/50 profile took 69.11 ms at 320×200 and 352.77 ms at 640×480. Restoring the default reduced those times to 19.06 and 103.67 ms respectively. Repeat the check with `tests/run-classic.ps1 -Profile C2P -Cpu 68030 -MHz 50 -Phase system`.
- [AGA without RTG](classic-AGA/) on a 68060 with FPU and [Soft with AGA forced](classic-Soft/) on a 68020 without FPU passed static and shared tests with both default and system conversion. Tests covered the palette, pixels, rectangles, mode changes, a second window covering part of the image and restoration after it closed. These correctness tests used `cpu_speed=max` with JIT disabled. The Soft profile also passed 1,910 regression cases and nine pixel checksum comparisons against the baseline.
- The [file hashes](SHA256SUMS.txt) cover both local test kits. Rebuilding the extracted Classic sources reproduced both static libraries, both import archives and both resident libraries byte for byte. The C2P kit includes the standalone executable tested after integration, its sources and instructions for running on hardware.

## Reproducing the results

Check out the Kalms revision specified in the [guide](../../docs/C2P.md). Pass the pre-integration Soft archive as `-Library` when building the earlier client. The later build requires a library exporting `_SDL_AGAKalms`.

```powershell
.\tests\build-c2p.ps1 -Phase before -Library build/c2p-before/libSDL-68020-soft.a
.\build.ps1 -SoftFloat
.\tests\build-c2p.ps1 -Phase after
foreach ( $phase in @( 'before', 'after' ) )
{
    foreach ( $item in @( '68060-50', '68060-100', '68020-14', '68030-33', '68030-50', '68040-25', '68040-50', '68060-66' ) )
    {
        $cpu, $mhz = $item.Split( '-' )
        .\tests\run-classic.ps1 -Profile C2P -Cpu $cpu -MHz $mhz -Phase $phase
    }
}
python tests/compare_c2p_modes.py
```

Check the archived data with `python tests/compare_c2p_modes.py validation/2026-12-26-c2p`. On a physical PAL Amiga with AGA and Fast RAM, copy just `build/c2p-after/C2PBench` and use AmigaShell to compare both paths in the same library. Record the board, actual clock speed, memory, cache settings and operating system alongside the logs.

```text
Stack 1048576
Set SDL_VIDEODRIVER AGA
Set SDL_AMIGA_C2P system
C2PBench --flip >RAM:system.log
Unset SDL_AMIGA_C2P
C2PBench --flip >RAM:kalms.log
Unset SDL_VIDEODRIVER
```
