$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$base = "$root/build/uae-ammx"
$dev = 'C:/Ami/dev'
$env:PATH = "$dev/toolchain/bin;" + $env:PATH
& vasmm68k_mot.exe -quiet -m68080 -Fhunk -L "$base/probe.lst" -o "$base/probe.o" "$PSScriptRoot/probe.s"
if ( $LASTEXITCODE )
{
    throw 'VASM failed'
}
& m68k-amigaos-gcc.exe -O2 -mcpu=68020 -msoft-float -mcrt=nix20 -std=gnu99 "$PSScriptRoot/probe.c" "$base/probe.o" -o "$base/probe"
if ( $LASTEXITCODE )
{
    throw 'Probe link failed'
}
