In the WinUAE 68060 JIT test, updating 64 adjacent tiles was 4.3 times as fast as in r6. Separated tiles took 5% longer.

Quit clients using the old library, copy `SDL12RTG.library` to `LIBS:` and restart the applications. The LHA includes the SDK and thirteen examples.

Run `Examples/update-tiles` in AmigaShell to try the new window update path.

## Changes in r7

- SDL_UpdateRects joins consecutive rectangles in a software window
  when their union is a single strip. Complete rows can join too.
- The window path clips updates to the client area and skips empty
  rectangles. Pixels between separated tiles keep their old colours.
- Indexed window updates reuse a valid 8-to-32-bit colour mapping
  across multiple rectangles.
- The 68k palette loop expands 32 indices per iteration.
- Indexed blits to 32-bit surfaces process tightly packed rows as one
  block when neither surface has padding.
- Examples/update-tiles draws a moving band on a checkerboard and
  submits the changed tiles once per frame.
- The window-updates test reads back displayed pixels at 8, 16 and
  32 bpp. Use --bench to time five update patterns.
- The rtg-blit test checks conversions over 65535 pixels with padding
  on either surface and with tightly packed rows.
- SDL12RTG.library is now 1.8. The public headers and library vectors
  are unchanged from r6.

## Window updates

Submit neighbouring tiles in row order in one SDL_UpdateRects call.
On a 320x200 indexed window, 64 adjacent 8x8 tiles took 10.50 us in
r7 and 45.21 us in r6. With three pixels between tiles, the same
call took 46.44 us in r7 and 44.24 us in r6. A full window update
took 114.68 us in r7 and 126.31 us in r6.

These are medians of four passes per implementation in one WinUAE
window, using the 68060 profile, 16 MiB JIT and a 32-bit Workbench.
The test used 68020 + FPU code. It timed SDL_UpdateRects alone.
Game frame rates and physical Amiga performance remain unmeasured.

## Using AHI

Configure AHI unit 0. Start at low volume. AHI uses signed 8-bit or
signed big-endian 16-bit samples. Pass NULL for the obtained spec if
you want SDL to convert your PCM samples. Keep callback data alive
until SDL_CloseAudio returns. Release SDL_LockAudio before closing.

## Experimental software gamma

Keep gamma at 1.0 in production games. A custom true-colour ramp makes
the CPU correct every updated pixel on every presentation, even when
the application sets the ramp only once. Use custom ramps for testing.

[Development blog](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r7/) | [WinUAE validation](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.14-shared-r7/validation/2026-12-19-r7)

## SHA-256

    34981187663cd2a65936c77f7ef3c2d5cb398c311bd049f728616682d7eff25a  SDL12-RTG_lib.lha
    d340560ecc6859d29ed2c92d538096991ca148efd1d81a1415eea86889d5fe95  SDL12-RTG_lib.readme
    ff578de1a5dffd2d5a87f5b1884b9e42811ccee15fd5a466dbfbaee2fe1e48ef  SDL12RTG.library
