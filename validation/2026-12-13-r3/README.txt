SDL12-RTG 1.2.14-r3 / SDL12RTG.library 1.4
=========================================

Archive verification on a private Workbench 3.1 DH0

- The rgb565 drawer documents the final r3 update, including the new
  archive clients, binary hashes, full-colour regression, rotozoomer
  measurements and RTG image hashes. The earlier logs and hashes below
  document the native-format and indexed-flip revisions of r3.

The ZIP and LHA were created and extracted with AmigaShell Zip, UnZip and
LhA. All 759 static-package files and 704 shared-package files matched the
staging trees byte for byte. Release archive hashes are in
release/r3-SHA256SUMS.txt. The extracted libraries and test clients are
identified in binaries.sha256.

The libraries and five examples per package were built with AmigaDev
GCC 16, -O2, 68020 + FPU and the nix20 runtime.
Test clients used the extracted headers and static or import archive.
The installed resident was copied from the extracted LHA on the test DH0.
The module-info example was run from each extracted package.

WinUAE 68060 + FPU, cpu_speed=max, 16384 KiB JIT, Picasso96. The
classic-api tests opened a 320x256x32 software window on a BGRA Workbench,
checked the SDL channel masks, presented a per-pixel RGB pattern and
compared all 81920 pixels read from the window RPort in each linkage mode.
The fork test also exercises a partial update and window repaint.

comparison.json records the baseline and fork binary hashes and nine
matching checksums. Its timings measure RAM blits. The historical paired
DruidFire presentation measurements are in presentation.csv: WinUAE 68060
(~100 MHz profile), JIT off, DruidFire 1.1.0 build 89, 320x256x32.
The present_ms column measures presentation time per frame.

The indexed SDL_Flip fix is covered by the native regression suite and
the count-static and count-shared clients linked from the extracted
archives. Each observed one full 8-to-32-bit expansion for SDL_Flip and
one for SDL_UpdateRect. track5/README.txt covers the 400-frame replays,
RGB comparisons and diagnostic CGX double-buffer test. The ordinary
TRACK5 client relinked with the packaged static library also completed
its 400-frame replay with the same race result.
