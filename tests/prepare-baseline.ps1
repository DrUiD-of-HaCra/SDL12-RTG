param ( [switch]$SoftFloat )
$ErrorActionPreference = 'Stop'
$fork = Split-Path $PSScriptRoot -Parent
$root = Split-Path (Split-Path $fork -Parent) -Parent
$dev = "$root\dev"
$env:PATH = "$dev\toolchain\bin;$dev\make\ucrt64\bin;$dev\git\usr\bin;" + $env:PATH
New-Item -ItemType Directory -Force "$fork\build\baseline", "$fork\build\baseline-src" | Out-Null
& "$dev\git\cmd\git.exe" -c "safe.directory=$($fork.Replace('\','/'))" -C $fork archive --format=zip -o "$fork\build\baseline.zip" rtg-baseline
if ( $LASTEXITCODE -ne 0 )
{
    throw 'Cannot archive rtg-baseline tag'
}
Expand-Archive -LiteralPath "$fork\build\baseline.zip" -DestinationPath "$fork\build\baseline-src" -Force
Push-Location "$fork\build\baseline-src"
try
{
    $args = @('-f', 'Makefile.windows', 'CPU=68020', "PREFX=$($dev.Replace('\','/'))/toolchain", "SHELL=$($dev.Replace('\','/'))/git/usr/bin/sh.exe")
    & "$dev\make\ucrt64\bin\mingw32-make.exe" @args clean *> "$fork\build\baseline\clean.log"
    if ( $LASTEXITCODE -ne 0 )
    {
        throw 'Baseline clean failed'
    }
    $ErrorActionPreference = 'Continue'
    & "$dev\make\ucrt64\bin\mingw32-make.exe" @args -j4 all *> "$fork\build\baseline\build.log"
    $buildExit = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    if ( $buildExit -ne 0 )
    {
        throw 'Baseline compilation failed; inspect build/baseline/build.log'
    }
    Copy-Item libSDL.a "$fork\build\baseline\libSDL.a" -Force
    Write-Host 'Built rtg-baseline (68020 + FPU) without changing the SDK.'
    if ( $SoftFloat )
    {
        $override = 'GCCFLAGS := $(subst -mhard-float,-msoft-float,$(GCCFLAGS))'
        Set-Content -LiteralPath 'soft.mk' -Value $override -Encoding ASCII
        $args += @( '-f', 'soft.mk' )
        $ErrorActionPreference = 'Continue'
        & "$dev\make\ucrt64\bin\mingw32-make.exe" @args -B -j4 all *> "$fork\build\baseline\soft.log"
        $buildExit = $LASTEXITCODE
        $ErrorActionPreference = 'Stop'
        if ( $buildExit )
        {
            throw 'Soft-float baseline failed. See build/baseline/soft.log.'
        }
        Copy-Item libSDL.a "$fork\build\baseline\libSDL-soft.a" -Force
    }
}
finally
{
    Pop-Location
}
