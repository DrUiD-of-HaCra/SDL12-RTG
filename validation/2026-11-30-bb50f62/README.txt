Preserved native SDL validation: 2026-11-30
=========================================
Source revision: bb50f62 (rtg-dev).
Baseline tag: rtg-baseline, commit 241eb6c.
Upstream: 324f6bc150eea7fbf25a0fb9a4d26f1ef6b9d984.
These files copy the final existing clean-rebuild run from tests/results/.
They were checked and archived during the documentation/completeness audit;
the audit itself did not rerun WinUAE or change SDL implementation code.

Files
-----
fork.log: 1910 regression cases PASS, including 816 audio mixer cases.
baseline.log: baseline benchmark run PASS (no baseline correctness claim).
baseline.csv, fork.csv: nine 640x480 RAM SDL_BlitSurface benchmarks each.
comparison.json: matching deterministic output checksums, observed timings
and SHA-256 values of both libraries and native test executables.

Environment: WinUAE 6.0.2, 68060, JIT cache 16384 KiB, classic AmigaOS/CGX.
Build target: 68020 + hardware FPU, GCC 16, -O2, nix20; same toolchain for
both libraries and executables. Each timed case runs at least 0.4 seconds.
Measurements are emulator host wall time, not physical CPU performance or
RTG upload/full-frame timing. Unchanged paths are controls; their observed
variation is not a claimed optimization.

comparison.json paths identify build artifacts relative to the repo root;
the binaries themselves are generated/ignored. The installed SDK library
was checked to match libSDL.a. Host validation used tests/compare_results.py
and compared its regenerated report with this preserved result.
Future runs overwrite tests/results/; this directory is a historical record.
The implementation and full test source are tracked in the source revision.
External DruidFire/RTGDemo integration outcomes are described in
../../REVIEW-2026-11-30.txt and ../../MEASUREMENTS.txt; their sources and raw
integration logs are not part of this native SDL validation snapshot.
