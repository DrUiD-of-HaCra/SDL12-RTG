param ( [switch]$Mixed, [switch]$Empty )
if ( $Mixed -and $Empty )
{
    throw "Select one disc mode"
}
# Use an isolated copy of the SDL disk and a generated audio-only CUE.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$ami = Split-Path (Split-Path $root -Parent) -Parent
$source = "$ami\dev\sdl-fork-machine"
$ipc = "$ami\tools\uae-ipc.py"
$work = "$root\build\cdda"
$disk = "$work\dh0"
$oldPipe = $env:AMIGA_IPC_PIPE
$env:PATH = "$ami\dev\toolchain\bin;" + $env:PATH

# Verify the private configuration before sending any IPC command.
function Find-SdlDiscProfile
{
    foreach ( $pipe in (Get-ChildItem '\\.\pipe\' | Where-Object Name -Match '^WinUAE(_[0-9]+)?$') )
    {
        $env:AMIGA_IPC_PIPE = $pipe.Name
        $cfg = (& python $ipc 'CFG config_description') -join "`n"
        if ( $cfg -match '(?m)^Amiga SDL FORK TEST CDDA\s*$' )
        {
            return $true
        }
    }
    return $false
}

try
{
    if ( Find-SdlDiscProfile )
    {
        throw 'CD audio test is already running'
    }
    New-Item -ItemType Directory -Force $work, $disk | Out-Null
    if ( !(Test-Path "$disk\S\Startup-Sequence") )
    {
        & robocopy "$source\dh0" $disk /E /COPY:DAT /DCOPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS | Out-Null
        if ( $LASTEXITCODE -ge 8 )
        {
            throw 'Cannot copy SDL test disk'
        }
    }
    Copy-Item "$root\build\shared-68020\SDL12RTG.library" "$disk\Libs" -Force
    foreach ( $kind in 'static','shared' )
    {
        $lib = if ( $kind -eq 'static' ) { "$root\libSDL.a" } else { "$root\build\shared-68020\libSDL12RTG.a" }
        & m68k-amigaos-gcc.exe "$PSScriptRoot\cd-audio.c" -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H "-I$root\include" $lib -lm -o "$work\disc-$kind"
        if ( $LASTEXITCODE )
        {
            throw "Cannot build $kind"
        }
    }
    # Fourteen seconds of digital silence in raw 44.1 kHz stereo CD sectors.
    [IO.File]::WriteAllBytes( "$work\audio.bin", (New-Object byte[] (1050 * 2352)) )
    $cue = @('FILE "audio.bin" BINARY','  TRACK 01 AUDIO','    INDEX 01 00:00:00','  TRACK 02 AUDIO','    INDEX 01 00:06:00')
    if ( $Mixed )
    {
        $cue[1] = '  TRACK 01 MODE1/2352'
    }
    [IO.File]::WriteAllLines( "$work\audio.cue", $cue, [Text.Encoding]::ASCII )
    $cfg = Get-Content "$source\SDL-Fork.uae" | Where-Object { $_ -notmatch '^(filesystem2|uaehf\d+|config_description|scsi|cdimage\d+)=' }
    $image = if ( $Empty ) { ',image' } else { "$work\audio.cue,image" }
    $cfg += 'config_description=Amiga SDL FORK TEST CDDA', "filesystem2=rw,DH0:Workbench:$disk,0", "filesystem2=rw,DH1:Probe:$work,-128", 'scsi=true', "cdimage0=$image"
    [IO.File]::WriteAllLines( "$work\CDDA.uae", $cfg, [Text.Encoding]::ASCII )
    $token = [guid]::NewGuid().ToString( 'N' )
    $mode = if ( $Empty ) { 'empty' } elseif ( $Mixed ) { 'mixed' } else { 'audio' }
    $last = if ( $Empty ) { 'empty' } elseif ( $Mixed ) { 'mixed unload-image' } else { 'audio' }
    $lines = @('FailAt 21','Wait 3','Stack 1048576','CD Probe:','Set SDL_CDROM disabled','disc-static disabled >disabled-static.log','disc-shared disabled >disabled-shared.log','Set SDL_CDROM uaescsi.device:0',"disc-static $mode >$mode-static.log","disc-shared $last >$mode-shared.log","Echo $token >done")
    [IO.File]::WriteAllText( "$disk\S\Developer-Autorun", ($lines -join "`n") + "`n", [Text.Encoding]::ASCII )
    $proc = Start-Process "$ami\tools\WinUAE\winuae64.exe" -ArgumentList "-f ""$work\CDDA.uae"" -s win32.start_iconified=true" -WindowStyle Hidden -PassThru
    $until = (Get-Date).AddSeconds( 75 )
    do
    {
        Start-Sleep -Milliseconds 500
        if ( $proc.HasExited -or (Get-Date) -gt $until )
        {
            throw 'CD test interrupted'
        }
    }
    until ( (Test-Path "$work\done") -and (Get-Content "$work\done") -eq $token )
    foreach ( $kind in 'static','shared' )
    {
        if ( (Get-Content "$work\disabled-$kind.log" -Raw) -notmatch 'PASS CD audio\s*$' )
        {
            throw "Failed disabled drive check $kind"
        }
        $data = Get-Content "$work\$mode-$kind.log" -Raw
        Write-Host $data
        if ( $data -notmatch 'PASS CD audio\s*$' )
        {
            throw "Failed CD audio $kind"
        }
    }
}
finally
{
    if ( $proc -and !$proc.HasExited -and (Find-SdlDiscProfile) )
    {
        & python $ipc IPC_QUIT | Out-Null
        [void]$proc.WaitForExit( 10000 )
    }
    $env:AMIGA_IPC_PIPE = $oldPipe
}
