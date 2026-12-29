param ( [ValidateSet( '68020', '68030', '68040', '68060' )][string]$Cpu = '68020', [switch]$Install, [switch]$Shared, [switch]$SoftFloat, [switch]$AMMX, [switch]$Isolated, [string]$DevRoot = $env:AMIGA_DEV_ROOT )
$ErrorActionPreference = 'Stop'
$amiRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if ( !$DevRoot )
{
    $DevRoot = Join-Path $amiRoot 'dev'
}
$dev = (Resolve-Path -LiteralPath $DevRoot).Path
$env:PATH = "$dev\toolchain\bin;$dev\make\ucrt64\bin;$dev\git\usr\bin;" + $env:PATH
Push-Location $PSScriptRoot
try
{
    New-Item -ItemType Directory -Force build | Out-Null
    $config = "cpu=$Cpu; gcc16; O2; hard-float; nix20; classic-no-AMMX"
    $args = @('-f', 'Makefile.windows', "CPU=$Cpu", "PREFX=$($dev.Replace('\','/'))/toolchain", "SHELL=$($dev.Replace('\','/'))/git/usr/bin/sh.exe")
    $target = $Cpu
    if ( $SoftFloat )
    {
        $target += '-soft'
        $args += 'FLOAT=soft'
    }
    if ( $AMMX )
    {
        $target += '-ammx'
        $args += 'AMMX=1'
    }
    if ( $Shared )
    {
        & "$dev\make\ucrt64\bin\mingw32-make.exe" @args -j4 shared > build/shared-build.log
        if ( $LASTEXITCODE -ne 0 )
        {
            throw 'Shared SDL build failed. See build/shared-build.log.'
        }
        if ( $Install )
        {
            Copy-Item "build/shared-$target/libSDL12RTG.a" "$dev/sdk/lib/"
            New-Item -ItemType Directory -Force "$dev/sdk/Libs" | Out-Null
            Copy-Item "build/shared-$target/SDL12RTG.library" "$dev/sdk/Libs/"
        }
        Write-Host "Built build/shared-$target/SDL12RTG.library and libSDL12RTG.a"
        return
    }
    if ( $SoftFloat -or $AMMX -or $Isolated )
    {
        & "$dev\make\ucrt64\bin\mingw32-make.exe" @args -j4 isolated > build/soft-build.log
        if ( $LASTEXITCODE )
        {
            throw "Build failed for $target. See build/soft-build.log."
        }
        if ( $Install )
        {
            Copy-Item "build/libSDL-$target.a" "$dev/sdk/lib/libSDL.a"
        }
        Write-Host "Built build/libSDL-$target.a"
        return
    }
    if ( !(Test-Path build/config.txt) -or [IO.File]::ReadAllText( "$PSScriptRoot\build\config.txt" ) -ne $config )
    {
        & "$dev\make\ucrt64\bin\mingw32-make.exe" @args clean *> build/clean.log
        if ( $LASTEXITCODE -ne 0 )
        {
            throw 'SDL clean failed'
        }
    }
    $ErrorActionPreference = 'Continue'
    & "$dev\make\ucrt64\bin\mingw32-make.exe" @args -j4 all *> build/build.log
    $buildExit = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    if ( $buildExit -ne 0 )
    {
        Get-Content build/build.log -Tail 60
        throw 'SDL compilation failed'
    }
    [IO.File]::WriteAllText( "$PSScriptRoot\build\config.txt", $config )
    Copy-Item libSDL.a "build/libSDL-$Cpu.a" -Force
    Write-Host "Built SDL12-RTG for $Cpu + FPU."
    if ( $Install )
    {
        $installed = "$dev\sdk\lib\libSDL.a"
        $backup = "$dev\sdk\lib\libSDL-before-rtg-fork.a"
        if ( !(Test-Path $backup) )
        {
            Copy-Item $installed $backup
        }
        Copy-Item libSDL.a $installed -Force
        Copy-Item FORK-README.txt "$dev\sdk\SDL-RTG-FORK.txt" -Force
        Write-Host 'Installed fork in dev/sdk/lib; previous library retained.'
    }
}
finally
{
    Pop-Location
}
