# SDL12-RTG r15 distribution checks

Amiga Zip and LhA created the two distributions. Amiga UnZip and LhA extracted them into an empty directory on the private WinUAE test machine. All six commands, including the two Version checks, returned zero. Both default residents report 1.16.

- [Static ZIP](archives/static.sha256) contained 969 files.
- [Shared LHA](archives/shared.sha256) contained 923 files.
- Every extracted file matched its staged SHA-256. All named CPU and AMMX binaries matched the [tested kits](../2026-12-29-r15-variants/README.md).
- Each distribution contains 20 programs for the 020 FPU build and 20 for the 020 SoftFloat build.

## Tests after extraction

The [68060 with FPU](hard/) and [68020 without FPU](soft/) ran in WinUAE with AGA, RTG disabled and JIT off. Each profile used the matching default 020 build. Each profile.txt records the launch settings, including the RTG size that the live IPC query did not report. The Soft run also returned 404 for fpu_model. Its launch profile specifies fpu_model=0 and all four AGA programs report AttnFlags=0003. The shared tests loaded the extracted resident as LIBS:SDL12RTG.library on the private system disk.

- The packaged static and shared aga-check programs passed on both profiles.
- Four fresh clients built from the extracted aga.c, headers and matching static or import archives also passed. All eight AGA logs include the tile and gap checks.
- The gamepad probes recorded the lowlevel.library status. These logs do not establish physical gamepad operation.

The [earlier validation](../2026-12-29-r15-variants/README.md) covers the 1,910 regression cases, nine pixel hashes, 20 variant clients and timing comparisons. AMMX ran on a private decoder. These results describe emulation. No physical Vampire or PiStorm measurements are included.

See the [distribution hashes](../../release/r15-SHA256SUMS.txt) for the upload files.
