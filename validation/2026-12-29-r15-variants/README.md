# SDL 1.2.15-RTG r15 test archives

The two [ZIP checksums](SHA256SUMS.txt) identify local builds. See the [installation instructions](../../tests/variants-readme.txt), [CPU manifest](CPU-files.txt) and [AMMX manifest](AMMX-files.txt). The resident has revision 1.16. The vector file remains byte-identical to r14 (f0ca5d7).

## Changes

- Pack two big-endian XRGB pixels into RGB565 with paired word operations on a 68020 or later.
- Retain byte strides on odd rows and use scalar byte accesses for odd addresses.
- Unroll color-key loops and the general RGBX alpha loop. Keep the 128-opacity path unchanged.
- Merge consecutive AGA tiles into full spans or bands when the clipped rectangles share an entire edge in scan order.
- Supply separate 020, 030, 040 and 060 builds with FPU and SoftFloat options.
- Supply the optional AC68080 AMMX builds in a separate archive.

## Functional checks

- The [RTG run](rtg/comparison.json) on WinUAE 68060 with JIT disabled covered the default 020 FPU build. The standard runner reached its five-minute limit while the shared tests were in progress. The guest continued. The original checks after completion passed, including 1,910 regression cases, nine matching pixel hashes, static and shared API tests, window updates, audio, threads and input. The regular in-tree static build and the isolated archive build have different object paths and different archive hashes.
- [Package runs](runs/) used the unpacked files and headers. Each of the ten combinations was linked both statically and through its own import archive. Each of the 20 clients verified 480 guarded blits and 12 RAM hashes. Each client also passed 27 additional RGB565 byte-stride cases. On r14 the first case failed on both 040 and 060. The original conversion divided byte skips by the pixel size, discarding the remainder.
- The private WinUAE 6.0.2 interpreter ran the standard builds at maximum speed with JIT, MMU and the AMMX decoder disabled. The hard builds used a 68882 on 020/030 or the corresponding 040/060 FPU. Soft builds ran without an FPU. The four AMMX blit clients ran on the private 060 interpreter with the synthetic CPU flag and decoder enabled. The separate stride invocation ran after the flag was restored. Four additional AMMX pixel clients checked all 65,536 RGB565 colors and 48 guarded fills. The decoder and its probe are excluded from the packages.
- The [020 Soft](ce/shared/68020-14/) and [060 FPU](ce/shared/68060-50/) runs installed the selected file as LIBS:SDL12RTG.library and checked the unmodified r14 aga-check program against the [r14 manifest](../2026-12-26-r14/archives/shared.sha256). Both the existing and freshly linked AGA clients passed.

## Same-clock comparison

The [raw results](comparison.csv) compare the r14 Soft library from the release ZIP with Soft/libSDL_020.a in the CPU kit. Both used the same tests and the local [WinUAE timing build](../2026-12-29-winuae-integer/README.md) at commit 9ee46179 with PAL AGA, CPU and memory CE, JIT and MMU disabled. The final build also passed on a 14 MHz 020 and a 50 MHz 030. The benchmark uses the common 020 code on every CPU. It does not rank compiler targets.

| Workload | 040/50 r14 | 040/50 r15 | 060/50 r14 | 060/50 r15 |
| --- | ---: | ---: | ---: | ---: |
| 640x480 XRGB to RGB565, four RAM blits (ms) | 392 | 280 | 319 | 245 |
| 640x480 color key, four RAM blits (ms) | 184 | 172 | 165 | 152 |
| 640x480 per-pixel alpha, four RAM blits (ms) | 1809 | 1797 | 833 | 820 |
| AGA 20 adjacent tiles, one 320x64 update (ms) | 22.78 | 6.21 | 22.33 | 5.91 |

The AGA values divide elapsed guest time by the number of submitted batches. Full-screen timings remained similar. Readback checked gaps, clipping, obscured windows and alternating pages. Small differences in alpha times are inconclusive. The earlier isolated 32-to-565 slowdown used a different baseline and host timing. Its cause is still uncertain. These are emulated results. Physical boards, including Vampire and PiStorm, have not been benchmarked here.

## Recheck

Run `python -B validation/2026-12-29-r15-variants/verify.py` from the project root. It verifies the logs, binary identities and RAM reference hashes, checks local ZIP files when present and regenerates comparison.csv. To rebuild both test archives use `./tests/build-variants.ps1` from PowerShell in the project root.
