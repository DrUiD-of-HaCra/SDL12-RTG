# RTG surface benchmark

The [Amiga client](surface-bench.c) compares the public SDL 1.2 software and hardware surface requests. The regular regression suite runs the pixel checks for both builds when invoked with `-Shared`. Timings are opt-in.

Build both libraries, prepare the baseline and run `tests/build-tests.ps1 -Shared`. Start with a 32-bit RTG Workbench large enough for a 640x480 window. Use AmigaShell on the test machine with the SDL project mounted.

```text
Stack 1048576
CD Projects:SDL12-RTG/tests
bin/surface-bench-static --check
bin/surface-bench-static >results/surfaces-forward.log
bin/surface-bench-static --reverse >results/surfaces-reverse.log
```

For shared clients use `surface-bench-shared` with the matching resident library in `LIBS:`. Keep the test window unobscured. Leave the SDL_HWSURFACE and SDL_SWSURFACE environment variables unset. The program opens and closes private screens.

## What the log means

- `REQUEST` gives width, height, requested bits per pixel, fullscreen and hardware request. The final two fields are booleans. Each mode starts with a fresh SDL initialization.
- `ACTUAL` gives the returned surface flags in hex, pitch in bytes, underlying SDL video depth, CGX pixel format number and the three public RGB masks in hex.
- `CHECK` gives the source tile's SDL_HWSURFACE and SDL_HWACCEL bits after blitting. The client reads the entire window RPort after partial updates, a full flip and direct CPU writes. Unpublished red pixels must stay hidden between tiles until the full flip.
- `TIME` gives workload, completed calls and elapsed milliseconds. Each workload warms up once, then runs for at least 200 ms and at least three calls. Pixel checks and mode switches are outside the timed section.

Verify the final `PASS surface benchmark` in both logs. For each configuration divide total milliseconds by total calls across the two orders. Divide software time by hardware time for a speed ratio above one when hardware wins. Inspect both orders separately for variability. Only count a hardware result when bit 0 of the returned flags is set. A 16-bit client can receive a software shadow on a 32-bit desktop.

## Workloads

| Name | One timed operation |
| --- | --- |
| fill | Fill the entire surface, alternating red and blue. |
| cpu | Lock once, write a changing two-colour checkerboard in native words, unlock. |
| sprites | Copy one opaque two-colour 32x32 tile to 32 fixed positions with gaps. |
| flip | Present the whole surface with SDL_Flip. |
| partial | Present just the 32 rectangles in one SDL_UpdateRects call, 32,768 pixels in total. |
| cpu_flip | Perform the CPU workload and a full flip. |
| sprites_flip | Blit the 32 tiles and flip. |
| sprites_partial | Blit the 32 tiles and update their rectangles. |

The combined workloads include presentation. They omit game logic, alpha blending, asset uploads and input. This test requests a single buffer, so a hardware flip copies the backing bitmap to the window. It measures API calls without a vertical refresh wait. WinUAE results depend on the host and JIT settings.

## Comparing page flips with copies

The separate [page-flip client](page-flip.c) runs its correctness checks by default. It reads the screen RastPort and verifies the active viewport bitmap because the window can retain the original bitmap after an exchange. It checks that drawing stays invisible until the flip, that two different pages alternate and that locking retrieves the old frame. A locked flip must fail without advancing. The final transitions recreate a private screen twice and return to Workbench.

Run these commands on the reference profile from the tests directory.

```text
bin/page-flip-static --bench >results/pages-forward.log
bin/page-flip-static --reverse >results/pages-reverse.log
```

The first pass requests software, single-buffer hardware, then double-buffer hardware for each mode. The second pass reverses the order. MODE prints width, height, depth, requested and returned flags in hex, pitch and native screen size. TIME reports operation, calls and milliseconds. Each sample covers at least 250 ms and four calls. The two workloads time presentation alone and copying an external frame into a locked surface followed by presentation. The software path uses SDL_UpdateRect and both hardware paths use SDL_Flip. The checks require native 8-bit and 32-bit modes on the reference WinUAE profile. The 16-bit path checks single-buffer fallback.

See [raw counts and timings](../validation/2026-12-19-r8-pages/timings.csv). These are API times. A physical display may impose refresh waits or driver costs absent in emulation.
