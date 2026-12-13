TRACK5: one 8-to-32-bit expansion per SDL_Flip
=============================================

WinUAE 68060/FPU, JIT off, cpu_speed=max, cpu_throttle=-100.0. CGX
320x200 software window, 8-bit public surface, 32-bit physical surface.
Both static game clients used the same replay object files, SDL_Flip and
replay preset 63. Their SDL archives differ only in the SDL_video object.
A uses the earlier r3 candidate. B uses the corrected SDL_Flip.

Four 400-frame replays in one session, A1-B1-B2-A2, EClock 709379 Hz.
Each row below pools the 800 flip_ticks measurements for that variant.
Presenting a frame excludes drawing the scene and copying the game pixels.

                          Mean ms     Median ms
A (before)                   6.40          7.18
B (after)                    4.14          4.68

Per-frame CSV files and SHA-256 values accompany this report. For frames
0, 199 and 399, all 192000 bytes read from the RTG window matched across
the four runs and the corresponding historical TRACK5 reference images.

The small indexed_flip regression in tests/sdl-tests.c observed 2 full
expansions with the old Flip and 1 with the new Flip. UpdateRect performed
1 in both runs. The expected old regression failure is in count-before.log.

The classic build filters SDL_DOUBLEBUF at mode selection. For the
diagnostic in buffer-check.c the client requests real CGX screen buffers
at the backend mode entry point on the private guest. The release
SDL_Flip and CGX_FlipHWSurface execute normally. Each of four flips
selected the other displayed bitmap and its sampled RGB value matched.
This checks CGX on WinUAE. Physical Amiga hardware was not tested.
