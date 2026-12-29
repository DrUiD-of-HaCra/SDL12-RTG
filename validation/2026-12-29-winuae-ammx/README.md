# SDL AMMX copy validation, 29 December 2026

All eight client executions passed on the [private WinUAE 6.0.2 build](../../tests/winuae-ammx/README.md).
The underlying CPU model was 68060, with JIT, MMU and cycle-exact modes off
and 32 MiB of RTG memory. Hard-float used the 68060 FPU. Soft-float ran
with the emulated FPU disabled. Both clients checked 320x200 RTG output
at 16 and 32 bits via ReadPixelArray, 14 guarded copies and the full
aligned 256,000-byte RAM copy.

| Run | Exec flags in clients | Static | Shared | Aligned frames, static + shared | LOAD | STORE |
| --- | --- | --- | --- | --- | ---: | ---: |
| [Hard control](hard-control/) | 80ff | PASS | PASS | 1061 + 1026 | disabled | disabled |
| [Hard AMMX](hard-enabled/) | 84ff | PASS | PASS | 434 + 349 | 25,056,459 | 25,056,459 |
| [Soft control](soft-control/) | 008f | PASS | PASS | 740 + 750 | disabled | disabled |
| [Soft AMMX](soft-enabled/) | 048f | PASS | PASS | 414 + 430 | 27,008,459 | 27,008,459 |

## Evidence

- Each pair used the same two clients and resident for control and enabled
  runs. The hard-float binaries match the [r14 optional AMMX manifest](../2026-12-26-r14/classic-V4-AMMX/SHA256SUMS.txt).
  The soft-float binaries match the local classic-soft-ammx build manifest.
- Each control ran with the decoder off, no synthetic flag and no instruction
  report. The probe was present on disk and was only executed in enabled runs.
- The guest probe verified the register halves, byte order, CCR, memory
  guards, direct addressing and postincrement before setting the synthetic
  flag. After both clients returned zero, the probe verified that Exec
  flags matched the initial value.
- The [host test](decoder-test.txt) checked both operations with every
  supported register combination and addressing mode. It also checked
  rejection of all other primary words, unsupported extensions for one
  representative primary word and seven disabled configurations.

## Independent count check

Each probe contributed three LOAD/STORE pairs. For each client the seven
32-bit widths were 31, 32, 33, 39, 40, 65 and 257 pixels. Only aligned spans
of at least 128 bytes use complete 32-byte blocks. This gives
`4 * (0 + 4 + 4 + 4 + 5 + 8 + 32) = 228` pairs. All seven copies at
offset 4 take the scalar path. The aligned frame loop contributes
`320 * 200 * 4 / 8 = 32000` pairs per iteration.

Both host counters matched `3 + 2 * 228 + 32000 * (static frames + shared frames)`
exactly. Counts include the probe and exclude scalar tails. The frame counts
in the logs depend on the host. The interpreter uses placeholder timing.
This experiment establishes functional coverage of SDL's copy routine.
Native AC68080 behavior and Vampire performance still require physical hardware.
