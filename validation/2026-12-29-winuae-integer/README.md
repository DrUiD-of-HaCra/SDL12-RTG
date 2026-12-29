# WinUAE integer timing on the 68040 and 68060

These are local measurements of the non-MMU CE interpreter on branch `timing/040-060-integer`. The branch starts from WinUAE [3268f986](https://github.com/tonioni/WinUAE/commit/3268f9864e405e4286c5cd1b5a5ae0e9dae4a684) through the earlier [cache pacing change](https://github.com/DrUiD-of-HaCra/WinUAE/commit/1da75e1075159b61b03b62536254d81881039da0).

| Build label | Commit in the WinUAE fork | Change |
| --- | --- | --- |
| muldiv | a8d91231 | Use the configured clock for integer multiply and divide in multiplier mode. |
| integer | ddf2968b | Apply separate execution estimates for word and long multiply and divide on each CPU. |
| shifts | 9ee46179 | Account for the 040 register shifts and rotations with immediate and register counts. |

## Results

All 17 instruction runs passed the arithmetic checks. The four AGA runs passed all seven display modes. The table gives estimated guest clocks per operation at 50 MHz, rounded to two decimals. The first comparison uses the [multiply and divide probe](integer-results/comparison.csv). The last three rows use the [extended probe](shift-results/comparison.csv).

| Register operation | 040 muldiv | 040 integer | 040 shifts | 060 muldiv | 060 integer | 060 shifts |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| MULU.W | 2.99 | 13.97 | 13.97 | 2.99 | 1.98 | 1.98 |
| MULS.W | 2.99 | 15.95 | 15.95 | 3.00 | 1.98 | 1.98 |
| DIVU.W | 4.98 | 26.91 | 26.91 | 4.98 | 21.93 | 21.93 |
| DIVU.L | 1.00 | 43.89 | 43.89 | 1.00 | 37.83 | 37.83 |
| LSL.L #1,Dn | — | — | 2.00 | — | — | 1.00 |
| LSL.L Dm,Dn | — | — | 2.99 | — | — | 1.00 |
| ROXL.L Dm,Dn | — | — | 5.97 | — | — | 1.00 |

At PAL ×8 the first 060 shifts run had control samples of 6814, 6260 and 8067 EClock ticks. Subtracting the median biased the one-clock estimates down to 0.89–0.91. A [separate repeat](shift-repeat/comparison.csv) produced 0.99–1.00 with a control median of 6315. Both runs are retained.

### AGA presentation

Median time in guest milliseconds for one SDL_Flip at 50 MHz, five samples per mode. The same C2PBench executable ran with `SDL_VIDEODRIVER=AGA` and `--flip` throughout. The measurements include memory traffic and presentation. See [all seven modes](shift-c2p/comparison.csv).

| Mode | 040 integer | 040 shifts | 060 integer | 060 shifts |
| --- | ---: | ---: | ---: | ---: |
| 320×200 | 18.15 | 19.29 | 18.42 | 18.46 |
| 640×480 | 100.92 | 107.30 | 101.21 | 101.24 |

## Reproduce the comparison

- Build the fork with the generated CPU sources for that commit. These runs used x64 Release, MSVC v145, Windows SDK 10.0.26100.0, PAL AGA, Workbench 3.1, real speed, CPU, memory and blitter CE, both caches enabled, MMU and JIT disabled. Per-run `emulator.txt` records live settings. The clock labels x8, pal8 and 50 mean multiplier 8, explicit 28,375,160 Hz and explicit 50,000,000 Hz.
- Build `tools/amiga-integer-timing.c` from ddf2968b for IntegerTiming and 9ee46179 for ShiftTiming with `m68k-amigaos-gcc -m68040 -O2 -mcrt=nix20`. Use the same guest binary for both sides of each comparison. Run in Fast RAM with a 1 MiB stack. Each loop has a warm-up and three timed samples of 25,000 groups of eight dependent instructions, SUBQ and BPL. Multiply and divide use 15 and 1. Shifts use count 1.
- Each estimate is `1 + (median_ticks - control_median_ticks) * cpu_hz / (709379 * 200000)`. The control uses ADDQ.L and is normalized to one clock. Clock conversion and guest interrupts affect the estimates. The check allows the larger of 0.25 clocks and 4% for the newly modeled operations.
- Run `python -B compare.py` in this directory to check the logs, profiles, binary identity across manifests, and CSVs. The original host and guest binaries were checked against their SHA-256 manifests during collection. They are excluded from this archive.

## Model limits

- The [M68040 user manual](https://www.nxp.com/docs/en/reference-manual/MC68040UM.pdf#page=305) gives separate address calculation and execution timings in section 10.6. This change uses base execution times. It omits address calculation interlocks, indexed addressing penalties and detailed pipeline behavior. The existing memory model still handles memory accesses.
- The [M68060 user manual](https://www.nxp.com/docs/en/data-sheet/MC68060UM.pdf#page=312) gives execution times in tables 10-9 and 10-13. The model uses the 22-clock upper bound for word division. Early exits and superscalar pairing remain unmodeled. The register shift path retains the one-clock cache estimate on the 060.
- The generator changed only cpuemu_24.cpp. Static checks covered 66 multiply/divide and 48 shift/rotate handlers. The timed shift probes cover long register operations. Byte and word shifts, memory operands and exception timing have no direct measurements here.
- These results check the emulator against its selected estimates. Real processor timing still requires measurements on physical hardware.
