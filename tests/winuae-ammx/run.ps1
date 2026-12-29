param ( [switch]$Control, [switch]$SoftFloat, [switch]$Pixels, [switch]$Standard,
        [switch]$Blits, [switch]$Regression, [ValidateRange( 0, 200 )][int]$MHz = 0,
        [ValidateRange( 1, 9 )][int]$IssueCycles = 1 )
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$base = "$root/build/uae-ammx"
$machine = 'C:\Ami\dev\sdl-fork-machine'
$ipc = 'C:/Ami/tools/uae-ipc.py'
$desc = 'Amiga SDL FORK TEST AMMX'
$oldPipe = $env:AMIGA_IPC_PIPE
$oldOpt = $env:WINUAE_SDL_AMMX
$oldCost = $env:WINUAE_SDL_AMMX_CYCLES
if ( $MHz -eq 1 -or ((!$MHz -or $Control -or $Standard) -and $IssueCycles -ne 1) )
{
    throw 'Select 2-200 MHz for CE. IssueCycles requires an enabled CE run.'
}
if ( $Regression -and ($Pixels -or $Blits -or $SoftFloat -or $Control -or $Standard -or $MHz) )
{
    throw 'Regression uses the plain hard-float AMMX profile'
}
if ( $Pixels -and $Blits )
{
    throw 'Select only one workload'
}
$exe = "$base/bin/winuae64.exe"
$dh0 = [IO.Path]::GetFullPath( "$base/dh0" )
$work = "$dh0/AMMX"
$float = if ( $SoftFloat ) { 'soft' } else { 'hard' }
$kind = if ( $Control ) { 'control' } else { 'enabled' }
$client = if ( $Regression ) { 'regression' } elseif ( $Blits ) { 'blits' } elseif ( $Pixels ) { 'pixels' } else { 'accelerator' }
$clients = "$root/tests/bin/classic-$float-ammx"
if ( $Standard )
{
    $Control = $true
    $kind = 'standard'
    $clients = "$root/tests/bin/classic-$float"
}
$out = "$base/results/$client-$float-$kind"
if ( $MHz )
{
    $out += "-ce$MHz-c$IssueCycles"
}
$p = $null
$closed = $false
$nonce = [guid]::NewGuid( ).ToString( 'N' )

