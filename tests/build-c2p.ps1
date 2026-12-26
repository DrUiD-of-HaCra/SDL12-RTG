param ( [string]$Source, [ValidateSet( 'before', 'after' )][string]$Phase, [string]$Library )
$ErrorActionPreference = 'Stop'
$fork = Split-Path $PSScriptRoot -Parent
$dev = Join-Path (Split-Path (Split-Path $fork -Parent) -Parent) 'dev'
$env:PATH = "$dev\toolchain\bin;$dev\git\cmd;" + $env:PATH
if ( !$Source )
{
    $Source = "$fork\build\kalms-c2p"
}
$revision = 'd8ecf79a3325615305dd800ae7704b518e0d9dda'
if ( (git.exe -C $Source rev-parse HEAD) -ne $revision )
{
    throw "Expected Kalmalyzer/kalms-c2p at $revision. See docs/C2P.md."
}
& git.exe -C $Source diff --quiet HEAD -- normal bitmap readme.txt
if ( $LASTEXITCODE )
{
    throw 'The benchmark requires the unmodified Kalms sources.'
}
$out = "$fork\build\c2p"
if ( $Phase )
{
    $out += "-$Phase"
}
New-Item -ItemType Directory -Force $out | Out-Null
$objects = @()
$files = @( 'normal/c2p1x1_8_c5_gen', 'normal/c2p1x1_8_c5_030', 'normal/c2p1x1_8_c5_030_2',
            'normal/c2p1x1_8_c5_040', 'bitmap/c2p1x1_8_c5_bm', 'bitmap/c2p1x1_8_c5_bm_040' )
$inputs = @( "$PSScriptRoot\c2p-call.s" )
# Use only the bitmap converters for the larger screens.
if ( $Phase )
{
    $files = $files | Where-Object { $_ -like 'bitmap/*' }
    $inputs = @( "$PSScriptRoot\c2p-modes-call.s" )
}
foreach ( $file in $files )
{
    $inputs += "$Source/$file.s"
}
foreach ( $inputPath in $inputs )
{
    $object = "$out\$([IO.Path]::GetFileNameWithoutExtension( $inputPath )).o"
    & vasmm68k_mot.exe -quiet -Fhunk -m68020 -DBPLSIZE=10240 -DCHUNKYYMAX=258 "-I$dev/toolchain/m68k-amigaos/ndk-include" -o $object $inputPath
    if ( $LASTEXITCODE )
    {
        throw "Assembly failed for $inputPath"
    }
    $objects += $object
}
$lib = if ( $Library ) { $Library } else { "$fork\build\libSDL-68020-soft.a" }
$exe = "$out\C2PBench"
$client = if ( $Phase ) { "$PSScriptRoot\c2p-modes.c" } else { "$PSScriptRoot\c2p-bench.c" }
if ( $Phase )
{
    $symbols = & m68k-amigaos-nm.exe $lib
    $integrated = [bool]($symbols -match ' T _SDL_AGAKalms$')
    if ( $LASTEXITCODE -or $integrated -ne ($Phase -eq 'after') )
    {
        throw "Select a matching $Phase libSDL-68020-soft.a with -Library"
    }
    if ( (Resolve-Path -LiteralPath $lib).Path -ne "$out\libSDL-68020-soft.a" )
    {
        Copy-Item -LiteralPath $lib -Destination "$out\libSDL-68020-soft.a"
    }
    $lib = "$out\libSDL-68020-soft.a"
}
& m68k-amigaos-gcc.exe -O2 -mcpu=68020 -msoft-float -mcrt=nix20 -std=gnu99 -D_HAVE_STDINT_H "-I$fork/include" $client @objects $lib -lm -o $exe
if ( $LASTEXITCODE )
{
    throw 'C2P client build failed'
}
$inputs += @( "$Source\readme.txt", $client, $lib, $exe )
Get-FileHash -LiteralPath $inputs -Algorithm SHA256 |
    ForEach-Object { "$($_.Hash)  $(Split-Path $_.Path -Leaf)" } |
    Set-Content -LiteralPath "$out\SHA256SUMS.txt" -Encoding ASCII
