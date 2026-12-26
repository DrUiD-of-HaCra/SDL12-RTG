param ( [switch]$Shared, [switch]$CD32, [switch]$Joystick, [switch]$WorkerExample )
$ErrorActionPreference = 'Stop'
$fork = Split-Path $PSScriptRoot -Parent
$root = Split-Path (Split-Path $fork -Parent) -Parent
$machine = "$root\dev\sdl-fork-machine"
$ipc = "$root\tools\uae-ipc.py"
if ( !(Test-Path "$machine\dh0\S\Startup-Sequence") )
{
    New-Item -ItemType Directory -Force "$machine\dh0" | Out-Null
    & robocopy "$root\dev\machine\dh0" "$machine\dh0" /E /COPY:DAT /DCOPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS | Out-Null
    if ( $LASTEXITCODE -ge 8 )
    {
        throw 'Could not clone test system'
    }
}
$profile = [IO.File]::ReadAllText( "$root\dev\machine\Development.uae" ).Replace( 'Amiga RTG DEVELOPMENT', 'Amiga SDL FORK TEST' ).Replace( "$root\dev\machine\dh0", "$machine\dh0" )
[IO.File]::WriteAllText( "$machine\SDL-Fork.uae", $profile, [Text.Encoding]::ASCII )
[IO.File]::WriteAllText( "$machine\dh0\S\Developer-Autorun", "Wait 5`nExecute Projects:SDL12-RTG/tests/AutoRun`n", [Text.Encoding]::ASCII )
$oldPipe = $env:AMIGA_IPC_PIPE
try
{
    foreach ( $pipe in (Get-ChildItem '\\.\pipe\'|Where-Object Name -Match '^WinUAE(_[0-9]+)?$') )
    {
        $env:AMIGA_IPC_PIPE = $pipe.Name
        try
        {
            $reply = (& python $ipc 'CFG config_description' 2>$null)-join "`n"
        }
        catch
        {
            continue
        }
        if ( $reply -match '(?m)^Amiga SDL FORK TEST\s*$' )
        {
            & python $ipc 'IPC_QUIT'|Out-Null
            Start-Sleep -Milliseconds 700
        }
    }
}
finally
{
    $env:AMIGA_IPC_PIPE = $oldPipe
}
foreach ( $name in @('finished.txt', 'baseline.csv', 'baseline.log', 'fork.csv', 'fork.log') )
{
    if ( Test-Path "$PSScriptRoot\results\$name" )
    {
        Remove-Item -LiteralPath "$PSScriptRoot\results\$name"
    }
}
$script = "FailAt 21`nStack 1048576`nCD Projects:SDL12-RTG/tests`nbin/SDLTests-baseline --bench results/baseline.csv >results/baseline.log`nbin/SDLTests-fork --check results/fork.csv >results/fork.log`n"
if ( $Shared )
{
    Copy-Item -LiteralPath "$fork\build\shared-68020\SDL12RTG.library" -Destination "$machine\dh0\Libs\SDL12RTG.library" -ErrorAction Stop
    [IO.File]::WriteAllText( "$PSScriptRoot\results\shared.log", '' )
    $script += "bin/SDLTests-shared >results/shared.log`n"
}
$variants = @( 'static' )
if ( $Shared )
{
    $variants += 'shared'
}
$probes = [ordered]@{
    'api-macros' = 'API macros'
    'api-audit' = 'API audit'
    'migration' = 'SDL 1\.2\.15'
    'rtg-modes' = 'RTG modes'
    'yuv' = 'YUV'
    'stretch' = 'stretch'
    'surface-bench' = 'surface benchmark'
    'page-flip' = 'page flip'
}
foreach ( $kind in $variants )
{
    foreach ( $name in $probes.Keys )
    {
        [IO.File]::WriteAllText( "$PSScriptRoot\results\$name-$kind.log", '' )
        $probeArgs = if ( $name -eq 'surface-bench' ) { ' --check' } else { '' }
        $script += "bin/$name-$kind$probeArgs >results/$name-$kind.log`n"
    }
    [IO.File]::WriteAllText( "$PSScriptRoot\results\rtg-blit-$kind.log", '' )
    $script += "bin/rtg-blit-$kind >results/rtg-blit-$kind.log`n"
    [IO.File]::WriteAllText( "$PSScriptRoot\results\window-updates-$kind.log", '' )
    $script += "bin/window-updates-$kind >results/window-updates-$kind.log`n"
    [IO.File]::WriteAllText( "$PSScriptRoot\results\ahi-$kind.log", '' )
    $script += "bin/ahi-$kind >results/ahi-$kind.log`n"
    [IO.File]::WriteAllText( "$PSScriptRoot\results\thread-timer-$kind.log", '' )
    $script += "bin/thread-timer-$kind >results/thread-timer-$kind.log`n"
    if ( $WorkerExample )
    {
        [IO.File]::WriteAllText( "$PSScriptRoot\results\worker-timer-$kind.log", '' )
        $script += "Projects:SDL12-RTG/build/examples/$kind/worker-timer >results/worker-timer-$kind.log`n"
        [IO.File]::WriteAllText( "$PSScriptRoot\results\condition-$kind.log", '' )
        $script += "Projects:SDL12-RTG/build/examples/$kind/condition >results/condition-$kind.log`n"
    }
    [IO.File]::WriteAllText( "$PSScriptRoot\results\grab-iconv-$kind.log", '' )
    $script += "bin/grab-iconv-$kind >results/grab-iconv-$kind.log`n"
    [IO.File]::WriteAllText( "$PSScriptRoot\results\classic-api-$kind.log", '' )
    $moduleArg = if ( $Shared ) { ' --resident' } else { '' }
    $script += "bin/classic-api-$kind$moduleArg >results/classic-api-$kind.log`n"
    [IO.File]::WriteAllText( "$PSScriptRoot\results\gamepad-$kind.log", '' )
    $script += "bin/gamepad-$kind --fixture >results/gamepad-$kind.log`n"
}
$joystickTests = $variants + 'samples'
$joyReady = "$PSScriptRoot\results\joystick-ready.txt"
$inject = $CD32 -or $Joystick
if ( $inject )
{
    [IO.File]::WriteAllText( $joyReady, '' )
    $script += "Echo READY >results/joystick-ready.txt`n"
}
foreach ( $kind in $joystickTests )
{
    [IO.File]::WriteAllText( "$PSScriptRoot\results\joystick-$kind.log", '' )
    $joyArg = ''
    if ( $inject -and $kind -ne 'samples' )
    {
        $joyArg = if ( $CD32 ) { ' --cd32' } else { ' --joystick' }
    }
    $script += "bin/joystick-$kind$joyArg >results/joystick-$kind.log`n"
}
$script += "Echo DONE >results/finished.txt`n"
[IO.File]::WriteAllText( "$PSScriptRoot\AutoRun", $script, [Text.Encoding]::ASCII )
$args = '-f "' + $machine + '\SDL-Fork.uae" -s win32.start_iconified=true'
if ( $CD32 )
{
    $args += ' -s joyport1mode=cd32joy'
}
$process = Start-Process "$root\tools\WinUAE\winuae64.exe" -ArgumentList $args -WindowStyle Hidden -PassThru
$process.Id|Set-Content "$machine\process-id.txt"
Write-Host "SDL fork test instance PID $($process.Id)"
$deadline = (Get-Date).AddMinutes( 5 )
$sent = $false
while ( !(Test-Path "$PSScriptRoot\results\finished.txt") )
{
    if ( $inject -and !$sent -and (Get-Item -LiteralPath $joyReady).Length )
    {
        try
        {
            foreach ( $pipe in (Get-ChildItem '\\.\pipe\' | Where-Object Name -Match '^WinUAE(_[0-9]+)?$') )
            {
                $env:AMIGA_IPC_PIPE = $pipe.Name
                $reply = (& python $ipc 'CFG config_description' 2>$null) -join "`n"
                if ( $reply -match '(?m)^Amiga SDL FORK TEST\s*$' )
                {
                    # Check the SDL state in both clients. WinUAE can report 404 even on delivery.
                    $buttons = @( 'EVT JOY2_FIRE_BUTTON 1' )
                    if ( $CD32 )
                    {
                        $buttons = @( 'EVT JOY2_CD32_BLUE 1', 'EVT JOY2_CD32_PLAY 1' )
                    }
                    & python $ipc 'EVT JOY2_RIGHT 1' 'EVT JOY2_UP 1' @buttons
                    $sent = $true
                    break
                }
            }
        }
        finally
        {
            $env:AMIGA_IPC_PIPE = $oldPipe
        }
    }
    if ( $process.HasExited )
    {
        throw 'Test emulator exited'
    }
    if ( (Get-Date)-gt $deadline )
    {
        throw 'Test timeout'
    }
    Start-Sleep -Milliseconds 500
}
foreach ( $kind in @('baseline', 'fork') )
{
    $log = [IO.File]::ReadAllText( "$PSScriptRoot\results\$kind.log" )
    Write-Host $log
    if ( $log -notmatch 'PASS: SDL tests completed' -or $log -match '(?m)^FAIL' )
    {
        throw "$kind tests failed"
    }
}
if ( $Shared )
{
    $sharedLog = [IO.File]::ReadAllText( "$PSScriptRoot\results\shared.log" )
    Write-Host $sharedLog
    if ( $sharedLog -notmatch '(?m)^PASS: shared SDL client completed\s*$' )
    {
        throw 'Shared SDL client failed'
    }
}
foreach ( $kind in $variants )
{
    foreach ( $name in $probes.Keys )
    {
        $log = [IO.File]::ReadAllText( "$PSScriptRoot\results\$name-$kind.log" )
        Write-Host $log
        if ( $log.TrimEnd( ) -notmatch "(?m)^PASS $($probes[$name])\z" -or $log -match '(?m)^FAIL' )
        {
            throw "$name checks failed for $kind"
        }
    }
    $blit = [IO.File]::ReadAllText( "$PSScriptRoot\results\rtg-blit-$kind.log" )
    Write-Host $blit
    if ( $blit -notmatch '(?m)^PASS RTG blits\s*$' -or $blit -match '(?m)^FAIL' )
    {
        throw "RTG blit checks failed: $kind"
    }
    $updates = [IO.File]::ReadAllText( "$PSScriptRoot\results\window-updates-$kind.log" )
    Write-Host $updates
    if ( $updates -notmatch '(?m)^PASS window updates\s*$' -or $updates -match '(?m)^FAIL' )
    {
        throw "Window updates failed for $kind"
    }
    $ahi = [IO.File]::ReadAllText( "$PSScriptRoot\results\ahi-$kind.log" )
    Write-Host $ahi
    if ( $ahi -notmatch '(?m)^PASS AHI audio\s*$' -or $ahi -match '(?m)^FAIL' -or
         [regex]::Matches( $ahi, '(?m) ok=1\r?$' ).Count -ne 24 )
    {
        throw "AHI client failed: $kind"
    }
    $threadLog = [IO.File]::ReadAllText( "$PSScriptRoot\results\thread-timer-$kind.log" )
    Write-Host $threadLog
    if ( $threadLog -notmatch '(?m)^PASS threads and timers\s*$' -or $threadLog -match '(?m)^FAIL' )
    {
        throw "Thread/timer client failed: $kind"
    }
    if ( $WorkerExample )
    {
        $example = [IO.File]::ReadAllText( "$PSScriptRoot\results\worker-timer-$kind.log" )
        Write-Host $example
        if ( $example -notmatch '(?m)^Worker returned 5 after \d+ ms\s*$' )
        {
            throw "Worker example failed: $kind"
        }
        $condition = [IO.File]::ReadAllText( "$PSScriptRoot\results\condition-$kind.log" )
        Write-Host $condition
        if ( $condition -notmatch '(?m)^Signal completed 1 job\. 7 squared = 49\s*$' -or
             $condition -notmatch '(?m)^Broadcast completed the other two jobs\. 9 squared = 81, 12 squared = 144\s*$' -or
             $condition -match 'failed' )
        {
            throw "Condition example failed: $kind"
        }
    }
    $log = [IO.File]::ReadAllText( "$PSScriptRoot\results\grab-iconv-$kind.log" )
    $classic = [IO.File]::ReadAllText( "$PSScriptRoot\results\classic-api-$kind.log" )
    Write-Host $classic
    if ( $classic -notmatch '(?m)^PASS classic SDL APIs\s*$' -or $classic -match '(?m)^FAIL' )
    {
        throw "Classic API client failed: $kind"
    }
    Write-Host $log
    if ( $log -notmatch '(?m)^PASS grab and iconv client completed\s*$' -or $log -match '(?m)^FAIL' )
    {
        throw "Grab/iconv client failed: $kind"
    }
    $pads = [IO.File]::ReadAllText( "$PSScriptRoot\results\gamepad-$kind.log" )
    Write-Host $pads
    if ( !$pads.TrimEnd( ).EndsWith( 'PASS gamepad' ) -or $pads -match '(?m)^FAIL' )
    {
        throw "Gamepad test failed: $kind"
    }
}
foreach ( $kind in $joystickTests )
{
    $log = [IO.File]::ReadAllText( "$PSScriptRoot\results\joystick-$kind.log" )
    Write-Host $log
    if ( $log -notmatch '(?m)^PASS joystick\s*$' -or $log -match '(?m)^FAIL' )
    {
        throw "Joystick test failed: $kind"
    }
    if ( $CD32 -and $kind -ne 'samples' -and $log -notmatch 'Port 2 CD32 Joypad buttons=7' )
    {
        throw "CD32 controller not detected: $kind"
    }
}
& python "$PSScriptRoot\compare_results.py"
if ( $LASTEXITCODE -ne 0 )
{
    throw 'SDL result comparison failed'
}
# Close only the isolated SDL test profile; leave the user's systems running.
$oldPipe = $env:AMIGA_IPC_PIPE
try
{
    foreach ( $pipe in (Get-ChildItem '\\.\pipe\'|Where-Object Name -Match '^WinUAE(_[0-9]+)?$') )
    {
        $env:AMIGA_IPC_PIPE = $pipe.Name
        try
        {
            $reply = (& python $ipc 'CFG config_description' 2>$null)-join "`n"
        }
        catch
        {
            continue
        }
        if ( $reply -match '(?m)^Amiga SDL FORK TEST\s*$' )
        {
            & python $ipc 'IPC_QUIT'|Out-Null
        }
    }
}
finally
{
    $env:AMIGA_IPC_PIPE = $oldPipe
}
