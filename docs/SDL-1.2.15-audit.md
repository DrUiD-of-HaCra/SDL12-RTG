# SDL 1.2.15 and SDL12-RTG

[Functional audit of 234 names after r11](SDL-API-audit.md)

## Migration results for r11

The headers and SDL_Linked_Version report 1.2.15. The resident library
reports 1.12. Its vectors and argument word counts remain compatible
with r10. The migration covers the common SDL 1.2.15 code used by the
AmigaOS 3.x port and retains the local CGX, MiniGL, AHI and lowlevel drivers.

The port adopted the seven changes listed below. The [migration test](../tests/migration.c)
checks both builds for version reporting, rectangle copies, byte order,
masks and RPort readback on BGRX, the SDL_GetWMInfo result, timer access
from AHI and reinitialization. The static client also tests the internal
joystick functions and resize queue. These tests run as part of the standard
[build-tests](../tests/build-tests.ps1) and [run-tests](../tests/run-tests.ps1) sequence.
The [report](../validation/2026-12-21-r11/README.txt) also includes an r10 client test.

Use the handle only when SDL_GetWMInfo returns 1. Even older clients
must call SDL_VERSION on info.version. The patch level difference
between 1.2.14 and 1.2.15 leaves the structure valid.

The audit below describes the port before migration. Changes for other
operating systems fall outside its scope. The Amiga configuration lacks
HAVE_SIGACTION, so the signal path applies here out of the two SDL 1.2.15
variants. The CD Audio driver arrived [after r11](CD-Audio.md).

## Audit of r10

The comparison on 21 December 2026 covered [SDL 1.2.14](https://www.libsdl.org/release/SDL-1.2.14.tar.gz),
[SDL 1.2.15](https://www.libsdl.org/release/SDL-1.2.15.tar.gz) and the AmigaOS 3.x port.
The r10 release retained SDL 1.2.14 and the existing shared vectors.
Version 1.11 identifies the AmigaOS resident library revision.

## Interface

All three header trees contained the same 234 function names.
The count includes unique matches for `\bSDLCALL\s+(SDL_\w+)\s*\(` in
`include/*.h` (`include/SDL/*.h` in the port) after removing block comments.
This includes conditional declarations for other systems.

- Each local 68020 archive, `libSDL.a` and `libSDL12RTG.a`, defines 204 names. The audit checked global definitions with `m68k-amigaos-nm -g`.
- The preprocessor defines another 26 names as macros, including `SDL_malloc`, `SDL_free`, `SDL_memcpy` and `SDL_snprintf`. The check used GCC 16 with `-E -dD -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude -Iinclude/SDL` and SDL.h, SDL_syswm.h, SDL_main.h and SDL_loadso.h.
- Four names are specific to Mac OS or Windows — `SDL_InitQuickDraw`, `SDL_RegisterApp`, `SDL_UnregisterApp` and `SDL_SetModuleHandle`.

These counts cover names only. Signatures, structure sizes, calling
conventions and behaviour need separate tests. For example, r10 provided
`SDL_CD*` functions but its [driver](../SDL_syscdrom.c) detected no drives.
CD Audio support was a separate porting task. The functions predate 1.2.15.

## Differences to port or verify

| Order | Port code | Difference from 1.2.15 | Test before and after the change |
|---|---|---|---|
| 1 | [SDL_BlitCopyOverlap](../video/SDL_blit.c) | When copying towards a lower address, the port uses `SDL_memcpy` within a row. Version 1.2.15 uses `SDL_memmove`. The Amiga `SDL_revcpy` already uses memmove in the other direction. | Move a rectangle within one surface by one pixel and one row in both directions. Compare against a copy of the source and check pitch and padding at 8/16/24/32 bpp. |
| 2 | [SDL_PrivateJoystickAxis/Hat/Ball/Button](../joystick/SDL_joystick.c) | Internal event handlers lack bounds checks before array access. Public getters have their own checks. | Submit an index equal to the element count, including zero axes or buttons, from an internal client. State and queue should remain unchanged. |
| 3 | [SDL_PrivateResize](../events/SDL_resize.c) | The port stores dimensions before checking the surface and skips a return to the current surface size. Version 1.2.15 rejects a missing surface before storing dimensions and compares against the last request. | In a 320 × 200 window request 400 × 300, then 320 × 200 before processing the queue. Check the last SDL_VIDEORESIZE event and mouse range. |
| 4 | [SDL_InitSubSystem and SDL_QuitSubSystem](../SDL.c) | The port starts the timer after video and audio and stops it before them. Version 1.2.15 starts it first and stops it last. | Check timing in the AHI callback, partial startup, subsystem shutdown and reinitialization with static and shared builds. |
| 5 | [SDL_DisplayFormatAlpha](../video/SDL_video.c) | The port lacks the case with Rmask 0x0000ff00 and Bmask 0xff000000. Version 1.2.15 puts alpha in the least significant byte for that layout. | Check masks and BGRA bytes on big-endian systems, alpha blits and RPort readback. |
| 6 | [SDL_endian.h](../include/SDL/SDL_endian.h) | SDL_Swap16/32 check older `__M68000__` and `__M68020__` macros. GCC 16 defines `__m68k__` for this target. Version 1.2.15 uses that macro, excludes ColdFire and adds explicit C++ casts. | Compare results and generated code for 68020 and 68060. Retain the C path. Compile the header separately as C++. |
| 7 | [SDL_syswm.h](../include/SDL/SDL_syswm.h) and [CGX_GetWMInfo](../video/amigaos/SDL_cgxwm.c) | Version 1.2.15 documents a return value of -1 for an unsupported version. The port also returns 0 for an incorrect major version. | Check compatibility with older clients that treat the result as a boolean. Test an invalid version, no window and a valid handle. |

## Existing fixes and platform-specific changes

- The [UTF-8 decoder](../stdlib/SDL_iconv.c) rejects leading bytes below 0xC2 and above 0xF4 and restricts multibyte sequences. The 1.2.15 mask change applies to an older implementation.
- [Joystick shutdown](../joystick/SDL_joystick.c) already drains the open device list, forces the final reference and shifts entries up to the NULL terminator.
- [SDL_bmp.c](../video/SDL_bmp.c) initializes the read offset. The mixer already checks for m68k excluding ColdFire.
- The CGX/AHI path excludes changes for PulseAudio, Win32, X11, PowerPC and the x86 code generator in SDL_stretch.c. A review of signal handling must account for the libnix configuration separately.
- Before changing SDL_PATCHLEVEL, rerun the static and shared tests, verify SDL_Linked_Version and check an older client against the new library. Matching names alone cannot confirm a successful migration.

## Source archive SHA-256 hashes

```text
5d927e287034cb6bb0ebccfa382cb1d185cb113c8ab5115a0759798642eed9b6  SDL-1.2.14.tar.gz
d6d316a793e5e348155f0dd93b979798933fb98aa1edebcc108829d6474aad00  SDL-1.2.15.tar.gz
```
