# AMMX row blits and WinUAE CE, 29 December 2026

The [SDL RAM workload](../../tests/blits.c) passed in 12 configurations,
each running static and shared clients. Every client checked 480 guarded
blits and all twelve timed buffer hashes matched the [independent host
reference](../../tests/winuae-ammx/verify-blits.py). The hashes cover the
entire backing region used by the workload, including gaps between rows.
See [all RAM samples](ram.csv), [decoder totals](instructions.csv) and
the [local test kit hash](kit.sha256).

## What was exercised

- XRGB to RGB565 packs four pixels. The 32-bit conversion paths shift
  or reverse bytes in pairs. Padded copies process aligned 32-byte blocks.
- Colour keys compare both 16-bit words of a pixel. Key matches leave
  the destination unchanged. The source also contains near matches.
- Surface alpha includes the half-opacity case. Per-pixel alpha covers
  all 256 values for ARGB and RGBA sources and RGBX output. Scalar
  fallbacks include keyed alpha, short spans and incompatible alignments.
- Plain interpreter runs cover standard, optional with the decoder off,
  and optional with the decoder on for both floating-point variants.
  CE runs cover hard-float at 50, 66 and 100 MHz, a second cost at
  100 MHz, soft-float at 100 MHz, and the standard hard-float build at
  100 MHz. Every enabled row workload issued 65,283,276 AMMX instructions
  across both clients and the guest probe, including 745,472 PACK3216.
- Existing [pixel](pixels-hard-enabled-ce100-c1/) and
  [RTG](accelerator-hard-enabled-ce100-c1/) tests passed separately
  at 100 MHz with one issue cycle, including all 65,536 RGB565 values,
  48 fill cases, 14 guarded copies and RTG pixel readback.

## Regression on SDL-allocated surfaces

The [plain 68060 run](regression-hard-enabled/comparison.json) compared the
68020 hard-float static AMMX build with `rtg-baseline`. All 1,910 cases
passed and nine pixel checksums matched. The shared blit client also passed.
The comparator used its usual filenames in a private directory. In that
report `libSDL.a` and `SDLTests-fork` refer to the optional AMMX archive
and its static test client.

The RGB565 path now handles source and destination alignments that need a
four-byte shift. It uses aligned overlapping loads and `VPERM` inside the
row, with scalar pixels at the edges. The [decoder](regression-hard-enabled/counters.txt)
recorded 3,196,576 packs. Subtracting the shared client's 372,736 leaves
2,823,840, matching 37 passes of 480 rows with 159 groups of four pixels.
The regression times use host wall time and are separate from the CE samples.

## One sample per configuration

Times are integer guest milliseconds for **four** padded 640x480 RAM
blits in the static hard-float client. There is no RTG submission in this
table. Standard and AMMX columns use the same WinUAE CE profile with
the specified clock. C1 and C2 charge one or two cycles per AMMX
instruction respectively.

| Operation | Standard 100 MHz | AMMX 50 MHz C1 | 66 MHz C1 | 100 MHz C1 | 100 MHz C2 |
| --- | ---: | ---: | ---: | ---: | ---: |
| XRGB to RGB565 | 1133 | 135 | 132 | 127 | 135 |
| XRGB to BGRX | 642 | 318 | 308 | 298 | 317 |
| Colour key | 590 | 598 | 577 | 556 | 598 |
| Surface alpha 128 | 1269 | 427 | 413 | 397 | 427 |
| Per-pixel alpha | 2799 | 1296 | 1246 | 1194 | 1296 |
| Padded copy | 60 | 138 | 134 | 129 | 138 |

Padded copies took longer under this model. The relative order of the
colour-key results changed with the assumed issue cost. Repeat on the same
physical board before selecting paths by performance.

## Limits of this comparison

The [private decoder](../../tests/winuae-ammx/README.md) runs inside
WinUAE 6.0.2's 68060 interpreter with JIT and MMU disabled. IPC confirmed
real speed, frequency and CPU, memory and blitter cycle-exact flags. The
emulator labels its loop `~cycle-exact`. The 68080 flag was synthetic.
The private probe restores it and never ships in the board kit.

For enabled CE runs, the additional virtual time equals
`floor(issued * cost * 512 * 3546895 / frequency_Hz)` in WinUAE units.
The clock calculation retains fractions between instructions. For example,
the 100 MHz C1 workload added 1,185,550,977 units. The same instruction
count added 2,371,101,954 units under both 50 MHz C1 and 100 MHz C2.
The stock CPU's separate integer unit was 32, 24 and 16 at the three
settings. Its timing and the memory delays are unchanged. This distinction
matters for comparisons with older 68k tests.

There is no calibrated 68080 pipeline, dual-issue model, Apollo cache or
board memory model here. These are functional results and sensitivity
measurements for the stated simulation. Native speed remains unverified.
