# SDL 1.2 examples for classic AmigaOS

The default build targets a 68020 with FPU and an RTG Workbench. The r13 downloads also include SoftFloat clients under `Soft/Examples`. For AGA, run `aga-check` from the appropriate Examples drawer. Most windowed examples need RTG.

| Program | What to try |
|---|---|
| [cd-player](cd-player.c) | List the disc with `cd-player`. Use `cd-player 2` for a five-second preview of track 2. [Drive setup](../docs/CD-Audio.md). |
| [hw-sprites](hw-sprites.c) | Watch a wave of 32 robots in a window. Use `--full` for a single-buffered hardware screen or `--double` to request two fullscreen pages. |
| [yuv-play](yuv-play.c) | Watch moving colour bars for 100 frames or supply a raw I420 file. SDL doubles the frame size for display. |
| [update-tiles](update-tiles.c) | Watch a diagonal band move across a checkerboard for four seconds. The program sends the changed cells to SDL_UpdateRects once per frame. |
| [blit-modes](blit-modes.c) | Compare three gold discs on an indexed checkerboard. The left disc uses a colour key, the middle adds surface alpha 128, and the right fades from transparent to opaque using per-pixel alpha. The window closes after four seconds. |
| [audio-tone](audio-tone.c) | Play a quiet 440 Hz square wave for one second. |
| [audio-wav](audio-wav.c) | Pass a mono or stereo PCM WAV file as the first argument. SDL converts the samples for AHI. |
| [audio-mixer](audio-mixer.c) | Listen for a second note after 800 ms. The main task changes its volume under SDL_LockAudio. |
| [condition](condition.c) | Watch three workers share a batch of calculations. A signal releases one worker to square 7. A broadcast releases the other two to square 9 and 12. |
| [worker-timer](worker-timer.c) | Watch AmigaShell print the worker's return value after five 100 ms timer ticks. Each tick posts to a semaphore. The program stops automatically. |
| [input-check](input-check.c) | Move the green marker with a joystick, CD32 pad, left stick or D-pad. On [USB gamepads](../docs/SDL12-gamepads.md) the orange dot tracks the right stick and the bars show both triggers. The lights follow SDL button order. Space grabs or releases the mouse. |
| [grab-iconv](grab-iconv.c) | Read the Unicode code points for “Łódź” in the Shell. Click the window to confine or release the pointer. |
| [cursor-warp](cursor-warp.c) | Move the crosshair, then press Space to return it to the centre of the window. |
| [workbench-window](workbench-window.c) | Type a letter with Shift and read its Unicode value in the Shell. Press I to iconify, then double-click the blue Workbench icon to restore the window. The Shell also shows the current Intuition window address and any forwarded IDCMP events. |
| [gamma-ramp](gamma-ramp.c) | Watch a grey gradient change colour and return to normal. The program restores the original ramp and exits automatically. Software gamma is experimental. Keep gamma at 1.0 in production games. [Measured cost](../release/r2-notes.txt) |
| [module-info](module-info.c) | Load the resident library, resolve its version function by name and print the linked SDL version and two CPU feature flags. On classic 68k both flags read `no`. |

Press Esc or close the window to exit an interactive example.

## Build on Windows

Run either command from the repository root. The script builds the matching local SDL library first.

```powershell
.\examples\build.ps1
.\examples\build.ps1 -Shared
```

## Run on the Amiga

In the project WinUAE profile, launch the static examples from AmigaShell.

```text
Stack 1048576
CD Projects:SDL12-RTG/build/examples/static
yuv-play
update-tiles
blit-modes
cursor-warp
worker-timer
condition
audio-tone
audio-mixer
audio-wav Work:Sounds/sample.wav
```

The shared executables are in `Projects:SDL12-RTG/build/examples/shared`. They require the matching `build/shared-68020/SDL12RTG.library` in the Amiga's `LIBS:`. The static `module-info` example also needs this file because it opens the module explicitly.

## Hardware sprites and page flipping

Run the following commands in AmigaShell from either example directory.

```text
hw-sprites
hw-sprites --full
hw-sprites --double
```

The 320x256 example builds an opaque tile in the display format and redraws the entire scene each frame. It stops after 200 frames or on Escape. The Shell prints the actual hardware flags for the screen and tile, the acceleration bit after the first blit, and the double-buffer flag. A fallback can still render the scene.

