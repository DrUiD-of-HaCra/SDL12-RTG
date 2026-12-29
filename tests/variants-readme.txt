SDL 1.2.15-RTG r15 test build for AmigaOS 3.1+
================================================

Choose one variant
------------------

The CPU archive contains 020, 030, 040 and 060 builds. Select the matching
CPU or the general 020 build. The AMMX archive is separate. Use it only
on an AC68080 with AMMX support. AMMX uses 68020 C code and optional
68080 assembly. The runtime flag can be overridden by software. Check
your core first. Native Vampire performance is unverified.

Choose FPU for a suitable working FPU or Soft for software floating point.
Match the client's floating point ABI and runtime. A 68030, 68LC040 or
68LC060 without a working FPU needs Soft. Use Soft/020 on an unknown
classic configuration with at least a 68020. The compilers target the
named CPU. The labels do not imply a measured speedup on every board.

Shared library
--------------

1. Quit all SDL12RTG clients. Back up LIBS:SDL12RTG.library.
2. Copy ONE selected resident to LIBS: under its original runtime name.
   From the unpacked CPU archive, for a 68040 with an FPU, use

       Copy FPU/SDL12RTG_040.library LIBS:SDL12RTG.library

   From the AMMX archive, for a supported core without an FPU, use

       Copy Soft/SDL12RTG_AMMX.library LIBS:SDL12RTG.library

3. Restart to unload any old resident. Check Version LIBS:SDL12RTG.library
   FULL. The expected version is 1.16. Restore the backup and restart if
   necessary. The suffix identifies the download only. Programs still open
   SDL12RTG.library. Do not copy all variants to LIBS: or use SDL.library.
4. Existing compatible shared programs use the replacement on next load.
   Keep the same floating point ABI. Developers link the corresponding
   libSDL12RTG_040.a directly, or rename it to libSDL12RTG.a in a private
   SDK library directory for -lSDL12RTG. Substitute your own suffix.

Static library
--------------

Use the selected file directly on the linker command line or copy it to
your private SDK as libSDL.a for -lSDL. Rebuild and relink your program.
Replacing a resident does not affect a statically linked executable.
For example, after unpacking the CPU archive, compile a local client with

    m68k-amigaos-gcc -mcpu=68030 -msoft-float -mcrt=nix20 -ISource/include -ISource/include/SDL client.c Soft/libSDL_030.a -lm -o client

For MiniGL clients use the matching libGL_SUFFIX.a as libGL.a. MiniGL
requires RTG and the appropriate system libraries. The headers are in
Source/include. Do not mix the static SDL archive with the import archive.

Changes since r14
-----------------

- Convert XRGB to RGB565 in pairs and retain non-pixel byte pitches.
- Unroll color-key and per-pixel alpha loops on classic 68k.
- Combine adjacent AGA updates without extending them across gaps.
- Supply named CPU and AMMX files with matching import archives.
- Add an optional AMMX path for padded copies and rectangle fills.
- Add optional AMMX conversion, color-key and alpha routines.

Source and license
------------------

See COPYING and Source/CREDITS. Build from Source on the AmigaDev Windows
setup with PowerShell using .\tests\build-variants.ps1. The FPU and Soft
directories contain distinct builds. Verify files against SHA256SUMS.txt.
These are local test archives. Timing results in an emulator do not
establish speed or compatibility on physical hardware.