# Match the private AMMX test pipe before any shutdown request.
function Find-AmmxPipe
{
    foreach ( $pipe in (Get-ChildItem '\\.\pipe\' | Where-Object Name -Match '^WinUAE(_[0-9]+)?$') )
    {
        $env:AMIGA_IPC_PIPE = $pipe.Name
        $reply = (& python $ipc 'CFG config_description') -join [Environment]::NewLine
        if ( $reply -match ('(?m)^' + [regex]::Escape( $desc ) + '\s*$') )
        {
            return $pipe.Name
        }
    }
}

# Write plain AmigaShell text without a BOM or carriage returns.
function Write-GuestFile( $path, $lines )
{
    [IO.File]::WriteAllText( $path, ($lines -join [char]10) + [char]10, [Text.Encoding]::ASCII )
}

try
{
    if ( Find-AmmxPipe )
    {
        throw 'AMMX profile already running'
    }
    if ( !(Test-Path "$dh0/S/Startup-Sequence") )
    {
        & robocopy "$machine/dh0" $dh0 /E /XJ /COPY:DAT /DCOPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS | Out-Null
        if ( $LASTEXITCODE -ge 8 )
        {
            throw 'Cannot clone private DH0'
        }
    }
    New-Item -ItemType Directory -Force $work,$out | Out-Null
    $cfg = Get-Content "$machine/SDL-Fork.uae" | Where-Object { $_ -notmatch '^(filesystem|uaehf|hardfile|config_description|cpu_compatible|cpu_data_cache|rtg_nocustom|win32.logfile)' }
    $cfg += @("config_description=$desc",'cpu_compatible=false','cpu_data_cache=false','rtg_nocustom=false','win32.logfile=true',
              "filesystem2=rw,DH0:Workbench:$dh0,0","uaehf0=dir,rw,DH0:Workbench:$dh0,0")
    if ( $SoftFloat )
    {
        $cfg = $cfg -replace '^fpu_model=.*$', 'fpu_model=0' -replace '^compfpu=.*$', 'compfpu=false'
    }
    $env:WINUAE_SDL_AMMX_CYCLES = "$IssueCycles"
    if ( $MHz )
    {
        $cfg = $cfg | Where-Object { $_ -notmatch '^(cpu_speed|cpu_frequency|cpu_multiplier|cpu_compatible|cpu_cycle_exact|cpu_memory_cycle_exact|blitter_cycle_exact|cycle_exact|compfpu)=' }
        $cfg += @('cpu_speed=real','cpu_compatible=true','cpu_cycle_exact=true','cpu_memory_cycle_exact=true',
                  'blitter_cycle_exact=true','cycle_exact=true','compfpu=false',"cpu_frequency=$($MHz*1000000)")
    }
    Write-GuestFile "$out/ammx.uae" $cfg
    if ( !(Test-Path "$base/bin/winuae.ini") )
    {
        Write-GuestFile "$base/bin/winuae.ini" @('[WinUAE]','QuickStart=0','RelativePaths=1')
    }
    $items = @($exe,"$base/probe","$clients/$client-static","$clients/$client-shared","$clients/SDL12RTG.library")
    if ( $Regression )
    {
        $items[2] = "$clients/sdl-tests"
        $items[3] = "$clients/blits-shared"
        $items += "$root/tests/bin/SDLTests-baseline"
        Copy-Item $items[5] -Destination "$work/baseline" -Force
        foreach ( $leaf in @('baseline.log','baseline.csv','results.csv') )
        {
            [IO.File]::WriteAllText( "$work/$leaf", '' )
        }
    }
    Get-FileHash -LiteralPath $items | ForEach-Object { $_.Hash + '  ' + [IO.Path]::GetFileName( $_.Path ) } | Set-Content "$out/SHA256SUMS.txt" -Encoding ASCII
    foreach ( $item in $items[2..4] )
    {
        $hash = (Get-FileHash $item).Hash
        $leaf = [IO.Path]::GetFileName( $item )
        if ( !(Select-String -Quiet -LiteralPath "$clients/SHA256SUMS.txt" -Pattern "^$hash  $leaf$") )
        {
            throw "Hash mismatch for $leaf"
        }
    }
    Copy-Item $items[1] -Destination $work -Force
    Copy-Item $items[2] -Destination "$work/accelerator-static" -Force
    Copy-Item $items[3] -Destination "$work/accelerator-shared" -Force
    Copy-Item $items[4] -Destination "$dh0/Libs/SDL12RTG.library" -Force
    $script = @('FailAt 21','Wait 5','Stack 1048576','CD SYS:AMMX')
    if ( $Regression )
    {
        $script += 'SYS:AMMX/baseline --bench SYS:AMMX/baseline.csv >SYS:AMMX/baseline.log'
    }
    $names = @('static','shared')
    $env:WINUAE_SDL_AMMX = '0'
    if ( $Control )
    {
        $script += @('SYS:AMMX/accelerator-static >static.log','SYS:AMMX/accelerator-shared >shared.log')
    }
    else
    {
        $script += 'SYS:AMMX/probe private-uae-test >probe.log'
        $names += 'probe'
        $env:WINUAE_SDL_AMMX = '1'
    }
    foreach ( $name in $names )
    {
        [IO.File]::WriteAllText( "$work/$name.log", '' )
    }
    $script += "Echo $nonce >SYS:AMMX/done"
    Write-GuestFile "$dh0/S/Developer-Autorun" $script
    $started = [DateTime]::UtcNow
    $p = Start-Process -FilePath $exe -WorkingDirectory "$base/bin" -WindowStyle Hidden -PassThru -ArgumentList "-f ""$out/ammx.uae"" -s win32.start_iconified=true -logfile -logflush"
    Write-Host "Private WinUAE $($p.Id) $float $kind"
    $deadline = (Get-Date).AddSeconds( 300 )
    while ( !(Test-Path "$work/done") -or (Get-Content "$work/done" -ErrorAction SilentlyContinue) -ne $nonce )
    {
        if ( $p.HasExited -or (Get-Date) -ge $deadline )
        {
            throw "AMMX guest failed to finish. Inspect $work"
        }
        Start-Sleep -Milliseconds 500
    }
}
finally
{
    if ( $p -and !$p.HasExited -and (Find-AmmxPipe) )
    {
        & python $ipc 'CFG config_description' 'CFG cpu_model' 'CFG cpu_speed' 'CFG cpu_frequency' 'CFG blitter_cycle_exact' 'CFG cachesize' 'CFG cpu_memory_cycle_exact' 'CFG cpu_compatible' 'CFG cpu_cycle_exact' 'CFG cpu_data_cache' 'CFG gfxcard_size' | ForEach-Object { $_.TrimEnd( ) } | Set-Content "$out/emulator.txt" -Encoding ASCII
        & python $ipc IPC_QUIT | Out-Null
        $closed = $p.WaitForExit( 12000 )
    }
    $env:WINUAE_SDL_AMMX = $oldOpt
    $env:WINUAE_SDL_AMMX_CYCLES = $oldCost
    $env:AMIGA_IPC_PIPE = $oldPipe
}
if ( !$closed )
{
    throw 'Private emulator did not shut down cleanly'
}
# Three probe pairs plus 228 per client for the aligned single-row cases.
$expectedPairs = 3
foreach ( $name in $names )
{
    Copy-Item "$work/$name.log" -Destination $out
    $log = [IO.File]::ReadAllText( "$out/$name.log" ).TrimEnd( )
    Write-Host $log
    $flag = if ( $Control ) { 0 } else { 1 }
    if ( $name -ne 'probe' -and $SoftFloat -and
         ($log -notmatch 'AttnFlags=([a-fA-F0-9]+)' -or ([Convert]::ToInt32( $Matches[1], 16 ) -band 0x70)) )
    {
        throw 'Expected no FPU'
    }
    if ( $name -eq 'probe' )
    {
        if ( !$log.EndsWith( 'PASS AMMX guest' ) )
        {
            throw 'Guest instruction check failed'
        }
    }
    elseif ( $Regression )
    {
        if ( ($name -eq 'static' -and !$log.Contains( 'PASS 1910 regression cases' )) -or
             ($name -eq 'shared' -and !$log.EndsWith( 'PASS blits' )) )
        {
            throw "Failed $name regression"
        }
    }
    elseif ( $Blits )
    {
        if ( !$log.EndsWith( 'PASS blits' ) -or !$log.Contains( "attn080=$flag" ) )
        {
            throw "Failed $name blit tests"
        }
    }
    elseif ( $Pixels )
    {
        if ( !$log.EndsWith( 'PASS pixels' ) -or !$log.Contains( "attn080=$flag" ) -or
             !$log.Contains( 'PASS RGB565 to BGRX 65536 colors and 32 row cases' ) -or
             !$log.Contains( 'PASS 48 fills with clipping, pitch, tails and guards' ) )
        {
            throw "Failed $name pixel tests"
        }
    }
    elseif ( !$log.EndsWith( 'PASS accelerator' ) -or !$log.Contains( "attn080=$flag" ) -or !$log.Contains( 'PASS 14 packed copies with guards' ) )
    {
        throw "Failed $name"
    }
    else
    {
        $result = [regex]::Match( $log, 'aligned 320x200x32 attn080=\d\s+ram frames=(\d+)' )
        if ( !$result.Success -or [long]$result.Groups[1].Value -lt 1 )
        {
            throw 'Missing aligned frame count'
        }
        $expectedPairs += 228 + 32000 * [long]$result.Groups[1].Value
    }
}
$file = Get-Item "$base/bin/winuaelog.txt"
if ( $file.LastWriteTimeUtc -lt $started )
{
    throw 'Stale WinUAE log'
}
$hostLog = [IO.File]::ReadAllText( $file.FullName )
$fpu = if ( $SoftFloat ) { 0 } else { 68060 }
$model = [regex]::Match( $hostLog, "CPU=68060, FPU=$fpu( \([^\r\n)]*\))?, MMU=0, JIT=0\.[^\r\n]*" )
if ( !$model.Success )
{
    throw "Expected CPU 68060, FPU $fpu, MMU and JIT disabled"
}
$model.Value | Add-Content "$out/emulator.txt" -Encoding ASCII
if ( $MHz )
{
    $active = [IO.File]::ReadAllText( "$out/emulator.txt" )
    foreach ( $setting in @('cpu_cycle_exact','cpu_memory_cycle_exact','blitter_cycle_exact') )
    {
        if ( $active -notmatch "CFG $setting => 200\s+true" )
        {
            throw "Inactive $setting"
        }
    }
    if ( $active -notmatch "CFG cpu_speed => 200\s+real" -or $active -notmatch "CFG cpu_frequency => 200\s+$($MHz*1000000)\b" )
    {
        throw 'Frequency mismatch'
    }
}
$math = [regex]::Matches( $hostLog, 'SDL AMMX PACK3216=(\d+) PCMPEQW=(\d+) BSEL=(\d+) PAVGB=(\d+) PSUBW=(\d+) PMULL=(\d+) PADDW=(\d+)' )
$timing = [regex]::Matches( $hostLog, 'SDL AMMX CE=(\d+) HZ=(\d+) UNIT=(\d+) COST=(\d+) ISSUED=(\d+) AMMX_UNITS=(\d+) CCK=(\d+)' )
$vectors = [regex]::Matches( $hostLog, 'SDL AMMX UNPACK1632=(\d+) PAND=(\d+) VPERM=(\d+)' )
$counts = [regex]::Matches( $hostLog, 'SDL AMMX LOAD=(\d+) STORE=(\d+)' )
if ( $Control )
{
    'Decoder disabled. No AMMX report.' | Set-Content "$out/counters.txt" -Encoding ASCII
    if ( $counts.Count -or $vectors.Count -or $math.Count -or $timing.Count )
    {
        throw 'Decoder unexpectedly enabled'
    }
}
else
{
    if ( $counts.Count -ne 1 -or $vectors.Count -ne 1 -or $math.Count -ne 1 -or $timing.Count -ne 1 )
    {
        throw 'Expected one emulator counter report'
    }
    $last = $counts[$counts.Count-1]
    $ops = $vectors[0]
    @($last.Value,$ops.Value,$math[0].Value,$timing[0].Value) | Set-Content "$out/counters.txt" -Encoding ASCII
    Write-Host $last.Value
    Write-Host $ops.Value
    $timed = $timing[0].Groups
    $issued = 0L
    foreach ( $record in @($last,$ops,$math[0]) )
    {
        for ( $i = 1; $i -lt $record.Groups.Count; ++$i )
        {
            $issued += [long]$record.Groups[$i].Value
        }
    }
    if ( $MHz )
    {
        $units = [Math]::Floor( [decimal]$issued * 512L * [long]$timed[7].Value * $IssueCycles / ($MHz*1000000) )
        if ( [long]$timed[6].Value -ne $units )
        {
            throw 'AMMX timing mismatch'
        }
    }
    if ( [long]$timed[5].Value -ne $issued -or [int]$timed[1].Value -ne [int][bool]$MHz -or
         ($MHz -and ([int]$timed[2].Value -ne $MHz*1000000 -or [int]$timed[4].Value -ne $IssueCycles)) )
    {
        throw 'Unexpected timing or instruction total'
    }
    # Each client packs 371200 timed groups plus 3 rows for each prefix and width.
    $packGroups = 371200 + 3 * (88+85+85+83+84+87)
    if ( $Blits -and [long]$math[0].Groups[1].Value -ne 2*$packGroups )
    {
        throw 'Unexpected PACK3216 count'
    }
    if ( $Regression -and [long]$math[0].Groups[1].Value -le $packGroups )
    {
        throw 'The SDL-allocated surface missed PACK3216'
    }
    if ( $Blits -or $Regression )
    {
        foreach ( $i in 1..7 )
        {
            if ( [long]$math[0].Groups[$i].Value -lt 1 )
            {
                throw 'Missing AMMX blit operation'
            }
        }
    }
    elseif ( $Pixels )
    {
        # Two clients, each with 256 long rows and five aligned rows per eligible width.
        $unpack = 2 * (256*64 + 5*(8+8+8+8+79+80+160))
        $masks = 2 * (256 + 5*7)
        $fills = 2 * 2 * 3 * (1+3+3+3)
        $fillStores = 2 * 2 * 4 * (25+50+100 + 6*(4+9+18) + 3*(4+9+19))
        # Fixed RAM workloads at 320x200 and 640x480 in both clients.
        $totalPixels = 2 * (32*320*200 + 16*640*480)
        $unpack += $totalPixels / 4
        $masks += 2 * (32*200 + 16*480)
        $fills += 2 * (32+16)
        $fillStores += $totalPixels / 2
        if ( [long]$last.Groups[1].Value -ne 3 -or [long]$last.Groups[2].Value -ne (3+2*$unpack+$fillStores) -or
             [long]$ops.Groups[1].Value -ne $unpack -or [long]$ops.Groups[2].Value -ne (2*$unpack) -or
             [long]$ops.Groups[3].Value -ne (2*$unpack+$masks+$fills) )
        {
            throw 'Unexpected conversion or fill counts'
        }
    }
    else
    {
        # Screen clears can add fill stores, depending on SDL buffer alignment.
        $extra = [long]$last.Groups[2].Value - $expectedPairs
        $calls = [long]$ops.Groups[3].Value
        $prefixLoss = (16000 - ($extra % 16000)) % 16000
        if ( [long]$last.Groups[1].Value -ne $expectedPairs -or $extra -lt 0 -or
             [long]$ops.Groups[1].Value -ne 0 -or [long]$ops.Groups[2].Value -ne 0 -or
             ($prefixLoss % 4) -or ($prefixLoss -gt 4*$calls) -or
             ($extra+$prefixLoss -lt 16000*$calls) -or ($extra+$prefixLoss -gt 32000*$calls) )
        {
            throw "Expected $expectedPairs copy pairs plus whole-screen fills"
        }
    }
}
if ( $Regression )
{
    Copy-Item "$work/baseline.log","$work/baseline.csv" $out
    Copy-Item "$work/results.csv" "$out/fork.csv"
    # Isolate the existing comparator and its expected layout from normal test results.
    $compare = "$base/regression/Projects/SDL12-RTG"
    $machineCopy = "$base/regression/dev/sdl-fork-machine"
    New-Item -ItemType Directory -Force $machineCopy | Out-Null
    Copy-Item "$out/ammx.uae" "$machineCopy/SDL-Fork.uae"
    New-Item -ItemType Directory -Force "$compare/tests/results","$compare/tests/bin","$compare/build/baseline" | Out-Null
    Copy-Item "$root/tests/compare_results.py" "$compare/tests/"
    Copy-Item "$root/build/baseline/libSDL.a" "$compare/build/baseline/"
    Copy-Item "$root/build/libSDL-68020-ammx.a" "$compare/libSDL.a"
    Copy-Item "$root/tests/bin/SDLTests-baseline" "$compare/tests/bin/"
    Copy-Item "$clients/sdl-tests" "$compare/tests/bin/SDLTests-fork"
    Copy-Item "$out/baseline.log","$out/baseline.csv" "$compare/tests/results/"
    Copy-Item "$out/fork.csv" "$compare/tests/results/fork.csv"
    Copy-Item "$out/static.log" "$compare/tests/results/fork.log"
    & python -B "$compare/tests/compare_results.py"
    if ( $LASTEXITCODE )
    {
        throw 'AMMX regression comparison failed'
    }
    Copy-Item "$compare/tests/results/*" $out
}
if ( $Blits )
{
    & python -B "$PSScriptRoot/verify-blits.py" $out
    if ( $LASTEXITCODE )
    {
        throw 'Blit reference mismatch'
    }
}
Write-Host "PASS $client $float $kind MHz=$MHz"
