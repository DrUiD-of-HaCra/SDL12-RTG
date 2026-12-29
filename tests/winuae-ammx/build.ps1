param (
    [switch]$Fetch,
    [string]$MSBuild = 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$uae = "$root\build\uae-ammx"
$oldPath = $env:PATH
$oldCL = $env:CL
$oldLink = $env:LINK
$common = @('/p:PlatformToolset=v145','/p:Configuration=Release','/p:WindowsTargetPlatformVersion=10.0.26100.0',
            "/p:SolutionDir=$uae\src\od-win32\winuae_msvc15\",'/nologo','/v:minimal')

# Log each build separately and surface the last diagnostics on failure.
function Invoke-UaeProject( $project, $options )
{
    $name = [IO.Path]::GetFileNameWithoutExtension( $project )
    Write-Host "Building $name"
    & $MSBuild $project @common @options > "$uae/$name.log"
    if ( $LASTEXITCODE )
    {
        Get-Content "$uae/$name.log" -Tail 12
        throw "Failed to build $name"
    }
}

Push-Location $root
try
{
    $env:PATH = "C:\Ami\dev\git\cmd;$uae\deps\nasm-2.16.03;" + $oldPath
    if ( $Fetch )
    {
        & python -B "$PSScriptRoot/fetch.py"
        if ( $LASTEXITCODE )
        {
            throw 'Cannot prepare WinUAE dependencies'
        }
    }
    & python -B "$PSScriptRoot/patch.py"
    if ( $LASTEXITCODE )
    {
        throw 'Cannot patch WinUAE 6020'
    }
    $env:CL = "/MP5 /I$uae\deps\include /D_CRT_SECURE_NO_WARNINGS"
    Set-Location "$uae/src/od-win32"
    Copy-Item "$uae/deps/aros.rom.cpp" "$uae/src/aros.rom.cpp"
    $generators = @()
    if ( $Fetch -or !(Test-Path 'gencpu_msvc/gencpu.exe') )
    {
        $generators = @('build68k','genlinetoscr','genblitter','gencpu','gencomp')
    }
    foreach ( $gen in $generators )
    {
        $p = $gen + '_msvc'
        Invoke-UaeProject "$p/$p.vcxproj" @('/p:Platform=Win32')
    }
    # The included ProWizard library predates the entry point used by 6020.
    Invoke-UaeProject 'prowizard/prowizard.vcxproj' @('/t:Rebuild','/p:Platform=x64',"/p:OutDir=$uae\deps\lib\x64\",'/p:TargetName=prowizard')
    $prj = (Resolve-Path 'winuae_msvc15/winuae_msvc.vcxproj').Path
    $s = [IO.File]::ReadAllText( $prj )
    $s = $s.Replace( 'zlibstat.lib', 'zs.lib' ).Replace( 'libFLAC_static.lib', 'FLAC.lib' )
    $s = $s.Replace( 'enet_x64.lib', 'enet.lib' ).Replace( 'prowizard_x64.lib', 'prowizard.lib' )
    $s = $s.Replace( 'softfloat.lib;', '' ).Replace( 'c:\dev\include', "$uae\deps\include" )
    $s = $s.Replace( 'C:\dev\lib', "$uae\deps\lib" )
    [IO.File]::WriteAllText( $prj, $s )
    $env:LINK = "/LIBPATH:$uae\deps\lib\x64"
    Invoke-UaeProject $prj @('/p:Platform=x64',"/p:OutDir=$uae\bin\",'/p:TargetName=winuae64',
                            '/p:PreBuildEventUseInBuild=false','/p:PostBuildEventUseInBuild=false')
    & "$PSScriptRoot/build-probe.ps1"
    Write-Host "Built $uae\bin\winuae64.exe and $uae\probe"
}
finally
{
    Pop-Location
    $env:PATH = $oldPath
    $env:CL = $oldCL
    $env:LINK = $oldLink
}