For page flipping request SDL_FULLSCREEN | SDL_HWSURFACE | SDL_DOUBLEBUF. Check the returned flags before assuming that two pages are available. An exact native LUT8 or BGRA32 screen is required. Write CPU pixels only between SDL_LockSurface and SDL_UnlockSurface. Obtain the pointer and pitch again after locking each frame. Unlock before SDL_Flip and check its return value. The next writable page can contain pixels from two frames ago.

A successful page flip removes SDL's final full-screen bitmap copy. Copying an application's own framebuffer into SDL still costs time. Compare both paths for the intended resolution and driver using [the presentation test](../tests/surface-bench.md).

## Playing raw YUV

Run `yuv-play` without arguments for the built-in pattern or pass a file with `yuv-play Work:Video/clip.yuv`. The player expects headerless 160x120 I420 at 25 frames per second. Each frame contains 19,200 Y bytes followed by 4,800 U bytes and 4,800 V bytes. The example uses SDL_IYUV_OVERLAY and copies each row with the pitch SDL supplies. The output window is 320x240 at 32 bpp. Playback ends at EOF, on Escape or when the window closes. A partial frame reports an error.

## Measuring blits

Build the test clients with `tests/build-tests.ps1 -Shared` after building both libraries and running `tests/prepare-baseline.ps1`. On a 32-bit RTG Workbench run these commands from AmigaShell.

```text
Stack 1048576
CD Projects:SDL12-RTG/tests/bin
rtg-blit-static
rtg-blit-shared
rtg-blit-static --bench
```

The first two runs check pixels and padding. The benchmark reports elapsed milliseconds and operation counts for 320x200 surfaces. Divide milliseconds by frames to get the mean time per operation. `indexed-ram` measures palette expansion in memory. `indexed-update` includes the conversion and the window update.

## Partial updates

The [tile example](update-tiles.c) visits cells in row order. Adjacent changed cells can become one strip. Two complete strips of equal width can become one larger update. A gap stays untouched even if the application has already drawn into it.

After building the test clients, run these commands on a 32-bit Workbench.

```text
Stack 1048576
CD Projects:SDL12-RTG/tests/bin
window-updates-static
window-updates-shared
window-updates-static --bench
window-updates-static --lut
```

The default test reads the window back after updates on 8-, 16- and 32-bit software surfaces. The timing modes use the same 320x200 indexed image. `--bench` measures SDL_UpdateRects. `--lut` calls WriteLUTPixelArray directly with a prepared colour table and requires cybergraphics.library V41. Each result includes the operation count and elapsed milliseconds. Run the default test with the r7 development libraries because it exercises clipping at the window edges.

## Audio setup

Configure AHI unit 0 and use the path to your own 8-bit or 16-bit PCM file
in the last command. Start at low volume. If WinUAE is minimized, enable
sound in the background or restore the emulator window before listening.
The WAV example lets SDL convert the samples by passing NULL as the second
argument to SDL_OpenAudio. It joins the audio worker before freeing the WAV.

## How the condition example works

The main task publishes jobs by increasing `available`. Each worker checks
`next == available` while holding the same mutex. If no job is available,
`SDL_CondWait` releases the mutex and sleeps. It locks the mutex again before
returning. The worker checks the condition in a loop because another worker
may already have taken a job.

The second condition, `progress`, lets the main task wait for all three
workers to start and for each batch to finish. `SDL_CondWaitTimeout` gives
the workers two seconds between progress notifications. The counters keep
the state even when a notification arrives before the main task starts waiting.

## Automated checks

The [AHI client](../tests/ahi.c) checks format conversion, callbacks, locking,
pause, error reporting and reopening. The standard runner tests it in both
builds with `-Shared`. For a separate timing run, launch
`Projects:SDL12-RTG/tests/bin/ahi-bench-static` or `ahi-bench-shared`
from the same directory after building the tests. The [benchmark](../tests/ahi-bench.c)
times 4096 two-voice mixes in RAM separately from opening and closing AHI.

The [thread and timer checks](../tests/thread-timer.c) cover worker lifetime, synchronization, timer callbacks and repeated initialization. After building both sets of examples and tests, run `tests\run-tests.ps1 -Shared -WorkerExample` to include `condition` and `worker-timer` in the regression run for both builds.

The automated checks are in [classic-api.c](../tests/classic-api.c), [joystick.c](../tests/joystick.c) and [grab-iconv.c](../tests/grab-iconv.c). After building the tests, run `tests\run-tests.ps1 -Shared -Joystick` or `tests\run-tests.ps1 -Shared -CD32` to send controller input to the isolated WinUAE profile. The [gamma benchmark](../tests/gamma-bench.c) measures presentation time.
