param ( [string]$DevRoot = $env:AMIGA_DEV_ROOT )
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
Push-Location $root
try
{
    foreach ( $cpu in @( '68030', '68040', '68060', '68020', 'AMMX' ) )
    {
        foreach ( $soft in @( $false, $true ) )
        {
            $target = if ( $cpu -eq 'AMMX' ) { '68020' } else { $cpu }
            $flags = @{ Cpu = $target; SoftFloat = $soft; AMMX = ($cpu -eq 'AMMX'); DevRoot = $DevRoot }
            & ./build.ps1 @flags -Isolated
            & ./build.ps1 @flags -Shared
        }
    }
    & python -B ./tests/package-variants.py
    if ( $LASTEXITCODE )
    {
        throw 'Variant package verification failed'
    }
}
finally
{
    Pop-Location
}
