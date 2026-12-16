SDL 1.2 shared library for RTG Amigas (1.2.14-shared-r5)

SDL12RTG.library 1.6, GCC import archive, source and eleven examples.
Requires AmigaOS 3.x, a 68020 or later with FPU and CyberGraphX or
Picasso96. Sound requires AHI with unit 0 configured.
Joystick support needs lowlevel.library V40 (AmigaOS 3.1).

Installation
------------

Quit clients using the old library. From SDL12RTG-shared in AmigaShell
run the following commands. Restart the system if the old version is
still resident.

  Copy Libs/SDL12RTG.library LIBS:
  Version LIBS:SDL12RTG.library FILE
  Stack 1048576
  Examples/audio-tone

Use SDL12RTG.library 1.6 with the supplied GCC nix20 import archive.
Build a client on the cross-compiler host from SDL12RTG-shared using
the default GCC stack calling convention.

  m68k-amigaos-gcc -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include SDK/examples/audio-tone.c SDK/lib/libSDL12RTG.a -lm -o audio-tone

Rebuild from the SDK drawer with .\build.ps1 -Shared -DevRoot C:\Ami\dev.

Examples
--------

- audio-tone plays a 440 Hz tone for one second.
- audio-mixer adds a second note after 800 ms.
- audio-wav plays an 8-bit or 16-bit mono or stereo PCM WAV file.
  Try Examples/audio-wav Examples/clip.wav for a half-second stereo test.
- condition wakes one worker and then the other two.
- worker-timer waits for five ticks of a 100 ms timer.
- input-check shows controller buttons. Space toggles mouse capture.
- cursor-warp moves the pointer back to the centre with Space.
- grab-iconv demonstrates pointer confinement and UTF-8 conversion.
- workbench-window shows keyboard events and iconification.
- gamma-ramp briefly demonstrates experimental software gamma.
- module-info resolves the SDL version function by name.

Press Esc or close the window to exit an interactive example.
See COPYING and CREDITS for the licence and original contributors.

Development blog
https://druid-of-hacra.github.io/sdl12-rtg/

Changes in r5
-------------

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
