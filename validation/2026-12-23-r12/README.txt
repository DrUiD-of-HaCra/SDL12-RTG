SDL 1.2.15-RTG r12, 23 December 2026
====================================

Archives and compatibility
--------------------------
- Static ZIP with 874 files and shared LHA with 817 files, each with
  18 AmigaShell examples and a half-second WAV sample.
- Native Zip, LhA and UnZip ran on the private SDL machine. All five
  return codes in packages/ are zero. Version reports 1.13.
- Every extracted file matched its staging copy. ZIP CRC, headers and
  source contents matched. The README.md validation link is specific
  to each tag. The shared SDK contains the import and GL archives.
- Clean and incremental builds produced identical SDL, import, resident
  and GL libraries. The r11 vector definition file is unchanged.
- See release/r12-SHA256SUMS.txt for downloads. build.sha256 identifies
  local test inputs. Text logs use LF with trailing whitespace removed.

CPU suite
---------
- WinUAE, AmigaOS 3.1, Picasso96, 68060 with FPU and JIT disabled.
  Clients target 68020 + FPU, GCC 16, -O2 -mcrt=nix20.
- Clients compiled from the unpacked sources using the extracted
  headers, static library and import archive. The private DH0 used
  the resident from the LHA. Port 2 used CD32 controller mode.
- cpu/ contains the baseline and fork logs, API tests, AHI callbacks,
  window updates, RTG, input, threads and timers. The fork passed 1910
  cases and all nine pixel checksums matched rtg-baseline.
- Timings in comparison.json describe emulated 640x480 RAM surfaces.
  Independent WinUAE profiles ran concurrently. These results do not
  measure physical Amiga performance.

CD Audio
--------
- The CD profile used uaescsi.device:0 and a private copy of DH0.
  Disabling the device returned zero drives. An empty tray returned
  CD_TRAYEMPTY. The two populated images had 1050 silent sectors.
- Both cd-player binaries from the packages listed the mixed disc,
  refused data track 1 and finished a 375-frame preview of audio track 2.
  See cdda/player-*.log. The two CD clients also checked the audio-only
  disc, direct frame ranges, track selection, status, pause, resume,
  stop and reopening the drive. The paused position held at frame 84
  before advancing to 154 on resume.
- The emulator accepted eject but reported CD_STOPPED after 600 ms.
  Physical tray movement and audible playback remain unverified.

MiniGL
------
- WinUAE 68060, 16 MiB JIT and Picasso96, 320x200x16. The MiniGL and
  cube examples came from both archives. Additional link and 68060
  probes used the matching SDK. Each driver directory includes hashes.
- Wazp3D and QuarkTex passed the input, overlay, cube and context cycle
  checks. Without MiniGL the two explicit OpenGL requests end in FAIL
  as expected. Automatic fallback and software mode passed.
- The separate immediate RGB swap check on QuarkTex previously showed
  one frame of delay. These cycle runs do not establish that it changed.
