# WinUAE 68040 clock scaling in the non-MMU CE interpreter

The [fork change](https://github.com/DrUiD-of-HaCra/WinUAE/commit/1da75e1075159b61b03b62536254d81881039da0) extends the [68060 cache timing estimate](https://github.com/tonioni/WinUAE/pull/753) to a 68040 with a selected clock. It preserves the previous 68040 fallback if neither a frequency nor an integer multiplier is configured. The estimate checks for pending fractional charges so that an instruction with an explicit charge does not receive another estimated charge.

The [reference build](https://github.com/tonioni/WinUAE/commit/3268f9864e405e4286c5cd1b5a5ae0e9dae4a684) came from the WinUAE development branch on 28 December 2026. Both builds identify as WinUAE 6.1.1 public beta 0. Both use the x64 Release configuration, MSVC v145 and Windows SDK 10.0.26100.0. The optional SDL AMMX decoder is absent from both builds.

## Results

All 22 runs completed the seven AGA modes. At 50 MHz the patched 040 and 060 both took 5.42 ms in the ADD loop. Times below are medians in guest milliseconds. A slash separates the reference result from the patched result. See [comparison.csv](comparison.csv) for all modes and the division loop.

| Profile | ADD loop (ms) | Cache loop (ms) | Flip 320x200 (ms) | Flip 640x480 (ms) |
| --- | ---: | ---: | ---: | ---: |
| 68020 / 14 MHz | 42.03 / 43.19 | n/a | 71.90 / 71.33 | 342.02 / 342.01 |
| 68030 / 33 MHz | 19.56 / 22.26 | n/a | 30.92 / 31.16 | 157.05 / 157.37 |
| 68030 / 50 MHz | 12.47 / 11.74 | n/a | 21.05 / 21.14 | 113.37 / 113.47 |
| 68040 / 25 MHz | 19.18 / 10.83 | 72.95 / 40.18 | 35.77 / 25.95 | 195.05 / 142.43 |
| 68040 / 50 MHz | 19.16 / 5.42 | 76.90 / 20.08 | 35.75 / 18.50 | 194.64 / 101.22 |
| 68060 / 50 MHz | 5.42 / 5.42 | 20.08 / 20.13 | 18.48 / 18.47 | 101.26 / 101.23 |
| 68060 / 66 MHz | 4.11 / 4.11 | 15.16 / 15.16 | 16.10 / 16.23 | 92.04 / 91.63 |
| 68060 / 100 MHz | 2.72 / 2.72 | 10.09 / 10.09 | 14.73 / 14.82 | 85.66 / 85.63 |
| 68040 / default | 19.36 / 19.18 | 82.75 / 71.35 | 35.67 / 35.77 | 194.83 / 194.98 |
| 68040 / multiplier 8 | 19.38 / 9.54 | 71.65 / 35.43 | 35.83 / 23.93 | 194.59 / 135.93 |
| 68040 / 28.37516 MHz | 19.16 / 9.54 | 72.63 / 35.56 | 35.64 / 23.82 | 194.58 / 135.70 |

The 68040 at 25 and 50 MHz took about the same time in the reference ADD loop. With the change, doubling the configured clock approximately halved the loop time. On PAL, 8 times the 3,546,895 Hz chipset clock gives 28,375,160 Hz. The two ways of specifying this clock produced similar timings for the patched cache-only loop. Explicitly charged instructions such as DIVU.W still use the existing integer cycle unit, including its separate multiplier adjustment. The patched DIVU loop took 78.00 ms at multiplier 8 and 148.99 ms at the equivalent explicit frequency. That discrepancy remains open.

The existing 68060 estimate and the 68020 and 68030 execution paths are unchanged. Interrupts, background tasks and timer call overhead affect the measurements. The 030 ADD and default 040 cache samples show run-to-run variation even on unchanged code paths. The independent ADD loop and the individual samples in the log files help show that variation.

## How to reproduce

- Use the sources linked above and the same compiler for both builds. Set PAL AGA, Kickstart 3.1, 2 MiB Chip RAM, 128 MiB Z3 Fast RAM and no RTG. Set CPU speed to real, JIT and MMU off and CPU, memory and blitter cycle-exact options on. Set CPU compatible mode on and enable the data cache where supported. The 020 and 030 profiles ran without an FPU. The other profiles used the matching FPU. Confirm the settings at runtime. The CPU log reports approximate cycle-exact mode.
- Set one clock option per run. Use the MHz values in the table or leave both clock fields unset for the default case. For the two equivalent PAL cases, select multiplier 8 or set the frequency to 28375160 Hz. Keep each profile identical across the two executables.
- On 040 and 060, run [Cache-Timing](https://github.com/DrUiD-of-HaCra/WinUAE/blob/1da75e1075159b61b03b62536254d81881039da0/tools/amiga-68060-cache-timing.c) first. It warms each loop, then records three samples using ReadEClock. The cache-only loop runs one million instructions. The second loop includes 800,000 DIVU.W instructions. The build used `m68k-amigaos-gcc -m68040 -O2 -mcrt=nix20`. Both versions of the probe source produced identical binaries.
- On each CPU run the same [C2PBench client](../../tests/c2p-modes.c) with `SDL_VIDEODRIVER` set to `AGA` and the `--flip` option. The [independent probe](../../tests/c2p-modes-call.s) repeats 32 dependent ADD.L instructions and one DBRA 8,192 times. The client measures five samples of this probe and five SDL_Flip calls per mode. It checks all eight planes and sampled screen pixels before timing. The seven modes cover 320x200 through 640x512. The clock frequency was 709,379 Hz in each run.
- Each result directory contains guest output, live IPC readings, CPU mode and SHA-256 hashes. The client manifest is [here](C2PBench-SHA256SUMS.txt). Use the same guest executable across the two builds. Earlier 6.0.2 measurements used a different SDL archive. These comparisons use fresh runs for both sides.
- Recheck the logs from the SDL repository root with `python -B validation/2026-12-29-winuae-68040/compare.py`. The verifier also accepts a directory containing the stock and patched result folders.

## Scope

The estimated cost is one CPU clock per otherwise uncharged instruction when a clock is selected. WinUAE batches four of these instructions. No new per-opcode latencies, pipeline, cache-miss or bus model is introduced. The 040 and 060 can give very similar values at the same frequency. Physical CPU performance and instruction-level cycle accuracy remain unverified. SDL_Flip includes presentation and memory traffic, so its time need not scale in inverse proportion to the CPU clock. No guest OS, ROM, disk image or machine-specific profile is included.
