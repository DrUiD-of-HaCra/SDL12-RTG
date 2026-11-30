$ErrorActionPreference='Stop'
$fork=Split-Path $PSScriptRoot -Parent
$root=Split-Path (Split-Path $fork -Parent) -Parent
$machine="$root\dev\sdl-fork-machine"
$ipc="$root\tools\uae-ipc.py"
if(!(Test-Path "$machine\dh0\S\Startup-Sequence")){
 New-Item -ItemType Directory -Force "$machine\dh0" | Out-Null
 & robocopy "$root\dev\machine\dh0" "$machine\dh0" /E /COPY:DAT /DCOPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS | Out-Null
 if($LASTEXITCODE -ge 8){throw 'Could not clone test system'}
}
$profile=[IO.File]::ReadAllText("$root\dev\machine\Development.uae").Replace('Amiga RTG DEVELOPMENT','Amiga SDL FORK TEST').Replace("$root\dev\machine\dh0","$machine\dh0")
[IO.File]::WriteAllText("$machine\SDL-Fork.uae",$profile,[Text.Encoding]::ASCII)
[IO.File]::WriteAllText("$machine\dh0\S\Developer-Autorun","Wait 5`nExecute Projects:SDL12-RTG/tests/AutoRun`n",[Text.Encoding]::ASCII)
$oldPipe=$env:AMIGA_IPC_PIPE
try{foreach($pipe in (Get-ChildItem '\\.\pipe\'|Where-Object Name -Match '^WinUAE(_[0-9]+)?$')){
 $env:AMIGA_IPC_PIPE=$pipe.Name;try{$reply=(& python $ipc 'CFG config_description' 2>$null)-join "`n"}catch{continue}
 if($reply -match '(?m)^Amiga SDL FORK TEST\s*$'){ & python $ipc 'IPC_QUIT'|Out-Null;Start-Sleep -Milliseconds 700 }
}}finally{$env:AMIGA_IPC_PIPE=$oldPipe}
foreach($name in @('finished.txt','baseline.csv','baseline.log','fork.csv','fork.log')){
 if(Test-Path "$PSScriptRoot\results\$name"){Remove-Item -LiteralPath "$PSScriptRoot\results\$name"}
}
$script="FailAt 21`nStack 1048576`nCD Projects:SDL12-RTG/tests`nbin/SDLTests-baseline --bench results/baseline.csv >results/baseline.log`nbin/SDLTests-fork --check results/fork.csv >results/fork.log`nEcho DONE >results/finished.txt`n"
[IO.File]::WriteAllText("$PSScriptRoot\AutoRun",$script,[Text.Encoding]::ASCII)
$args='-f "'+$machine+'\SDL-Fork.uae" -s win32.start_iconified=true'
$process=Start-Process "$root\tools\WinUAE\winuae64.exe" -ArgumentList $args -WindowStyle Hidden -PassThru
$process.Id|Set-Content "$machine\process-id.txt"
Write-Host "SDL fork test instance PID $($process.Id)"
$deadline=(Get-Date).AddMinutes(5)
while(!(Test-Path "$PSScriptRoot\results\finished.txt")){
 if($process.HasExited){throw 'Test emulator exited'}
 if((Get-Date)-gt $deadline){throw 'Test timeout'}
 Start-Sleep -Milliseconds 500
}
foreach($kind in @('baseline','fork')){
 $log=[IO.File]::ReadAllText("$PSScriptRoot\results\$kind.log");Write-Host $log
 if($log -notmatch 'PASS: SDL tests completed' -or $log -match '(?m)^FAIL'){throw "$kind tests failed"}
}
& python "$PSScriptRoot\compare_results.py"
if($LASTEXITCODE -ne 0){throw 'SDL result comparison failed'}
# Close only the isolated SDL test profile; leave the user's systems running.
$oldPipe=$env:AMIGA_IPC_PIPE
try{foreach($pipe in (Get-ChildItem '\\.\pipe\'|Where-Object Name -Match '^WinUAE(_[0-9]+)?$')){
 $env:AMIGA_IPC_PIPE=$pipe.Name;try{$reply=(& python $ipc 'CFG config_description' 2>$null)-join "`n"}catch{continue}
 if($reply -match '(?m)^Amiga SDL FORK TEST\s*$'){ & python $ipc 'IPC_QUIT'|Out-Null }
}}finally{$env:AMIGA_IPC_PIPE=$oldPipe}
