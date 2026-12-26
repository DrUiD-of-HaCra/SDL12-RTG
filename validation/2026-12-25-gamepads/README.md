# SDL 1.2 gamepad checks, 25 December 2026

WinUAE profile **Amiga SDL FORK TEST**, AmigaOS 3.1, Exec 40.10, lowlevel.library 40.35, 68060 with FPU, JIT disabled, Picasso96 on a 32 MB Zorro III board. The 68020 + FPU clients use AmigaDev GCC 16, -O2 and nix20. [Hashes](SHA256SUMS.txt) identify the local inputs and executables.

- The final `tests/run-tests.ps1 -Shared -CD32` run passed [1910 regression cases](fork.log). [All nine pixel checksums](comparison.json) matched rtg-baseline. Those timings describe RAM surface operations under emulation.
- [Static](gamepad-static.log) and [shared](gamepad-shared.log) clients read four simulated slots through real Exec semaphores. [The test](../../tests/gamepad.c) checks SDL axis, hat and button states and events, duplicate suppression, disconnect, malformed state records, class removal, reinitialization and the CD32 compatibility setting.
- WinUAE emulated a single CD32 pad. [Static](joystick-static.log) and [shared](joystick-shared.log) clients saw right, up, Blue and Play. [Injected port words](joystick-samples.log) cover HID analogue positions and digital port aliases.
- In a separate run without CD32 emulation, the [static](probe-static.log) and [shared](probe-shared.log) diagnostics confirmed that both class semaphores were absent. The library still exposed the usual game port.
- The [display test](check-example.c) includes the input example and supplies a synthetic UniPad record before initialization. Both [static](check-static.log) and [shared](check-shared.log) builds read the expected right-stick dot, two trigger bars, unfilled bar area and final button lamp from the 320 × 200 window's RPort. The SDL surface used 16 bits per pixel.

The test machine has no USB stack or physical pads. This validates the client protocol, SDL state and display on 3.1. USB transport, hardware-specific behaviour and a 3.2 installation remain untested. An earlier run stalled during the fork graphics checks before any gamepad tests. The full retry completed with the same binaries.
