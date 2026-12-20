SDL12-RTG r8 can swap two fullscreen bitmaps on classic AmigaOS. The new `hw-sprites` example shows which RTG modes support page flipping. The `yuv-play` example displays a test pattern or plays raw I420 video.

**Shared library 1.9**

Quit clients using the old library and copy `Libs/SDL12RTG.library` to `LIBS:`. Restart the system if the previous version is still resident. Version 1.9 keeps the existing vector offsets. Use the SDK and import archive from `SDL12-RTG_lib.lha` for new builds.

Both packages include source and fifteen AmigaShell examples. They target AmigaOS 3.x on a 68020 or later with FPU and CyberGraphX or Picasso96.

## Changes in r8

- SDL_Flip can exchange two Intuition screen bitmaps on exact-size
  fullscreen LUT8 and BGRA32 displays. No final frame blit is needed.
- Hardware sprites use the same bitmap format as the SDL drawing
  surface. This fixes incorrect colours on RGB16PC displays.
- Opaque blits between matching RGB565 hardware bitmaps can use RTG
  acceleration even on a byte-swapped display.
- Indexed hardware fills stop at the edge of the requested rectangle.
- Changing fullscreen modes releases the previous screen buffers and
  clears stale hardware palette flags.
- SDL_WM_ToggleFullScreen preserves software surfaces and pixels when
  switching between compatible true-colour RTG formats.
- SDL_GetVideoInfo reports total VRAM in KiB for the active Picasso96
  board when available. Zero means unknown.
- The CGX driver now distinguishes hardware bitmap blits from software
  transfers in the reported acceleration flags.
- SDL_SoftStretch samples the source directly, reuses repeated rows
  in RAM and speeds up equal-width and double-width scaling.
- Packed YUV overlays maintain row spacing when doubled inside a
  larger display surface.
- RGB24 overlays respect byte order and row padding on 68k.
- Indexed displays show the luma of planar and packed YUV overlays
  using a greyscale palette.
- SDL_strupr and SDL_strlwr convert strings in place.
- SDL_uitoa, SDL_ltoa, SDL_ultoa, SDL_lltoa and SDL_ulltoa work with
  the GCC nix20 runtime, including minimum signed values.
- SDL12RTG.library 1.9 appends six vectors. SDL_uitoa uses SDL_ultoa.
  Existing vectors keep their offsets.
- The hw-sprites example shows 32 moving sprites and prints the
  actual hardware, acceleration and page-flip flags.
- The yuv-play example generates a pattern or plays raw 160x120 I420
  video at a target rate of 25 frames per second.

## Choosing a display mode

Run Examples/hw-sprites in a window, add --full for a single hardware
buffer or --double to request two fullscreen pages. Check SDL_DOUBLEBUF
in the returned flags. Windows and RGB16PC screens use a single buffer.
For direct CPU writes, lock each frame, read the current pixels and
pitch, then unlock before SDL_Flip. Redraw the full page. The next
writable page may still contain the frame from two flips ago.

At 640x480x32, presentation alone took 52.48 us with a hardware blit
and 9.44 us with page flipping. Including a copy from an application
buffer gave 661.82 and 600.24 us. At 320x200x8 the single hardware
buffer presented faster, 3.70 us against 10.07 us.

These are API timings from WinUAE, 68060 + FPU, 16 MiB JIT, Picasso96,
RTG vsync off. The programs target 68020 + FPU. The tests omit game
logic and do not predict frame rates on physical Amigas. See
MEASUREMENTS.txt in the source tree for both JIT configurations.

## Using AHI

Configure AHI unit 0. Start at low volume. AHI uses signed 8-bit or
signed big-endian 16-bit samples. Pass NULL for the obtained spec if
you want SDL to convert your PCM samples. Keep callback data alive
until SDL_CloseAudio returns. Release SDL_LockAudio before closing.

## Experimental software gamma

**Keep gamma at 1.0 in production games.** A custom true-colour ramp makes
the CPU correct every updated pixel on every presentation, even when
the application sets the ramp only once. Use custom ramps for testing.
Software gamma is unavailable with page flipping.

[Development blog](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r8/) | [WinUAE validation](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.14-shared-r8/validation/2026-12-20-r8)

## SHA-256

    ed62809172bf30c4d5b2ee433c818bca1dac7c0dbb4cf81e31ab7483fd6f5969  SDL12-RTG_lib.lha
    4ac2f896b110f88c4e070ef2cf8ccddaedd528622ba74c86afe6ce6281c0bd3e  SDL12-RTG_lib.readme
    8f77b3b4b26fad088f3f532c12a2f8c94ab90a1b59118c308afbea5dac4be8c1  SDL12RTG.library
