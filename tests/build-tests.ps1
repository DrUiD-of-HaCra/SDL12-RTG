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
$joyFlags = @( '-O2', '-std=gnu99', '-mcpu=68020', '-mhard-float', '-mcrt=nix20',
               '-D_HAVE_STDINT_H', '-DNO_AMIGADEBUG', "-I$fork\include", "-I$fork\include\SDL" )
& "$bin\m68k-amigaos-gcc.exe" "$PSScriptRoot\joystick.c" @joyFlags -DSDL_CLASSIC_RTG -DTEST_JOY_SAMPLES $libraries.static -lm -o "$PSScriptRoot\bin\joystick-samples"
if ( $LASTEXITCODE -ne 0 )
{
    throw 'Joystick sample test build failed'
}
foreach ( $kind in $libraries.Keys )
{
    $internal = @()
    if ( $kind -eq 'static' )
    {
        $internal += '-DTEST_INTERNAL'
    }
    & "$bin\m68k-amigaos-gcc.exe" "$PSScriptRoot\migration.c" @joyFlags @internal $libraries[$kind] -lm -o "$PSScriptRoot\bin\migration-$kind"
    if ( $LASTEXITCODE )
    {
        throw "Migration client build failed: $kind"
    }
    & "$bin\m68k-amigaos-gcc.exe" "$PSScriptRoot\api-audit.c" @joyFlags @internal $libraries[$kind] -lm -o "$PSScriptRoot\bin\api-audit-$kind"
    if ( $LASTEXITCODE )
    {
        throw "API audit client build failed: $kind"
    }
    & "$bin\m68k-amigaos-gcc.exe" "$PSScriptRoot\api-macros.c" @joyFlags $libraries[$kind] -lm -o "$PSScriptRoot\bin\api-macros-$kind"
    if ( $LASTEXITCODE )
    {
        throw "API macro client build failed: $kind"
    }
    foreach ( $name in @( 'ahi', 'ahi-bench', 'rtg-blit', 'window-updates', 'rtg-modes', 'yuv', 'stretch', 'surface-bench', 'page-flip' ) )
    {
        & "$bin\m68k-amigaos-gcc.exe" "$PSScriptRoot\$name.c" -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H "-I$fork\include" $libraries[$kind] -lm -o "$PSScriptRoot\bin\$name-$kind"
        if ( $LASTEXITCODE -ne 0 )
        {
            throw "Test client build failed for $name ($kind)"
        }
    }
    & "$bin\m68k-amigaos-gcc.exe" "$PSScriptRoot\thread-timer.c" -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H "-I$fork\include" $libraries[$kind] -lm -o "$PSScriptRoot\bin\thread-timer-$kind"
    if ( $LASTEXITCODE -ne 0 )
    {
        throw "Thread/timer client build failed: $kind"
    }
    & "$bin\m68k-amigaos-gcc.exe" "$PSScriptRoot\joystick.c" @joyFlags $libraries[$kind] -lm -o "$PSScriptRoot\bin\joystick-$kind"
    if ( $LASTEXITCODE -ne 0 )
    {
        throw "Joystick client build failed: $kind"
    }
    foreach ( $name in @( 'gamepad', 'gamepad-probe' ) )
    {
        & "$bin\m68k-amigaos-gcc.exe" "$PSScriptRoot\$name.c" @joyFlags $libraries[$kind] -lm -o "$PSScriptRoot\bin\$name-$kind"
        if ( $LASTEXITCODE )
        {
            throw "Gamepad client build failed for $name ($kind)"
        }
    }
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
