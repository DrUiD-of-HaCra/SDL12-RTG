Quit clients using the old library, copy `SDL12RTG.library` to `LIBS:` and restart the applications. The LHA includes the SDK and twelve examples.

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

[Development blog](https://druid-of-hacra.github.io/sdl12-rtg/) | [WinUAE validation](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.14-shared-r6/validation/2026-12-17-r6)

## SHA-256

    6e8af63d116f9cd68321e5406e0065d12ec4d930cf79207e882c7fc68d751379  SDL12-RTG_lib.lha
    5b584579a50c1950635813b0f56e8ab1f81687e99efd9cf5c0a2969366067408  SDL12-RTG_lib.readme
    e807cc3cde7acd3626291897e43690803d94c3288242d1f5bccf569b6998fe4e  SDL12RTG.library
