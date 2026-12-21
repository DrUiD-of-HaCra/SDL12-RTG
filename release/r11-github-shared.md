SDL 1.2.15-RTG brings the Amiga port to SDL 1.2.15. Shared clients keep the r10 ABI. Check `SDL_GetWMInfo(&info) == 1` before using the native window handle.

**Shared library 1.12**

Quit clients using the old library and copy `Libs/SDL12RTG.library` to `LIBS:`. Restart the system if the previous version is still resident. Use the SDK and import archive from `SDL12-RTG_lib.lha` for new builds.

Both packages include source and seventeen AmigaShell examples. They target AmigaOS 3.x on a 68020 or later with FPU and CyberGraphX or Picasso96.

## Changes in r11

- SDL_VERSION and SDL_Linked_Version now report SDL 1.2.15.
- SDL12RTG.library 1.12 keeps the r10 vector table and stack ABI.
- Blits within a software surface handle overlap in both directions.
- Joystick event handlers check control indices before writing state.
- SDL_JoystickOpen reports allocation failures.
- A pending resize follows the last requested size even when the
  window returns to its original dimensions.
- The mouse range follows the new size.
- Timers start before video and audio and shut down after them.
- SDL_DisplayFormatAlpha preserves BGRA channel order on BGRX displays.
- GCC byte swaps use the classic 68k path on supported targets.
- SDL_GetWMInfo returns -1 for an incompatible version, 0 when no
  window is available and 1 on success.
- The regression suite includes tests/migration.c.

## Upgrading from r10

Initialize info.version with SDL_VERSION(&info.version) and check
SDL_GetWMInfo(&info) == 1 before using the window handle. An r10
shared client built with the 1.2.14 headers and import library
obtained a valid handle with resident library 1.12 in WinUAE.

The static and shared builds passed the migration tests. The main
suite passed 1910 cases and matched nine pixel checksums. One Wazp3D
cycle run stalled for an unknown reason. Both retries completed.

## Trying MiniGL

  Stack 1048576
  Examples/minigl auto
  Examples/minigl blit
  Examples/minigl-cube
  Examples/minigl-cube bench

Press Esc to close the interactive cube. The benchmark reports draw,
swap and total loop times in milliseconds. These are client timings.
They include no guarantee that the display has finished each frame.

Use SDL_MapRGBA on the overlay. Respect the surface pitch even on a
16-bit display. SDL_Flip updates the whole overlay. Finish the frame
with one SDL_GL_SwapBuffers call. Classic uses RGBA4444 textures.
On Wazp3D an immediate GL read before swap can miss the last tile.
The full image test reads the native window after presentation.

GL requires a compatible minigl.library in LIBS: with dispatch ABI 5
and at least 840 bytes in the table. MiniGL Classic 29.1 needs Warp3D.
MiniGL 29.0 is too old. No third-party 3D drivers are included.

The example requests 320x200, 16 bpp, a 16-bit depth buffer and double
buffering. In auto mode the client logs any failure to create a GL mode
and calls SDL_SetVideoMode again for software rendering. Discard old
surface pointers. Release textures before switching modes, then resolve
functions and recreate textures after each new GL context.

## Driver observations

- With Classic 29.1 and Wazp3D the depth test worked. The driver
  returned zero for depth and double buffering. SDL reports these
  attributes as unavailable when Classic returns zero.
- For coloured triangles with vertex arrays, use a texture as shown
  in the example. A constant colour alone gave white on Wazp3D.
- QuarkTex NG 1.2 beta 2 reported 24 depth bits and no double buffer.
  The visible frame lagged by one swap in both display modes. The
  first swap left the background visible in the RGB sequence test.
- These observations are from WinUAE 6.0.2 x64, 68060 with FPU,
  16 MiB JIT and Picasso96. Physical hardware remains untested.

## Using AHI

Configure AHI unit 0. Start at low volume. AHI uses signed 8-bit or
signed big-endian 16-bit samples. Pass NULL for the obtained spec if
you want SDL to convert your PCM samples. Keep callback data alive
until SDL_CloseAudio returns. Release SDL_LockAudio before closing.

## Experimental software gamma

Keep gamma at 1.0 in production games. A custom true-colour ramp makes
the CPU correct every updated pixel on every presentation, even when
the application sets the ramp only once. Use custom ramps for testing.
Software gamma is unavailable with page flipping.

[Development blog](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r11/) | [WinUAE validation](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.15-shared-r11/validation/2026-12-21-r11)

## SHA-256

    4ed46b13894981f7cfeccd28553f3e8bdff1fbaf115454234c6fd304d4d0aeba  SDL12-RTG_lib.lha
    40df983db2d4f8f597b3f006d9f45db18f0672772caf927ce09b01a636e8c1de  SDL12-RTG_lib.readme
    fdc4a0dc342d11103264c9dcb6e2050b904644baed1a92a30e7bc42273b936fc  SDL12RTG.library
