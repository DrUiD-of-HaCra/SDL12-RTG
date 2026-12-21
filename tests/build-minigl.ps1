$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$dev = if ( $env:AMIGA_DEV_ROOT ) { $env:AMIGA_DEV_ROOT } else { 'C:\Ami\dev' }
$env:PATH = "$dev\toolchain\bin;$env:PATH"
$stage = "$root\build\minigl-sdk"
New-Item -ItemType Directory -Force "$stage\include", "$stage\lib", "$stage\Libs", "$stage\examples", "$PSScriptRoot\bin" | Out-Null
Copy-Item "$root\include\SDL" "$stage\include" -Recurse -Force
Copy-Item "$root\libSDL.a", "$root\build\shared-68020\libSDL12RTG.a", "$root\build\minigl-68020\libGL.a" "$stage\lib" -Force
Copy-Item "$root\build\shared-68020\SDL12RTG.library" "$stage\Libs" -Force
Copy-Item "$PSScriptRoot\minigl.c", "$PSScriptRoot\minigl-cube.c" "$stage\examples" -Force
Copy-Item "$root\COPYING", "$root\docs\MiniGL-SDK.md" $stage -Force
Compress-Archive -Path "$stage\*" -DestinationPath "$root\build\minigl-sdk.zip" -Force
$unpacked = "$root\build\minigl-unpacked"
Expand-Archive "$root\build\minigl-sdk.zip" $unpacked -Force
$r8 = "$root\release\1.2.14-r8\SDL12-RTG.zip"
if ( Test-Path $r8 )
{
    Expand-Archive $r8 "$root\build\minigl-r8" -Force
    & m68k-amigaos-gcc.exe -O2 -Wall -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H "-I$unpacked\include" "$unpacked\examples\minigl.c" "$root\build\minigl-r8\SDL12-RTG\lib\libSDL.a" -lm -o "$PSScriptRoot\bin\minigl-r8"
    if ( $LASTEXITCODE )
    {
        throw 'Cannot build r8 CPU control'
    }
}
foreach ( $cpu in '68020', '68060' )
{
    foreach ( $kind in 'static', 'shared' )
    {
        $lib = if ( $kind -eq 'shared' ) { 'libSDL12RTG.a' } else { 'libSDL.a' }
        $cube = "$PSScriptRoot\bin\minigl-$cpu-$kind-cube"
        & m68k-amigaos-gcc.exe -O2 -Wall -std=gnu99 "-mcpu=$cpu" -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H "-I$unpacked\include" "$unpacked\examples\minigl-cube.c" "$unpacked\lib\libGL.a" "$unpacked\lib\$lib" -lm -o $cube
        if ( $LASTEXITCODE )
        {
            throw "Build failed for $cube"
        }
        foreach ( $binding in 'proc', 'link' )
        {
            $extra = @()
            if ( $binding -eq 'link' )
            {
                $extra = @('-DLINK_GL', "$unpacked\lib\libGL.a")
            }
            $exe = "$PSScriptRoot\bin\minigl-$cpu-$kind-$binding"
            & m68k-amigaos-gcc.exe -O2 -Wall -std=gnu99 "-mcpu=$cpu" -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H "-I$unpacked\include" "$unpacked\examples\minigl.c" @extra "$unpacked\lib\$lib" -lm -o $exe
            if ( $LASTEXITCODE )
            {
                throw "Build failed for $exe"
            }
            Write-Host (Split-Path $exe -Leaf) (Get-FileHash $exe).Hash
        }
    }
}
