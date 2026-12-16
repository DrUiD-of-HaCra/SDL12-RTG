SDL12-RTG 1.2.14-r5 and 1.2.14-shared-r5
=========================================

Release files
-------------

AmigaShell Zip and LhA created both archives on a private Workbench
3.1 volume. UnZip and LhA extracted them into empty directories. All
four programs and Version returned 0. The resident reports version 1.6.
The release/r5-SHA256SUMS.txt paths are relative to release/.

- static-files.sha256 covers 785 files extracted from the ZIP.
- shared-files.sha256 covers 730 files extracted from the LHA.
- Each tree matched its staging copy byte for byte.
- Rebuilding the extracted sources reproduced libSDL.a, libSDL12RTG.a,
  SDL12RTG.library and all 22 example executables byte for byte.
- Public headers and shared/SDL12RTG.def matched the r4 tag.

Regression tests
----------------

WinUAE, 68060 + FPU, cpu_speed=max, 16384 KiB JIT, Picasso96. AmigaDev
GCC 16 built the clients for 68020 + FPU with -O2 and -mcrt=nix20.
The clients used headers and archives extracted from the packages.
The resident in the test LIBS: matched the LHA copy.

Joystick/ and CD32/ contain independent runs. In each, both baseline
and fork completed. The fork passed 1910 cases and all nine RAM blit
checksums matched. Each run also exercised both linkages in 320x256
at 8, 16 and 32 bpp, windowed and fullscreen. The presentation probe
read back 163840 pixels per mode across SDL_Flip and SDL_UpdateRect.
All 24 presentation checks reported zero errors.

Each ahi client verified 24 combinations of six PCM formats, mono and
stereo, and automatic conversion or an obtained spec. The logs include
the expected errors for four channels, six channels and an unsupported
format. These tests also cover duplicate opens, callback exclusion,
pause, resume and reopening.

Examples and audio output
-------------------------

All eleven examples in each package returned 0. The six audio runs used
the extracted executables and the included clip.wav. With background
sound enabled, the peak meter for this WinUAE session read zero at idle
and registered a signal for each example. examples/output.csv records
the peak after excluding the first 250 ms of each phase. This checks
signal presence only. It cannot establish playback quality or latency.

Separate development measurements
---------------------------------

audio/ contains the earlier five-trial comparison and fault tests. The
r5 benchmark clients built from the packages matched the original test
clients byte for byte. See MEASUREMENTS.txt for methodology. The paths in
audio/SHA256SUMS.txt identify local build products from that run.

The r4 probe stopped at the four-channel open until the test deadline.
The r5 probe returned an error. For faults.log a separate instrumented
static client simulated failures at the reply port, request, device open,
second request and two mixing buffers. The counters tracked resources
owned by the backend. After each failure the client reopened stereo
audio, played briefly and closed cleanly. The distributed libraries
contain no fault injection code.

These observations apply to the stated emulator configuration. Physical
Amiga CPU use and audio latency were not measured.
