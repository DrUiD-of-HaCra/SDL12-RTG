# SDL 1.2 examples for classic AmigaOS

Each C file builds into a standalone AmigaShell program for a 68020 with FPU and an RTG Workbench.

| Program | What to try |
|---|---|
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
cursor-warp
```

The shared executables are in `Projects:SDL12-RTG/build/examples/shared`. They require the matching `build/shared-68020/SDL12RTG.library` in the Amiga's `LIBS:`. The static `module-info` example also needs this file because it opens the module explicitly.

The automated checks for these APIs are in [classic-api.c](../tests/classic-api.c) and [grab-iconv.c](../tests/grab-iconv.c). The [gamma benchmark](../tests/gamma-bench.c) measures presentation time.
