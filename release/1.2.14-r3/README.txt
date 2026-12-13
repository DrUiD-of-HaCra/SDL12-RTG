SDL 1.2 static library for RTG Amigas (1.2.14-r3)

Development blog
https://druid-of-hacra.github.io/sdl12-rtg/

Changes in r3
-------------

Tests with applications and games revealed several display issues.
This release fixes them in SDL.

- Correct 32-bit colours. SDL now reports the channel order used by the
  Picasso96 bitmap, so applications using SDL_MapRGB or the surface
  masks display red and blue correctly on a BGRA Workbench.
- Faster 32-bit updates. At the default gamma, full frames, partial
  updates and window repaints avoid an extra red/blue conversion.
- Faster 8-bit and 16-bit presentation on a 32-bit Workbench. When SDL
  converts a software surface for display, SDL_Flip now converts each
  frame once. This saves a second pass over every pixel.
- Faster 16-bit windows. A dedicated RGB565 to BGRX conversion reduces
  CPU work and preserves all 65,536 colours.
- Faster 16-bit fullscreen transfers. On RGB16PC screens, Picasso96
  handles byte order while transferring RGB565 software surfaces.

Both library builds passed 320x256 display tests in 8, 16 and 32 bits
per pixel, in windows and fullscreen. All pixels matched after SDL_Flip
and SDL_UpdateRect on an emulated 68060 with JIT disabled.

Linking a static client
-----------------------

Link a GCC nix20 client with lib/libSDL.a and the supplied include drawer.
For example, from the extracted SDL12-RTG drawer on the build host:

  m68k-amigaos-gcc -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude src/examples/cursor-warp.c lib/libSDL.a -lm -o cursor-warp

Rebuild the library from src with build.ps1 -DevRoot C:\Ami\dev.
Run Examples/cursor-warp from AmigaShell. The static module-info example
also needs SDL12RTG.library 1.4 installed in LIBS:.

The Examples drawer contains grab-iconv, cursor-warp, workbench-window,
gamma-ramp and module-info. Set Stack 1048576 before running them.
See RELEASE.txt for changes and the experimental software gamma warning.
License and original credits are in COPYING and CREDITS.
