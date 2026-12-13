RGB565 blit and DruidFire packed rotozoomer, 13 December 2026
===========================================================

- WinUAE 68060/FPU, ~100 MHz profile, cpu_speed=max, cpu_throttle=-580,
  JIT off. Workbench 800x600 BGRA32, 320x256 software clients. Native
  fullscreen modes were LUT8 and RGB16PC. Clients targeted 68020 + FPU.
- The diagnostic uses the DruidFire build 91 rotozoomer, Presenter and
  SDL_UpdateRect. Each run opened the mode in a new process in one
  emulator session. It rendered one warmup and 20 measured, identical
  poses using EClock. The last pose was read from the RTG window.
- For the SDL comparison, both clients used the existing DruidFire
  packing loop. Only the statically linked library changed. For the
  application comparison, both paths used the revised r3 library. The
  CSV stores each run and the SHA-256 of its full 81,920-pixel readback.
- RTG images matched byte for byte within each depth, across both
  presentation paths and display modes. The observed sets of colours
  also matched the rotozoomer texture after RGB332 or RGB565 quantization.
- The SDL regression checks every RGB565 input and all BGRX output bits
  in an offset blit, including unchanged border pixels and padded rows.

Mean milliseconds per frame, 2 runs x 20 frames per variant

Mode           SDL     Application          Render   Present   Combined
16 window      prior   pack                  11.43    107.01     118.45
16 window      r3      pack                  10.08     18.78      28.86
16 window      r3      direct                10.17     15.29      25.45
 8 window      r3      pack                  10.13     11.72      21.86
 8 window      r3      direct                10.62      5.94      16.56
16 fullscreen  r3      pack                  10.90      7.97      18.87
16 fullscreen  r3      direct                 9.75      3.69      13.44
 8 fullscreen  r3      pack                  16.64     11.29      27.93
 8 fullscreen  r3      direct                20.57      1.06      21.63

Present includes application packing when used, SDL conversion when
required, and RTG upload. Combined covers rendering and presentation.
Window event polling, timing-independent checksums and readback are
outside the measured interval. These are emulator timings.

Fullscreen RGB565 transfer added after the first matrix
-------------------------------------------------------

- A second test alternated SDL_UpdateRect with a direct driver upload
  (A-B-B-A, 20 uploads per run, same 320x256 pattern). Without JIT,
  CGX WriteLUTPixelArray took 9.00 ms in an 8-bit window versus 6.11 ms
  through the existing SDL path. SDL retains its indexed conversion.
- In RGB16PC fullscreen, p96WritePixelArray with RGB565 input took
  2.90 ms versus 3.83 ms for the previous SDL copy with byte swapping.
  The readbacks matched. Results with JIT and without JIT are saved
  separately. The final library selects the P96 route for matching
  fullscreen software modes; gamma, hardware buffers and other bitmap
  formats keep their own presentation paths.
- fullscreen-rotozoomer.csv compares two SDL revisions on the no-JIT
  profile. "new" is the BGRX blitter revision and "final-roto" includes
  the fullscreen change. With direct application rendering, mean present
  time was 3.84 and 3.68 ms, respectively. Drawing plus presentation was
  14.30 and 14.74 ms. This sample establishes no whole-frame speedup from
  the fullscreen SDL change alone. With the final library, application
  packing versus direct rendering took 17.53 versus 14.74 ms combined.
- All eight final fullscreen readbacks matched the earlier full 16-bit
  RGB image. Both regular static and shared regression clients checked
  all 81,920 pixels after a full flip and a 127x59 partial upload.
