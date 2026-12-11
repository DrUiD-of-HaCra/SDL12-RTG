SDL 1.2 shared library for RTG Amigas (1.2.14-shared-r2)

SDL12RTG.library 1.3 and the matching GCC nix20 import archive implement
SDL 1.2.14. In the extracted SDL12RTG-shared drawer, use AmigaShell:

  Copy Libs/SDL12RTG.library LIBS:
  Stack 1048576
  Examples/cursor-warp

Build a client on the cross-compiler host using the supplied SDK:

  m68k-amigaos-gcc -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/examples/cursor-warp.c SDK/lib/libSDL12RTG.a -lm -o cursor-warp

Rebuild the resident and import archive from SDK with
build.ps1 -Shared -DevRoot C:\Ami\dev. Use the GCC stack calling convention.

The Examples drawer contains grab-iconv, cursor-warp, workbench-window,
gamma-ramp and module-info. Set Stack 1048576 before running them.
See RELEASE.txt for changes and the experimental software gamma warning.
License and original credits are in COPYING and CREDITS.
