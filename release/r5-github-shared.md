Quit clients using the old library, copy `SDL12RTG.library` to `LIBS:` and restart the applications. The LHA includes the SDK and eleven examples.

Try the included stereo test from the extracted drawer with `Examples/audio-wav Examples/clip.wav`.

## Changes in r5

- SDL_OpenAudio now waits for a private Exec signal from the AHI worker.
  This removes the 100 ms polling interval at startup.
- If the worker cannot open audio, SDL_OpenAudio returns -1. Read the
  reason with SDL_GetError. You can retry with a supported format.
- AHI accepts mono or stereo. Four or six channels now return an error
  instead of leaving the caller waiting for the worker.
- A failed open releases any buffers, requests and reply port acquired
  so far and closes the device if it was opened.
- A second SDL_OpenAudio call reports an error while the first device
  remains available.
- SDL_PauseAudio synchronizes with the callback through the mixer lock.
- The worker sends native silence to AHI while playback is paused.
- Unsigned 16-bit streams start at the correct silence midpoint in
  either byte order before the callback fills the buffer.
- SDL_CloseAudio wakes the worker if it is waiting on the reply port.
- The worker collects each outstanding request once before freeing
  either buffer. The fixed three-tick shutdown delay is gone.
- SDL_CloseAudio also releases a device opened after a direct call to
  SDL_AudioInit.
- The audio-tone example generates a 440 Hz square wave.
- The audio-wav example plays a PCM WAV file supplied by the user.
- The audio-mixer example changes a second voice under SDL_LockAudio.
- SDL12RTG.library is now 1.6. Public headers and library vectors are
  unchanged from r4.

Using AHI
---------

Configure AHI unit 0. Start at low volume. AHI uses signed 8-bit or
signed big-endian 16-bit samples. Pass NULL for the obtained spec if
you want SDL to convert your PCM samples. Keep callback data alive
until SDL_CloseAudio returns. Release SDL_LockAudio before closing.

Experimental software gamma
----------------------------

Keep gamma at 1.0 in production games. A custom true-colour ramp makes
the CPU correct every updated pixel on every presentation, even when
the application sets the ramp only once. Use custom ramps for testing.

[Development blog](https://druid-of-hacra.github.io/sdl12-rtg/) | [WinUAE validation](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.14-shared-r5/validation/2026-12-16-r5)

## SHA-256

    8cffcbc2025bafb337474cecc58857766604cd51cd9737635dc243cc32bc9195  SDL12-RTG_lib.lha
    e5428bd9da09a77af15ca1182af767c045cff6f64f437740aed35ed64fda01fb  SDL12-RTG_lib.readme
    1f9c3d31ae60f7e5f74e92c2d093fd991dfc1f293cbd3e386665181306e699af  SDL12RTG.library
