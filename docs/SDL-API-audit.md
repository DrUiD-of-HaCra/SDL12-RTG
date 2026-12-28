# SDL 1.2.15-RTG functional audit

Release r12, 23 December 2026. [Table of 234 names](SDL-API-matrix.md)
and [WinUAE results](../validation/2026-12-23-r12/README.txt).

## Reading the results

The audit starts with the [SDL 1.2.15 comparison](SDL-1.2.15-audit.md).
It counts unique names from SDLCALL declarations in public headers,
including conditional declarations. Amiga extensions and OpenGL
entry points resolved through MiniGL have separate coverage.

| Status | Count | Evidence |
|---|---:|---|
| both | 199 | Both archives define the symbol. Clients of both variants reference it and report PASS. |
| partial | 5 | Tests cover some functionality. See the limitations below. |
| macro | 26 | The preprocessor supplies a macro. The api-macros client tests its behaviour. |
| N/A | 4 | SDL_InitQuickDraw, SDL_RegisterApp, SDL_UnregisterApp and SDL_SetModuleHandle apply to Mac OS or Windows. |

The audit checked definitions for 204 functions in libSDL.a and libSDL12RTG.a.
Client columns show references in optimized object files, including calls
on error paths. PASS applies to the whole scenario. Conditional calls
may never have run. The table cannot establish compatibility for every
ABI signature or coverage of every argument combination.
For macros the table points directly to client code because the compiler
can expand a call inline.

## Limitations

- [SDL_KillThread](../thread/amigaos/SDL_systhread.c) sends CTRL-C.
  The [common code](../thread/amigaos/SDL_thread.c) waits for the thread to exit.
  A thread that ignores the signal can block the caller.
- SDL_SetGamma and SDL_SetGammaRamp use software correction.
  The [window test](../tests/classic-api.c) checks RPort pixels.
  Page flipping excludes custom gamma ramps.
- SDL_GL_SwapBuffers works in the MiniGL tests. A separate RGB test on
  QuarkTex NG showed the previous frame. The cause of a single Wazp3D
  stall remains unknown. The [r11 measurements](../validation/2026-12-21-r11/README.txt)
  document both cases. The MiniGL entries use those earlier Wazp3D
  tests. The other logs come from this audit.

## CD Audio

The [driver](../SDL_syscdrom.c) uses HD_SCSICMD. It selects a single drive at
uaescsi.device:0 or the address specified in SDL_CDROM.
The [guide and example](CD-Audio.md) cover AmigaOS configuration.

The [CD client](../tests/cd-audio.c) verified detection, an empty tray,
table of contents reads, pause, resume, stop and reopening
with CUE images in WinUAE. The mixed image started with a data track.
SDL_CDEject remains partially verified. WinUAE accepted the command,
but 600 ms later the library still read CD_STOPPED instead of CD_TRAYEMPTY.
Physical tray ejection and audible playback on hardware remain unverified.

The fixes in [SDL_cdrom.c](../SDL_cdrom.c) address the following cases.

- A negative index could call a null Open pointer.
- A position at the end of the disc could send a search past the track array.
- A failed table of contents read left the handle in an inconsistent state.
- Negative arguments and overflow when adding playback parameters could produce an invalid range.
- Resume and Stop lost the driver error code. Pause, Resume and Stop ignored status query failures.
- Closing an older handle cleared a different default handle.

Both builds test missing initialization, invalid indices and the absence
of an open drive. The static [client](../tests/api-audit.c) substitutes
a private operations table. It simulates a data track, two audio tracks,
the end of the disc and transport errors without sending commands to hardware.

## Reproducing the audit

Run these commands in order from the project directory with the AmigaDev tools.

```powershell
.\build.ps1
.\build.ps1 -Shared
.\tests\prepare-baseline.ps1
.\tests\build-tests.ps1 -Shared
.\tests\run-tests.ps1 -Shared -CD32
.\tests\run-cd-audio.ps1 -Empty
.\tests\run-cd-audio.ps1 -Mixed
.\tests\run-cd-audio.ps1
python tests/audit-api.py
```

The [generator](../tests/audit-api.py) reads results from tests/results and build/cdda,
compiles clients to object files and writes the table to docs.
Test names match files in tests. The sdl-tests client uses fork.log,
shared-client uses shared.log and MiniGL requires the saved r11 logs.
