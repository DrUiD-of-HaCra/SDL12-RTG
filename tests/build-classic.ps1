param ( [switch]$SoftFloat, [switch]$AMMX )
$ErrorActionPreference = 'Stop'
$fork = Split-Path $PSScriptRoot -Parent
$dev = Join-Path (Split-Path (Split-Path $fork -Parent) -Parent) 'dev'
$env:PATH = "$dev\toolchain\bin;" + $env:PATH
$target = '68020'
$float = 'hard'
if ( $SoftFloat )
{
    $target += '-soft'
    $float = 'soft'
}
if ( $AMMX )
{
    $target += '-ammx'
}
$output = "$PSScriptRoot\bin\classic-$float"
if ( $AMMX )
{
    $output += '-ammx'
}
New-Item -ItemType Directory -Force $output | Out-Null
$flags = @( '-mcpu=68020', "-m$float-float", '-mcrt=nix20', '-std=gnu99', '-O2',
            '-D_HAVE_STDINT_H', "-I$fork\include", "-I$fork\include\SDL" )
$libs = @{
    static = "$fork\build\libSDL-$target.a"
    shared = "$fork\build\shared-$target\libSDL12RTG.a"
}
Copy-Item -LiteralPath "$fork\build\shared-$target\SDL12RTG.library" -Destination $output
foreach ( $kind in $libs.Keys )
{
    foreach ( $name in @( 'aga', 'accelerator', 'blits', 'pixels', 'window-updates', 'ahi', 'rtg-modes' ) )
    {
        & m68k-amigaos-gcc.exe @flags "$PSScriptRoot\$name.c" $libs[$kind] -lm -o "$output\$name-$kind"
        if ( $LASTEXITCODE )
        {
            throw "Failed to build $name-$kind ($float)"
        }
    }
}
& m68k-amigaos-gcc.exe @flags "$PSScriptRoot\sdl-tests.c" $libs.static -lm -o "$output\sdl-tests"
if ( $LASTEXITCODE )
{
    throw "Failed to build sdl-tests ($float)"
}
if ( $SoftFloat )
{
    & m68k-amigaos-gcc.exe @flags "$PSScriptRoot\sdl-tests.c" "$fork\build\baseline\libSDL-soft.a" -lm -o "$output\baseline"
    if ( $LASTEXITCODE )
    {
        throw 'Failed to link the soft-float baseline. Run tests/prepare-baseline.ps1 -SoftFloat first.'
    }
}
Get-ChildItem -LiteralPath $output -File |
    Where-Object Name -ne 'SHA256SUMS.txt' |
    Get-FileHash -Algorithm SHA256 |
    ForEach-Object { "$($_.Hash)  $(Split-Path $_.Path -Leaf)" } |
    Set-Content -LiteralPath "$output\SHA256SUMS.txt" -Encoding ASCII
