# AMMX blit, pixel and copy tests in a private WinUAE build

This experiment exercises the optional SDL 1.2.15 AMMX blitters in
[SDL_copy_ammx.s](../../video/amigaos/SDL_copy_ammx.s) and
[SDL_rows_ammx.s](../../video/amigaos/SDL_rows_ammx.s). It leaves the installed
WinUAE, the SDL ABI and the default SDL build untouched. See the
[blit and CE results](../../validation/2026-12-29-ammx-blits/README.md),
[pixel results](../../validation/2026-12-29-ammx-pixels/README.md) and the earlier
[copy results](../../validation/2026-12-29-winuae-ammx/README.md).

## Scope

The patch targets [WinUAE 6020](https://github.com/tonioni/WinUAE/tree/1bfce014bf802c31a1dd4d7ec04b4963bf0f72bf).
The experimental decoder runs only with `WINUAE_SDL_AMMX=1` on the
68060 interpreter with JIT and MMU disabled. It accepts plain mode and
full CPU plus memory cycle-exact mode.
It handles 64-bit `LOAD (An),Dn` and `STORE Dn,(An)`, including postincrement,
for A0 through A7 and D0 through D7. The high 32 bits live in a separate
array. Each memory access uses two big-endian longwords. The decoder also
implements `UNPACK1632 (An)+,Dn:Dn+1` for even register pairs and the
D-register forms of `PAND` and `VPERM`. The row blitters add
`PACK3216 Dn,Dm,(An)+` and the D-register forms of `PCMPEQW`, `BSEL`,
`PAVGB`, `PSUBW`, `PMULL` and `PADDW`. VASM provides the encodings.
The [AC68080 manual](https://www.scribd.com/document/916438485/Ac-68080-Prm)
provides the colour and byte-permutation examples used by the host tests.
The model replicates RGB565 bits to fill an 8-bit channel, and the SDL
mask discards these extra bits. Other encodings continue
through the original exception handler. VASM assembles the actual guest
probe with `-m68080`.

This is a functional test of the selected routines. Plain mode uses a placeholder
timing return value. The experiment does not model the 68080 pipeline, SAGA, other
AMMX instructions, E registers, bus faults, task context switching or save
states for the extra register halves. Use a single test program at a time
and ordinary RAM. Do not infer Vampire throughput from the frame counts.
Stock WinUAE remains unchanged.

## Timing model

This is a patched interpreter, built from the pinned upstream tree. The
`-MHz` switch selects WinUAE's existing 68060 CE loop and sets real speed,
CPU, memory and blitter cycle-exact flags. The runner checks them via IPC.
WinUAE describes this CPU as `~cycle-exact`. AMMX is a private extension
and the 68080 flag remains synthetic.

In [newcpu.cpp](https://github.com/tonioni/WinUAE/blob/6020/newcpu.cpp)
the CE loop calls the instruction handler without using its return value.
The decoder therefore calls `x_do_cycles` after each accepted instruction.
It charges the configurable `-IssueCycles` cost (default 1, range 1 to 9)
on top of WinUAE's instruction fetch and memory access costs. In the
fixed-frequency profiles the accumulated number of issue units is
`floor(issued * cost * 512 * chipset_clock / cpu_frequency)`.
The decoder carries the remainder into the next instruction. The runner
cross-checks this total against the twelve opcode counters. `UNIT` is
WinUAE's own CPU unit. `AMMX_UNITS` counts only additional issue units.

These costs are hypotheses. No measurement of Apollo instruction latency
or issue width was used. [Instruction fusing](https://wiki.apollo-computer.com/doku.php?id=apollo_core%3Afusing)
and [instruction bonding](https://wiki.apollo-computer.com/doku.php?id=apollo_core%3Abonding)
can change the number of instructions completed per cycle. The memory
model, caches and scalar instruction timing still belong to WinUAE.
Changing the frequency or issue cost is a sensitivity test. Hardware
validation requires the same binaries on a specific Apollo core.

## Build on the reference Windows host

Use the repository's Windows layout under `C:\Ami`, Python 3, Git, Visual
Studio 18 Community with v145 and Windows SDK 10.0.26100.0, AmigaDev GCC
and VASM. From the SDL repository root run

```powershell
.\tests\winuae-ammx\build.ps1 -Fetch
.\tests\winuae-ammx\test-decoder.cmd
```

The first command clones the pinned source and downloads the AROS source,
WinUAE dependencies and NASM into `build/uae-ammx`. The script checks
SHA-256 before extraction and builds ProWizard from the WinUAE source.
Use `build.ps1` in this test directory without `-Fetch` for incremental
rebuilds. All generated files, including `bin/winuae64.exe`, stay under
`build/uae-ammx`. The standalone C++ test checks all supported register
forms, the decoder gates and rejected instruction words.

The runner consumes existing `tests/bin/classic-{hard,soft}-ammx` products
and checks their hashes. To regenerate them from the current checkout run

```powershell
.\tests\prepare-baseline.ps1 -SoftFloat
.\build.ps1
.\build.ps1 -Shared
.\tests\build-tests.ps1 -Shared
.\build.ps1 -SoftFloat
.\build.ps1 -SoftFloat -Shared
.\tests\build-classic.ps1
.\tests\build-classic.ps1 -SoftFloat
.\build.ps1 -AMMX
.\build.ps1 -AMMX -Shared
.\tests\build-classic.ps1 -AMMX
.\build.ps1 -AMMX -SoftFloat
.\build.ps1 -AMMX -SoftFloat -Shared
.\tests\build-classic.ps1 -AMMX -SoftFloat
```

## Run the cases sequentially

The reference machine needs the existing AmigaOS test installation in
`C:\Ami\dev\sdl-fork-machine` and `C:\Ami\tools\uae-ipc.py`. The runner
copies DH0 once, replaces the autorun script and resident in the private
copy, and removes extra drive mounts from the generated profile. It matches
the private profile name through IPC before requesting shutdown.

```powershell
.\tests\winuae-ammx\run.ps1 -Pixels -Control
.\tests\winuae-ammx\run.ps1 -Pixels -SoftFloat -Control
.\tests\winuae-ammx\run.ps1 -Pixels -SoftFloat
.\tests\winuae-ammx\run.ps1 -Pixels
.\tests\winuae-ammx\run.ps1 -Control
.\tests\winuae-ammx\run.ps1 -SoftFloat -Control
.\tests\winuae-ammx\run.ps1 -SoftFloat
.\tests\winuae-ammx\run.ps1
```

With the ordinary classic builds available, run the standard libraries too.

```powershell
.\tests\winuae-ammx\run.ps1 -Pixels -Standard
.\tests\winuae-ammx\run.ps1 -Pixels -Standard -SoftFloat
```

Standard runs select the regular binaries and force the decoder off.
The row workload includes a separate host reference for twelve full RAM
buffers. Run the following sequentially after building the matching clients.

```powershell
.\tests\winuae-ammx\run.ps1 -Blits -Standard
.\tests\winuae-ammx\run.ps1 -Blits -Control
.\tests\winuae-ammx\run.ps1 -Blits
.\tests\winuae-ammx\run.ps1 -Blits -SoftFloat -Standard
.\tests\winuae-ammx\run.ps1 -Blits -SoftFloat -Control
.\tests\winuae-ammx\run.ps1 -Blits -SoftFloat
foreach ( $mhz in @( 50, 66, 100 ) )
{
    .\tests\winuae-ammx\run.ps1 -Blits -MHz $mhz
}
.\tests\winuae-ammx\run.ps1 -Blits -MHz 100 -IssueCycles 2
.\tests\winuae-ammx\run.ps1 -Blits -MHz 100 -SoftFloat
.\tests\winuae-ammx\run.ps1 -Blits -MHz 100 -Standard
.\tests\winuae-ammx\run.ps1 -Pixels -MHz 100
.\tests\winuae-ammx\run.ps1 -MHz 100
```

Control runs launch both clients with the decoder disabled and the original
Exec flags. Enabled runs start the probe first. After checking memory,
address increments, register contents and CCR, it sets bit 10 of
`SysBase->AttnFlags` for the duration of both clients, then restores it.
This flag is system-wide in the private guest. **Never install the probe
on a normal Amiga system.** If the guest crashes, restart the private
emulator before retrying.

Review the guest logs, emulator settings, hashes and instruction counts in
`build/uae-ammx/results`. The pixel run expects exact counts for the
[RAM workload](../pixels.c). The [RTG run](../accelerator.c) checks the
copy count and accounts for additional stores from aligned screen clears.
Update the runner when changing either workload or the assembly loops.
The generated profiles and OS files are local test data.

## Regression against the baseline

After building the libraries and classic clients above, run

```powershell
.\tests\winuae-ammx\run.ps1 -Regression
```

The plain hard-float profile starts SDLTests-baseline with the original
Exec flags. The probe then runs the static AMMX regression suite and the
shared blit client. The runner checks that the static suite exercised
PACK3216 on SDL-allocated surfaces and compares the nine pixel checksums
in a private copy of the usual test layout. The report is stored under
`build/uae-ammx/results/regression-hard-enabled`.
