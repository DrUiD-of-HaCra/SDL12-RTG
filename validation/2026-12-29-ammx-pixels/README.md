# RGB565 conversion and rectangle fill, 29 December 2026

All 20 client executions passed in the [private WinUAE 6.0.2 interpreter](../../tests/winuae-ammx/README.md).
The CPU model was 68060, with JIT and MMU disabled and a 32 MiB RTG board.
Hard-float used the 68060 FPU. Soft-float ran with the FPU off.
The optional builds were run twice using the same binaries. Control runs
kept the original Exec flags and disabled the decoder. Enabled runs used
the synthetic 68080 flag inside the private guest. Standard runs used
the ordinary SDL libraries with no AMMX routines.

| Workload | Hard-float static and shared | Soft-float static and shared |
| --- | --- | --- |
| Standard pixels | [PASS](pixels-hard-standard/) | [PASS](pixels-soft-standard/) |
| AMMX pixels, control | [PASS](pixels-hard-control/) | [PASS](pixels-soft-control/) |
| AMMX pixels, enabled | [PASS](pixels-hard-enabled/) | [PASS](pixels-soft-enabled/) |
| RTG and copies, control | [PASS](accelerator-hard-control/) | [PASS](accelerator-soft-control/) |
| RTG and copies, enabled | [PASS](accelerator-hard-enabled/) | [PASS](accelerator-soft-enabled/) |

## Checks

- [pixels.c](../../tests/pixels.c) compares the full output with an independent
  scalar reference for every RGB565 value and 32 more cases covering odd
  widths, row padding and alignment. The target uses BGRX byte order with
  zero low bits and a zero X byte.
- The 48 fill cases cover zero and nonzero colours at 8, 16, 24 and 32 bits,
  clipping, unaligned starts, tail bytes, short rows and protected borders.
  The 24-bit path stays scalar. Whole-frame results are checked again after
  the two timed loops.
- [accelerator.c](../../tests/accelerator.c) verified 320x200 RTG output at
  16 and 32 bits via ReadPixelArray, 14 guarded copies and the aligned RAM
  loop. Each enabled run recorded eight fill broadcasts and 223,968 extra
  stores after subtracting the copy pairs. Each screen-sized fill skipped
  one 32-byte block for scalar alignment and tail handling.
- The [host test](decoder-test.txt) checked instruction decoding, examples
  from the AC68080 manual and rejection of unsupported forms. The separate
  guest probe checks LOAD and STORE and restores the Exec flags.

## Pixel instruction totals

The two enabled pixel runs each recorded the following counts across the
static client, the shared client and the three probe copies.

| LOAD | STORE | UNPACK1632 | PAND | VPERM |
| ---: | ---: | ---: | ---: | ---: |
| 3 | 14,006,271 | 3,517,878 | 7,035,756 | 7,064,714 |

The correctness cases contribute 36,278 four-pixel groups. The two fixed
RAM workloads contribute another 3,481,600 groups. Each group uses two
masks, two byte permutations and two stores. Extra permutations prepare
the channel mask or duplicate a fill colour. The runner checks each count.

[RAM timings](ram.csv) are total guest milliseconds for 32 iterations at
320x200 and 16 iterations at 640x480. They exclude RTG presentation.
The interpreter uses placeholder instruction timing. These samples cannot
establish an AC68080 speedup. Run the matching standard and AMMX
`pixels-static` programs on a physical Vampire to measure it.

The [hardware kit hash](kit.sha256) identifies the local test ZIP. The
client and library hashes recorded here were matched against files read
back from that archive. The private emulator and synthetic flag probe are
excluded from the hardware kit.
