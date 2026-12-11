param ( [switch]$Shared )
$ErrorActionPreference = 'Stop'
$fork = Split-Path $PSScriptRoot -Parent
$root = Split-Path (Split-Path $fork -Parent) -Parent
$bin = "$root\dev\toolchain\bin"
$env:PATH = "$bin;" + $env:PATH
if ( !(Test-Path "$fork\build\config.txt") -or [IO.File]::ReadAllText( "$fork\build\config.txt" ) -notmatch '^cpu=68020;' )
{
    throw 'Run Build.cmd with the default 68020 target before comparing against rtg-baseline.'
}
New-Item -ItemType Directory -Force "$PSScriptRoot\bin", "$PSScriptRoot\results" | Out-Null
foreach ( $kind in @('baseline', 'fork') )
{
    $lib = if ( $kind -eq 'baseline' )
    {
        "$fork\build\baseline\libSDL.a"
    }
    else
    {
        "$fork\libSDL.a"
    }
    & "$bin\m68k-amigaos-gcc.exe" "$PSScriptRoot\sdl-tests.c" -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H "-I$fork\include" "-I$fork\include\SDL" $lib -lm -o "$PSScriptRoot\bin\SDLTests-$kind"
    if ( $LASTEXITCODE -ne 0 )
    {
        throw "SDL test build failed: $kind"
    }
}
if ( $Shared )
{
    & "$bin\m68k-amigaos-gcc.exe" "$PSScriptRoot\shared-client.c" -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H "-I$fork\include" "$fork\build\shared-68020\libSDL12RTG.a" -lm -o "$PSScriptRoot\bin\SDLTests-shared"
    if ( $LASTEXITCODE -ne 0 )
    {
        throw 'Shared SDL client build failed'
    }
}
$libraries = @{ static = "$fork\libSDL.a" }
if ( $Shared )
{
    $libraries.shared = "$fork\build\shared-68020\libSDL12RTG.a"
}
foreach ( $kind in $libraries.Keys )
{
    & "$bin\m68k-amigaos-gcc.exe" "$PSScriptRoot\classic-api.c" -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H "-I$fork\include" $libraries[$kind] -lm -o "$PSScriptRoot\bin\classic-api-$kind"
    if ( $LASTEXITCODE -ne 0 )
    {
        throw "Classic API client build failed: $kind"
    }
    & "$bin\m68k-amigaos-gcc.exe" "$PSScriptRoot\grab-iconv.c" -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H "-I$fork\include" $libraries[$kind] -lm -o "$PSScriptRoot\bin\grab-iconv-$kind"
    if ( $LASTEXITCODE -ne 0 )
    {
        throw "Grab/iconv client build failed: $kind"
    }
}
