SDL12-RTG 1.2.15 r13 local release checks, 26 December 2026
==========================================================

The static ZIP has 928 files and the shared LHA has 872. Each includes
20 programs for the FPU build and 20 for SoftFloat. Native Amiga Zip,
UnZip and LhA created and extracted the archives. Each file matched its
staging SHA-256. Version reported 1.14 for both resident libraries.
The shared vector definition matches r12 byte for byte.

Clean rebuild from the extracted ZIP
------------------------------------

The static archive, libGL.a, import archive and resident matched the
originals byte for byte for both 68020 FPU and SoftFloat. The eight
digests in rebuild.sha256 use paths relative to the source drawer.

WinUAE 6.0.2 with AmigaOS 3.1 and JIT disabled
----------------------------------------------

- cpu/ contains the pre-packaging RTG regression with the 68060 profile,
  FPU, Picasso96, emulated CD32 input and the new 1.14 resident.
  The fork passed 1910 cases and matched nine baseline pixel checksums.
  The gamepad tests used synthetic USB class states.
- hard/ uses a 68060 with FPU and AGA. soft/ uses a 68020 without an FPU
  and AGA. Each boot used the appropriate resident extracted from the LHA.
- aga-* logs come from the extracted examples. linked-* clients were
  rebuilt with the extracted headers, sources and corresponding static
  or import archive. Both sets verified palette, pixels, clipping, mode
  changes, a covering window, restored contents and SDL shutdown.
- The probe logs record controller discovery without a USB class.
- See ../2026-12-26-c2p/ for timing conditions and limitations.
  No physical hardware results are claimed.
