param (
    [ValidateSet( 'Soft', 'AGA', 'PiStorm3', 'PiStorm4B', 'V4', 'C2P' )][string]$Profile = 'Soft',
    [ValidateSet( '68020', '68030', '68040', '68060' )][string]$Cpu = '68020',
    [int]$MHz = 0,
    [switch]$NTSC,
    [switch]$Games,
    [switch]$AMMX,
    [switch]$SoftFloat,
    [ValidateSet( 'before', 'after', 'system', 'bm', 'bm_040' )][string]$Phase = 'before'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) -Parent
$machine = "$root\dev\sdl-fork-machine"
$ipc = "$root\tools\uae-ipc.py"
$description = 'Amiga SDL FORK TEST'
$oldPipe = $env:AMIGA_IPC_PIPE
$bench = 'c2p'
if ( $MHz )
{
    if ( $Profile -ne 'C2P' -or $MHz -lt 1 -or $MHz -gt 100 )
    {
        throw 'Frequency is available for C2P only (1-100 MHz)'
    }
    $bench = if ( $Phase -eq 'before' ) { 'c2p-before' } else { 'c2p-after' }
}

# Select only the SDL test emulator, even if other projects are running.
function Find-SdlTestPipe
{
    foreach ( $pipe in (Get-ChildItem '\\.\pipe\' | Where-Object Name -Match '^WinUAE(_[0-9]+)?$') )
    {
        $env:AMIGA_IPC_PIPE = $pipe.Name
        $reply = (& python $ipc 'CFG config_description') -join "`n"
        if ( $reply -match ('(?m)^' + [regex]::Escape( $description ) + '\s*$') )
        {
            return $pipe.Name
        }
    }
}

$base = [IO.File]::ReadAllText( "$machine\SDL-Fork.uae" )
if ( !$base.Contains( "config_description=$description" ) -or !$base.Contains( "DH0:Workbench:$machine\dh0," ) )
{
    throw 'Prepare the private machine with tests/run-tests.ps1 first.'
}
$float = 'hard'
$base = $base.Replace( 'rtg_nocustom=true', 'rtg_nocustom=false' )
if ( $SoftFloat -and $Profile -ne 'AGA' )
{
    throw 'Use -SoftFloat with the AGA profile'
}
if ( $Profile -eq 'Soft' -or $SoftFloat )
{
    if ( $SoftFloat )
    {
        $base = $base.Replace( 'gfxcard_size=32', 'gfxcard_size=0' )
    }
    $float = 'soft'
    $base = $base.Replace( 'cpu_model=68060', 'cpu_model=68020' ).Replace( 'fpu_model=68060', 'fpu_model=0' )
    $base = $base.Replace( 'compfpu=true', 'compfpu=false' )
}
elseif ( $Profile -in @( 'AGA', 'C2P' ) )
{
    $base = $base.Replace( 'gfxcard_size=32', 'gfxcard_size=0' )
    if ( $Profile -eq 'C2P' )
    {
        # Isolate benchmark runs from the SDL regression runner and its IPC commands.
        $private = "$root\dev\sdl-c2p-machine"
        $base = $base.Replace( $machine, $private ).Replace( "config_description=$description", "config_description=$description C2P" )
        $machine = $private
        $description += ' C2P'
        if ( !(Test-Path "$machine\dh0\S\Startup-Sequence") )
        {
            & robocopy "$root\dev\machine\dh0" "$machine\dh0" /E /COPY:DAT /DCOPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS | Out-Null
            if ( $LASTEXITCODE -ge 8 )
            {
                throw 'Could not clone the C2P test system'
            }
        }
        $float = 'soft'
        $fpu = if ( $Cpu -in @( '68020', '68030' ) ) { '0' } else { $Cpu }
        $base = $base.Replace( 'cpu_model=68060', "cpu_model=$Cpu" ).Replace( 'fpu_model=68060', "fpu_model=$fpu" )
        $base = $base.Replace( 'compfpu=true', 'compfpu=false' )
        if ( $MHz )
        {
            $base = $base.Replace( 'cpu_speed=max', 'cpu_speed=real' ).Replace( 'cycle_exact=false', 'cycle_exact=true' )
            $base += "`ncpu_frequency=$($MHz * 1000000)`n"
        }
    }
}
else
{
    # These settings change only the emulator throttle. They cannot emulate a board.
    $reference = Get-Content -LiteralPath "$root\RTG31\Amiga-RTG-$Profile-approx.uae"
    $throttle = @($reference | Where-Object { $_ -match '^cpu_throttle=-?[0-9.]+$' })
    if ( $throttle.Count -ne 1 )
    {
        throw 'Missing or ambiguous CPU throttle'
    }
    $base += "`n$throttle`n"
}
$run = "results/classic-$Profile"
if ( $SoftFloat )
{
    $run += '-Soft'
}
$bin = "bin/classic-$float"
if ( $AMMX )
{
    if ( $Profile -notin @( 'V4', 'Soft' ) )
    {
        throw 'Use -AMMX with V4 or Soft for fallback checks'
    }
    $run += '-AMMX'
    $bin += '-ammx'
}
if ( $NTSC )
{
    if ( $Profile -ne 'AGA' )
    {
        throw 'NTSC is available for the AGA profile'
    }
    $base += "`nntsc=true`n"
    $run += '-NTSC'
}
if ( $Profile -eq 'C2P' )
{
    $run += "-$Cpu"
    $bin = "Projects:SDL12-RTG/build/$bench"
    if ( $MHz )
    {
        $run += "-$MHz-$Phase"
    }
}
if ( $Games )
{
    if ( $Profile -ne 'AGA' )
    {
        throw 'Use -Games with the AGA profile'
    }
    $run += '-Games'
    $bin = 'bin/aga-games'
    if ( $SoftFloat )
    {
        $bin += '-soft'
    }
}
$out = "$PSScriptRoot/$run"
New-Item -ItemType Directory -Force $out | Out-Null
$checks = [ordered]@{}
$script = "FailAt 21`nStack 1048576`nCD Projects:SDL12-RTG/tests`n"
if ( $Profile -eq 'C2P' )
{
    $script += "Set SDL_VIDEODRIVER AGA`n"
    if ( $MHz -and $Phase -in @( 'system', 'bm', 'bm_040' ) )
    {
        $script += "Set SDL_AMIGA_C2P $Phase`n"
    }
    $checks['C2PBench'] = 'PASS C2P'
}
elseif ( $Profile -ne 'AGA' )
{
    foreach ( $kind in @( 'static', 'shared' ) )
    {
        $checks["accelerator-$kind"] = 'PASS accelerator'
        if ( $Profile -eq 'Soft' )
        {
            $checks["window-updates-$kind"] = 'PASS window updates'
            $checks["rtg-modes-$kind"] = 'PASS RTG modes'
            $checks["ahi-$kind"] = 'PASS AHI audio'
        }
    }
    $checks['bench'] = 'PASS window updates'
    if ( $Profile -eq 'Soft' )
    {
        $checks['baseline'] = 'PASS: SDL tests completed'
        $checks['sdl-tests'] = 'PASS: SDL tests completed'
    }
}
if ( $Games )
{
    $script += "Set SDL_VIDEODRIVER AGA`n"
    foreach ( $name in @( 'snake', 'gravity' ) )
    {
        $hash = (Get-FileHash -LiteralPath "$PSScriptRoot/$bin/$name" -Algorithm SHA256).Hash
        if ( !(Select-String -Quiet -LiteralPath "$PSScriptRoot/$bin/SHA256SUMS.txt" -Pattern "^$hash  $name$") )
        {
            throw "Unexpected game test executable $name"
        }
        $checks[$name] = 'PASS AGA game'
    }
}
elseif ( $Profile -in @( 'Soft', 'AGA' ) )
{
    $checks['aga-static'] = 'PASS AGA'
    $checks['aga-shared'] = 'PASS AGA'
    $checks['aga-040-static'] = 'PASS AGA'
    $checks['aga-040-shared'] = 'PASS AGA'
    $checks['aga-system-static'] = 'PASS AGA'
    $checks['aga-system-shared'] = 'PASS AGA'
}
foreach ( $test in $checks.Keys )
{
    $command = $test
    if ( $MHz -and $Phase -ne 'before' )
    {
        $command += ' --flip'
    }
    if ( $test -like 'accelerator-*' -and $Profile -eq 'Soft' )
    {
        $command += ' --no-fpu'
    }
    if ( $test -eq 'bench' )
    {
        $command = 'window-updates-static --bench'
    }
    if ( $test -eq 'baseline' )
    {
        $command += " --bench $run/baseline.csv"
    }
    if ( $test -eq 'sdl-tests' )
    {
        $command += " --check $run/fork.csv"
    }
    if ( $test -eq 'aga-static' -and $Profile -eq 'Soft' )
    {
        $script += "Set SDL_VIDEODRIVER AGA`n"
    }
    if ( $test -like 'aga-040-*' )
    {
        $script += "Set SDL_AMIGA_C2P bm_040`n"
        $command = $test.Replace( 'aga-040-', 'aga-' )
    }
    if ( $test -like 'aga-system-*' )
    {
        $script += "Set SDL_AMIGA_C2P system`n"
        $command = $test.Replace( 'aga-system-', 'aga-' )
    }
    $script += "$bin/$command >$run/$test.log`n"
}
$script += "Echo DONE >$run/finished.txt`n"
$startup = "$machine\dh0\S\Developer-Autorun"
$lib = "$machine\dh0\Libs\SDL12RTG.library"
$uae = "$out\classic.uae"
$process = $null
try
{
    if ( Find-SdlTestPipe )
    {
        throw 'Another SDL test is running'
    }
    $prevStartup = [IO.File]::ReadAllBytes( $startup )
    $prevLib = $null
    if ( $Profile -ne 'C2P' -and !$Games )
    {
        $prevLib = [IO.File]::ReadAllBytes( $lib )
    }
    foreach ( $test in $checks.Keys )
    {
        [IO.File]::WriteAllText( "$out\$test.log", '' )
    }
    [IO.File]::WriteAllText( "$out\finished.txt", '' )
    [IO.File]::WriteAllText( $uae, $base, [Text.Encoding]::ASCII )
    [IO.File]::WriteAllText( "$out\Run", $script, [Text.Encoding]::ASCII )
    if ( $Profile -eq 'C2P' )
    {
        $hash = (Get-FileHash -LiteralPath "$PSScriptRoot/../build/$bench/C2PBench" -Algorithm SHA256).Hash
        if ( !(Select-String -Quiet -LiteralPath "$PSScriptRoot/../build/$bench/SHA256SUMS.txt" -Pattern "^$hash  C2PBench$") )
        {
            throw 'C2PBench has changed since the last build'
        }
        Copy-Item -LiteralPath "$PSScriptRoot/../build/$bench/SHA256SUMS.txt" -Destination $out
    }
    else
    {
        Copy-Item -LiteralPath "$PSScriptRoot/$bin/SHA256SUMS.txt" -Destination $out
        if ( !$Games )
        {
            Copy-Item -LiteralPath "$PSScriptRoot/$bin/SDL12RTG.library" -Destination $lib
        }
    }
    [IO.File]::WriteAllText( $startup, "Wait 5`nExecute Projects:SDL12-RTG/tests/$run/Run`n", [Text.Encoding]::ASCII )
    $process = Start-Process "$root\tools\WinUAE\winuae64.exe" -WindowStyle Hidden -PassThru -ArgumentList "-f ""$uae"" -s win32.start_iconified=true"
    $seconds = if ( $Profile -eq 'Soft' ) { 320 } else { 200 }
    $deadline = (Get-Date).AddSeconds( $seconds )
    while ( $true )
    {
        try
        {
            if ( [IO.File]::ReadAllText( "$out\finished.txt" ).Trim( ) -eq 'DONE' )
            {
                break
            }
        }
        catch [IO.IOException]
        {
            # AmigaShell can hold the file exclusively during Echo.
        }
        if ( $process.HasExited -or (Get-Date) -gt $deadline )
        {
            throw "$Profile failed to finish"
        }
        Start-Sleep -Milliseconds 500
    }
    foreach ( $test in $checks.Keys )
    {
        $log = [IO.File]::ReadAllText( "$out\$test.log" )
        if ( !$log.TrimEnd( ).EndsWith( $checks[$test] ) -or $log -match 'FAIL' )
        {
            throw "Failed $Profile $test $log"
        }
        if ( $test -like 'accelerator-*' -and
             ($log -notmatch 'PASS 14 packed copies with guards' -or
              $log -notmatch 'aligned 320x200x32 attn080=0') )
        {
            throw "Missing 68k copy checks in $test"
        }
        if ( $test -like 'aga-*' )
        {
            $monitor = if ( $NTSC ) { '0001' } else { '0002' }
            if ( $log -notmatch "mode=${monitor}1000" -or $log -notmatch "mode=${monitor}9004" -or
                 ($NTSC -and $log -notmatch '640x200x8 pitch=640 mode=00019000') )
            {
                throw "Unexpected AGA video standard in $test"
            }
            if ( $log -notmatch 'obscured flip refused and resumed' -or
                 $log -notmatch 'pages 320x200 9 frames verified' -or
                 $log -notmatch 'pages 640x400 9 frames verified' -or
                 ($float -eq 'soft' -and $log -notmatch 'AttnFlags=0003') )
            {
                throw "Incomplete AGA checks in $test"
            }
        }
    }
    if ( $Profile -eq 'Soft' )
    {
        $reference = Import-Csv "$out/baseline.csv"
        $actual = Import-Csv "$out/fork.csv"
        if ( $actual.Count -ne 9 -or (Compare-Object $reference $actual -Property test,checksum) -or
             !(Select-String -Quiet -Path "$out/sdl-tests.log" -Pattern '^PASS 1910 regression cases$') )
        {
            throw 'Soft-float regression or pixel checksum mismatch'
        }
    }
    Write-Host "PASS $Profile ($float)"
}
finally
{
    try
    {
        if ( $process -and !$process.HasExited -and (Find-SdlTestPipe) )
        {
            & python $ipc 'CFG cpu_model' 'CFG fpu_model' 'CFG cachesize' 'CFG gfxcard_size' 'CFG cpu_throttle' 'CFG cpu_speed' 'CFG cpu_frequency' 'CFG cpu_multiplier' 'CFG cpu_cycle_exact' 'CFG cpu_memory_cycle_exact' 'CFG blitter_cycle_exact' 'CFG chipset' |
                Set-Content -LiteralPath "$out\emulator.txt" -Encoding ASCII
            & python $ipc 'IPC_QUIT' | Out-Null
            $process.WaitForExit( 10000 ) | Out-Null
        }
    }
    finally
    {
        $env:AMIGA_IPC_PIPE = $oldPipe
        if ( $prevLib )
        {
            [IO.File]::WriteAllBytes( $lib, $prevLib )
        }
        if ( $null -ne $prevStartup )
        {
            [IO.File]::WriteAllBytes( $startup, $prevStartup )
        }
    }
}
