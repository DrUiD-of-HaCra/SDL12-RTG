SDL12-RTG shared library for classic AmigaOS
==========================================

SDL12RTG.library 1.1 implements the SDL 1.2.14 RTG API on AmigaOS 3.x.
The supplied binary targets the 68020 with a hardware FPU or later.
Video needs a CyberGraphX-compatible RTG driver (including Picasso96).
SDL audio uses AHI.

Installation
------------
The Aminet package for util/libs is SDL12-RTG_lib.lha. Its companion
description is SDL12-RTG_lib.readme. Extract the LhA, open AmigaShell
in the SDL12RTG-shared drawer and run:

  Copy Libs/SDL12RTG.library LIBS:

Only this file is needed to run a program built for this ABI. Each opening
process gets its own SDL state. Existing statically linked programs keep
using their embedded SDL. Binaries built for the older SDL.library use a
different ABI. Keep the filename SDL12RTG.library.

Building a client
-----------------
SDK/include contains the public headers. SDK/lib/libSDL12RTG.a is the
GCC import archive. It opens SDL12RTG.library and resolves entry points
at program startup. Link it after the client objects. For example, from
the extracted drawer, with the AmigaDev GCC cross compiler on PATH:

  m68k-amigaos-gcc -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -ISDK/include example.c -LSDK/lib -lSDL12RTG -lm -o example

Use the default GCC stack calling convention. Programs that use AmigaOS
library or device bases directly must open their own references. The
import archive handles SDL_SetError varargs and public RWops for the
client. The shared entry points are listed in SDK/shared/SDL12RTG.def.

Building the shared library on Windows
--------------------------------------
SDK contains the source used to build the resident library and its import
archive. Use AmigaDev GCC 16 (nix20, including mkstub), GNU Make 4.3+
and Git for Windows with its Bash and Unix utilities. From SDK, add the
cross-compiler bin and Git usr/bin to PATH. In PowerShell, run:

  $bin = Split-Path (Get-Command m68k-amigaos-gcc.exe).Source
  $tc = (Split-Path $bin).Replace('\','/')
  $sh = (Get-Command sh.exe).Source.Replace('\','/')
  mingw32-make -f Makefile.windows CPU=68020 "PREFX=$tc" "SHELL=$sh" -j4 shared

The outputs are build/shared-68020/SDL12RTG.library and libSDL12RTG.a
in the same directory. With the Ami development layout you can also run
.\build.ps1 -Shared -DevRoot C:\Ami\dev from SDK or the repository root.

SDL is distributed under the GNU LGPL. See COPYING and CREDITS. The
public-domain libnix startup is based on AmigaPorts/libnix revision
f014ad6547031a418bbf3f02113b350c8f99c352, sources/startup/init_shared.c.
This port sets the Exec version fields and delays expunge until the last close.

Source and releases:
https://github.com/DrUiD-of-HaCra/SDL12-RTG/releases/tag/1.2.14-shared-r1
