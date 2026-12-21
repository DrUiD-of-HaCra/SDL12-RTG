param ( [ValidateSet('none','nodriver','Warp','Quark')][string]$Driver = 'none', [switch]$Cycles, [switch]$SwapOnly )
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$ami = Split-Path (Split-Path $root -Parent) -Parent
$source = "$ami\dev\sdl-fork-machine"
$machine = "$root\build\gl-$Driver"
$dh0 = "$machine\dh0"
$work = "$machine\probe"
$profile = "Amiga SDL FORK TEST MiniGL $Driver"
$ipc = "$ami\tools\uae-ipc.py"
$oldPipe = $env:AMIGA_IPC_PIPE

# Select only the requested private profile before any control command.
function Find-MiniGLPipe
{
    foreach ( $pipe in (Get-ChildItem '\\.\pipe\' | Where-Object Name -Match '^WinUAE(_[0-9]+)?$') )
    {
        $env:AMIGA_IPC_PIPE = $pipe.Name
        try
        {
            $reply = & python $ipc 'CFG config_description' 2>$null
            if ( $reply -contains $profile )
            {
                return $true
            }
        }
        catch
        {
            continue
        }
    }
    return $false
}

try
{
    if ( Find-MiniGLPipe )
    {
        throw "Profile already running $profile"
    }
    New-Item -ItemType Directory -Force $work, $dh0 | Out-Null
    if ( !(Test-Path "$dh0\S\Startup-Sequence") )
    {
        & robocopy "$source\dh0" $dh0 /E /COPY:DAT /DCOPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS /XF minigl.library Warp3D.library soft3d.library | Out-Null
        if ( $LASTEXITCODE -ge 8 )
        {
            throw 'Cannot clone private DH0'
        }
    }
    $emu = "$ami\tools\WinUAE\winuae64.exe"
    $cfg = Get-Content "$source\SDL-Fork.uae" | Where-Object { $_ -notmatch '^(filesystem2|uaehf\d+|uaeboard|native_code|fpu_msvc_long_double|config_description)=' }
    $cfg = $cfg -replace '^cachesize=.*','cachesize=16384' -replace '^cpu_compatible=.*','cpu_compatible=false' -replace '^cpu_data_cache=.*','cpu_data_cache=false'
    $cfg += "config_description=$profile", "filesystem2=rw,DH0:Workbench:$dh0,0", "filesystem2=rw,DH1:Probe:$work,-128", 'fpu_msvc_long_double=true'
    if ( $Driver -eq 'Quark' )
    {
        $quark = "$ami\Projects\FatalRacing-Amiga\GPU\quark\QuarkTexNG\WinUAE"
        New-Item -ItemType Directory -Force "$machine\plugins" | Out-Null
        Copy-Item "$quark\winuae64.exe", "$quark\quarktexng-windows-x86-64.dll" $machine -Force
        Copy-Item "$quark\plugins\quarktexng-windows-x86-64.dll" "$machine\plugins" -Force
        $emu = "$machine\winuae64.exe"
        $cfg += 'native_code=true'
    }
    $driverRoot = if ( $Driver -eq 'Quark' ) { 'boot-Quark' } else { 'boot-Warp' }
    $libs = "$ami\RTG31\ROLLER\$driverRoot\Libs"
    if ( $Driver -ne 'none' )
    {
        Copy-Item "$libs\minigl.library" "$dh0\Libs" -Force
    }
    if ( $Driver -in 'Warp','Quark' )
    {
        Copy-Item "$libs\Warp3D.library", "$libs\soft3d.library" "$dh0\Libs" -Force
    }
    Copy-Item "$root\build\minigl-unpacked\Libs\SDL12RTG.library" "$dh0\Libs" -Force
    Copy-Item "$PSScriptRoot\bin\minigl-*" $work -Force
    $lines = @('FailAt 21','Wait 3','Stack 1048576','CD Probe:')
    $names = @()
    if ( Test-Path "$root\build\SDLTests-preGL" )
    {
        Copy-Item "$root\build\SDLTests-preGL" $work -Force
        $lines += 'SDLTests-preGL >preGL.log'
        $names += 'preGL'
    }
    foreach ( $kind in 'static','shared' )
    {
        foreach ( $mode in 'software','opengl','auto','errors' )
        {
            $names += "$kind-$mode"
            $lines += "minigl-68020-$kind-proc $mode >$kind-$mode.log"
        }
        if ( $Driver -in 'none','nodriver' )
        {
            $names += "$kind-no-blit"
            $lines += "minigl-68020-$kind-proc no-blit >$kind-no-blit.log"
        }
        if ( $Driver -in 'Warp','Quark' )
        {
            $names += "$kind-cube"
            $lines += "minigl-68020-$kind-cube bench >$kind-cube.log"
            $names += "$kind-blit"
            $lines += "minigl-68020-$kind-proc blit >$kind-blit.log"
            $names += "$kind-input"
            $lines += "minigl-68020-$kind-proc input >$kind-input.log"
            $names += "$kind-link", "$kind-060"
            $lines += "minigl-68020-$kind-link opengl LIBS:minigl.library >$kind-link.log", "minigl-68060-$kind-proc opengl >$kind-060.log"
            if ( $Cycles )
            {
                $names += "$kind-cycles"
                $lines += "minigl-68020-$kind-proc cycles >$kind-cycles.log"
            }
        }
    }
    if ( $Driver -eq 'none' -and (Test-Path "$work\minigl-r8") )
    {
        foreach ( $kind in 'r8','68020-static-proc' )
        {
            $names += "$kind-present"
            $lines += "minigl-$kind present >$kind-present.log"
        }
    }
    if ( $SwapOnly )
    {
        $sdk = "$root\build\minigl-unpacked"
        $env:PATH = "$ami\dev\toolchain\bin;$env:PATH"
        & m68k-amigaos-gcc.exe -O2 -Wall -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H "-I$sdk\include" "$PSScriptRoot\minigl-swap.c" "$sdk\lib\libGL.a" "$sdk\lib\libSDL12RTG.a" -lm -o "$work\minigl-swap"
        if ( $LASTEXITCODE )
        {
            throw 'Cannot build swap probe'
        }
        $lines = @('FailAt 21','Wait 3','Stack 1048576','CD Probe:','minigl-swap >swap.log')
        $names = @('swap')
    }
    $marker = [guid]::NewGuid().ToString('N')
    foreach ( $name in $names )
    {
        [IO.File]::WriteAllText( "$work\$name.log", '' )
    }
    $lines += "Echo $marker >finished"
    [IO.File]::WriteAllText( "$dh0\S\Developer-Autorun", ($lines -join [char]10) + [char]10, [Text.Encoding]::ASCII )
    Set-Content "$machine\MiniGL.uae" $cfg -Encoding Ascii
    $process = Start-Process $emu -WorkingDirectory (Split-Path $emu -Parent) -ArgumentList "-f ""$machine\MiniGL.uae"" -s win32.start_iconified=true" -WindowStyle Hidden -PassThru
    $deadline = (Get-Date).AddMinutes( 4 )
    $modules = @()
    do
    {
        Start-Sleep -Milliseconds 400
        if ( $process.HasExited -or (Get-Date) -gt $deadline )
        {
            throw "MiniGL $Driver did not finish"
        }
        if ( $Driver -eq 'Quark' )
        {
            $process.Refresh( )
            $modules += $process.Modules.ModuleName | Where-Object { $_ -match 'quark|opengl|nvoglv|atiogl|ig.*icd' }
        }
    }
    until ( (Test-Path "$work\finished") -and (Get-Content "$work\finished") -eq $marker )
    $out = "$PSScriptRoot\results\minigl-$Driver"
    if ( $SwapOnly )
    {
        $out += '-swap'
    }
    New-Item -ItemType Directory -Force $out | Out-Null
    $modules | Sort-Object -Unique | Set-Content "$out\modules.txt"
    $failed = @()
    foreach ( $name in $names )
    {
        Copy-Item "$work\$name.log" $out -Force
        $log = Get-Content "$out\$name.log" -Raw
        $valid = $log -match 'PASS\s*$' -and $log -notmatch '(?m)^FAIL\b|^mismatch'
        if ( $name -eq 'preGL' )
        {
            $valid = $log -match 'PASS: shared SDL client completed'
        }
        if ( $Driver -in 'none','nodriver' -and $name -like '*-opengl' )
        {
            $valid = $log -match 'GL unavailable: .+' -and $log -match 'FAIL\s*$' -and $log -notmatch 'software bpp'
        }
        if ( $name -like '*-auto' )
        {
            $fallback = $log -match 'GL unavailable:' -and $log -match 'software bpp'
            $valid = $valid -and ($fallback -eq ($Driver -in 'none','nodriver'))
        }
        if ( $name -like '*-cycles' )
        {
            $valid = $valid -and ($log -match 'cycle=10 ') -and ([regex]::Matches( $log, 'context depth=' ).Count -eq 31)
        }
        if ( !$valid )
        {
            $failed += $name
        }
        Write-Host $name "valid=$valid"
    }
    if ( $Driver -eq 'Quark' -and (!( $modules -match 'quark' ) -or !( $modules -match 'nvoglv|atiogl|ig.*icd' )) )
    {
        $failed += 'host OpenGL modules'
    }
    Get-FileHash "$work\minigl-*", "$dh0\Libs\SDL12RTG.library", "$dh0\Libs\*3d.library", "$dh0\Libs\minigl*.library", $emu | ForEach-Object { "$($_.Hash) $(Split-Path $_.Path -Leaf)" } | Set-Content "$out\sha256.txt"
    if ( $failed.Count )
    {
        throw "Failed checks $failed"
    }
}
finally
{
    if ( $process -and !$process.HasExited -and (Find-MiniGLPipe) )
    {
        & python $ipc 'IPC_QUIT' | Out-Null
    }
    $env:AMIGA_IPC_PIPE = $oldPipe
}
