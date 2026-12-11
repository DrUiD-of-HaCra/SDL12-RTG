SDL 1.2 static library for RTG Amigas (1.2.14-r2)

Link a GCC nix20 client with lib/libSDL.a and the supplied include drawer.
For example, from the extracted SDL12-RTG drawer on the build host:

  m68k-amigaos-gcc -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude src/examples/cursor-warp.c lib/libSDL.a -lm -o cursor-warp

Rebuild the library from src with build.ps1 -DevRoot C:\Ami\dev.
Run Examples/cursor-warp from AmigaShell. The static module-info example
also needs the r2 SDL12RTG.library installed in LIBS:.

The Examples drawer contains grab-iconv, cursor-warp, workbench-window,
gamma-ramp and module-info. Set Stack 1048576 before running them.
See RELEASE.txt for changes and the experimental software gamma warning.
License and original credits are in COPYING and CREDITS.
