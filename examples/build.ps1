param ( [switch]$Shared, [string]$DevRoot = $env:AMIGA_DEV_ROOT )
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
if ( !$DevRoot )
{
    $DevRoot = Join-Path (Split-Path (Split-Path $repo -Parent) -Parent) 'dev'
}
& "$repo/build.ps1" -Cpu 68020 -Shared:$Shared -DevRoot $DevRoot
$library = "$repo/build/libSDL-68020.a"
$kind = 'static'
if ( $Shared )
{
    $library = "$repo/build/shared-68020/libSDL12RTG.a"
    $kind = 'shared'
}
$bin = Join-Path (Resolve-Path -LiteralPath $DevRoot).Path 'toolchain/bin'
$env:PATH = "$bin;" + $env:PATH
$out = "$repo/build/examples/$kind"
New-Item -ItemType Directory -Force $out | Out-Null
foreach ( $source in (Get-ChildItem -LiteralPath $PSScriptRoot -Filter '*.c' -File) )
{
    & "$bin/m68k-amigaos-gcc.exe" $source.FullName -std=gnu99 -O2 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H "-I$repo/include" $library -lm -o "$out/$($source.BaseName)"
    if ( $LASTEXITCODE -ne 0 )
    {
        throw "Failed to build $($source.Name) ($kind)"
    }
}
Write-Host "Built Amiga examples in $out"
