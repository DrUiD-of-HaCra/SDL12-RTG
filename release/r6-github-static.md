Relink your application with `libSDL.a`. The ZIP includes the headers, source and twelve AmigaShell examples.

Run `Examples/blit-modes` from the extracted drawer to compare the three sprite draws.

## Changes in r6


- The 68k blitter blends red and blue together when drawing ARGB or
  RGBA sprites onto RGBX surfaces.
- Surface alpha uses the same calculation for XRGB and RGBX sources.
- Surface alpha 128 uses a rounded average. It also works when a
  colour key makes part of a sprite transparent.
- The 68020 and later palette loop expands eight indices at a time
  when drawing an 8-bit surface onto a 32-bit destination.
- Indexed blits now respect row padding when the destination pitch is
  not divisible by four. This fixes shifted rows with and without a key.
- Examples/blit-modes draws three gold discs on a checkerboard. Compare
  colour key, surface alpha 128 and a per-pixel fade from left to right.
- The rtg-blit test checks all 256 alpha values and padded rows. Run
  it with --bench to time RAM blits and window updates separately.
- SDL12RTG.library is now 1.7. Public headers and library vectors are
  unchanged from r5.

## Performance

In WinUAE with a 68060 and JIT off, blending a 640x480 sprite in RAM
took 45.16 ms with per-pixel alpha, down from 70.87 ms in r5. Surface
alpha 128 took 21.03 ms, down from 65.19 ms. These are averages of
two runs per version using 68020 + FPU binaries.

An indexed 320x200 window update took 1.55 ms, down from 1.76 ms.
With JIT enabled, the same update averaged 0.134 ms versus 0.131 ms
in r5. Timings on a physical Amiga will depend on the machine.

A playtest of Roller showed a small overall improvement. The difference
was most noticeable in windowed mode. No frame rate was recorded.

## Using AHI

Configure AHI unit 0. Start at low volume. AHI uses signed 8-bit or
signed big-endian 16-bit samples. Pass NULL for the obtained spec if
you want SDL to convert your PCM samples. Keep callback data alive
until SDL_CloseAudio returns. Release SDL_LockAudio before closing.

## Experimental software gamma

Keep gamma at 1.0 in production games. A custom true-colour ramp makes
the CPU correct every updated pixel on every presentation, even when
the application sets the ramp only once. Use custom ramps for testing.

[Development blog](https://druid-of-hacra.github.io/sdl12-rtg/) | [WinUAE validation](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.14-r6/validation/2026-12-17-r6)

## SHA-256

    47a90cfc8185ba57b7de5e5bacbd46e1e27be2d3a327a1050e6c752a4befd764  SDL12-RTG.zip
    1a3a4065394c7e8b18aece8c01bb44a750ba16e138ef39f7d0774d6aca0d0e51  SDL12-RTG.readme
