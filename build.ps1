param([ValidateSet('68020','68030','68040','68060')][string]$Cpu='68020',[switch]$Install)
$ErrorActionPreference='Stop'
$amiRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$dev=Join-Path $amiRoot 'dev'
$env:PATH="$dev\toolchain\bin;$dev\make\ucrt64\bin;$dev\git\usr\bin;"+$env:PATH
Push-Location $PSScriptRoot
try {
 New-Item -ItemType Directory -Force build | Out-Null
 $config="cpu=$Cpu; gcc16; O2; hard-float; nix20; classic-no-AMMX"
 $args=@('-f','Makefile.windows',"CPU=$Cpu","PREFX=$($dev.Replace('\','/'))/toolchain","SHELL=$($dev.Replace('\','/'))/git/usr/bin/sh.exe")
 if(!(Test-Path build/config.txt) -or [IO.File]::ReadAllText("$PSScriptRoot\build\config.txt") -ne $config){
  & "$dev\make\ucrt64\bin\mingw32-make.exe" @args clean *> build/clean.log
  if($LASTEXITCODE -ne 0){throw 'SDL clean failed'}
 }
 $ErrorActionPreference='Continue'
 & "$dev\make\ucrt64\bin\mingw32-make.exe" @args -j4 all *> build/build.log
 $buildExit=$LASTEXITCODE
 $ErrorActionPreference='Stop'
 if($buildExit -ne 0){Get-Content build/build.log -Tail 60;throw 'SDL compilation failed'}
 [IO.File]::WriteAllText("$PSScriptRoot\build\config.txt",$config)
 Copy-Item libSDL.a "build/libSDL-$Cpu.a" -Force
 Write-Host "Built SDL12-RTG for $Cpu + FPU."
 if($Install){
  $installed="$dev\sdk\lib\libSDL.a"
  $backup="$dev\sdk\lib\libSDL-before-rtg-fork.a"
  if(!(Test-Path $backup)){Copy-Item $installed $backup}
  Copy-Item libSDL.a $installed -Force
  Copy-Item FORK-README.txt "$dev\sdk\SDL-RTG-FORK.txt" -Force
  Write-Host 'Installed fork in dev/sdk/lib; previous library retained.'
 }
}finally{Pop-Location}
