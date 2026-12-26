param ( [switch]$Fetch, [switch]$SoftFloat )
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$dev = Join-Path (Split-Path (Split-Path $root -Parent) -Parent) 'dev'
$env:PATH = "$dev/toolchain/bin;" + $env:PATH
$source = "$root/build/aga-games"
$out = "$PSScriptRoot/bin/aga-games"
$target = '68020'
$float = '-mhard-float'
if ( $SoftFloat )
{
    $out += '-soft'
    $target += '-soft'
    $float = '-msoft-float'
}
$lib = "$root/build/libSDL-$target.a"
New-Item -ItemType Directory -Force $source, $out | Out-Null
$games = @{
    snake = @( '6e54ea6d0965bff16ac947c19bc06d3c', '372a7479f854c4a7999a15f460677340cb8223bba4d0315a8d2d67a845b0b617' )
    gravity = @( '3249c675314c97f97e60ea6546f21354', 'd2fbb19708a32fad8698603fa117b884271dd9f8d96e90c40a1a0fc609362f44' )
}
$inputs = @( "$PSScriptRoot/aga-games.c", $lib )
foreach ( $game in $games.Keys )
{
    $file = "$source/$game.c"
    if ( $Fetch -and !(Test-Path -LiteralPath $file) )
    {
        $id = $games[$game][0]
        Invoke-WebRequest -UseBasicParsing -Uri "https://gist.githubusercontent.com/cellularmitosis/$id/raw/$game.c" -OutFile $file
    }
    if ( (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $games[$game][1] )
    {
        throw "Unexpected source for $game"
    }
    $defines = @( ('-DGAME_' + $game.ToUpperInvariant( )) )
    if ( $SoftFloat -and $game -eq 'gravity' )
    {
        $defines += '-DGAME_SOFT_DOUBLE'
    }
    & m68k-amigaos-gcc.exe -O2 -mcpu=68020 $float -mcrt=nix20 -std=gnu99 -D_HAVE_STDINT_H @defines "-I$source" "-I$root/include" "-I$root/include/SDL" "$PSScriptRoot/aga-games.c" $lib -lm -o "$out/$game"
    if ( $LASTEXITCODE )
    {
        throw "Cannot link $game"
    }
    $inputs += @( $file, "$out/$game" )
}
Get-FileHash -LiteralPath $inputs -Algorithm SHA256 |
    ForEach-Object { "$($_.Hash)  $(Split-Path $_.Path -Leaf)" } |
    Set-Content -LiteralPath "$out/SHA256SUMS.txt" -Encoding ASCII
