# build.ps1 - compila la version nativa de Harvest Moon en esta PC (Windows).
#
# Lo abre build.bat (doble clic). La primera vez descarga, en
# build\tools, un compilador de C (llvm-mingw) y SDL3 (ventana,
# sonido, controles), unos 190 MB en total; despues ya no descarga nada.
# Deja HarvestMoonNative.exe y SDL3.dll en la carpeta del proyecto.
#
# Los chips de la consola (imagen y sonido) se toman de native\chips; si esa
# carpeta no esta, de la recompilacion (HM_RECOMP, o ..\HarvestMoonSNESRecomp).

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'      # Invoke-WebRequest es lentisimo con la barra
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$root  = Split-Path -Parent $PSScriptRoot
$tools = Join-Path $root 'build\tools'
$old = Join-Path $root 'build\herramientas'   # the folder's name before 0.2 / su nombre antes de la 0.2
if ((Test-Path $old) -and -not (Test-Path $tools)) { Move-Item $old $tools }
New-Item -ItemType Directory -Force $tools | Out-Null

$llvmName = 'llvm-mingw-20251021-ucrt-x86_64'
$llvmUrl  = "https://github.com/mstorsjo/llvm-mingw/releases/download/20251021/$llvmName.zip"
$llvmSha  = '0a0ce4733b54de8c4858ecfc2a08447de57728dccf9fbf7fcba3ce7e0d0c6af8'
$sdlName  = 'SDL3-3.4.10'
$sdlUrl   = 'https://github.com/libsdl-org/SDL/releases/download/release-3.4.10/SDL3-devel-3.4.10-mingw.zip'
$sdlSha   = '5b2bc8589974391e7b3fa4d1bca6c4e09657254afeea57bb4dbe239932188695'

function Get-Tool($url, $sha, $zip, $what) {
  if (Test-Path $zip) {
    if ((Get-FileHash $zip -Algorithm SHA256).Hash -eq $sha) { return }
    Remove-Item $zip
  }
  Write-Host "Downloading / Descargando $what..."
  Invoke-WebRequest -Uri $url -OutFile "$zip.part" -UseBasicParsing
  if ((Get-FileHash "$zip.part" -Algorithm SHA256).Hash -ne $sha) {
    Remove-Item "$zip.part"
    throw "The download of $what is not the expected file / La descarga de $what no coincide con la esperada."
  }
  Move-Item "$zip.part" $zip
}

$llvmDir = Join-Path $tools $llvmName
if (-not (Test-Path "$llvmDir\bin\x86_64-w64-mingw32-clang.exe")) {
  $zip = Join-Path $tools "$llvmName.zip"
  Get-Tool $llvmUrl $llvmSha $zip 'the compiler / el compilador (llvm-mingw, 180 MB)'
  Write-Host 'Unpacking the compiler, a couple of minutes / Descomprimiendo el compilador, un par de minutos...'
  tar -xf $zip -C $tools
  if ($LASTEXITCODE -ne 0) { throw 'Could not unpack the compiler / No se pudo descomprimir el compilador.' }
}
$sdlDir = Join-Path $tools $sdlName
if (-not (Test-Path "$sdlDir\x86_64-w64-mingw32\bin\SDL3.dll")) {
  $zip = Join-Path $tools 'SDL3-devel-3.4.10-mingw.zip'
  Get-Tool $sdlUrl $sdlSha $zip 'SDL3 (5 MB)'
  tar -xf $zip -C $tools
  if ($LASTEXITCODE -ne 0) { throw 'Could not unpack SDL3 / No se pudo descomprimir SDL3.' }
}

# los chips de la consola y hm_ram.h
$chips = Join-Path $root 'native\chips'
if (-not (Test-Path "$chips\snes\ppu.c")) {
  $recomp = $env:HM_RECOMP
  if (-not $recomp) {
    foreach ($c in @('..\HarvestMoonSNESRecomp', '..\HarvestMoonRecomp')) {
      $p = Join-Path $root $c
      if (Test-Path "$p\snesrecomp\runner\src\snes\ppu.c") { $recomp = $p; break }
    }
  }
  if (-not $recomp) { throw 'native\chips is missing / Falta la carpeta native\chips.' }
  $r = Join-Path $recomp 'snesrecomp\runner\src'
  New-Item -ItemType Directory -Force "$chips\snes" | Out-Null
  foreach ($f in 'ppu','ppu_legacy','ws_shadow','dma','sdd1','apu','spc','dsp','dsp_shadow','audio_shadow','color_lut') {
    Copy-Item "$r\snes\$f.c" "$chips\snes\"
  }
  Copy-Item "$r\snes\*.h" "$chips\snes\"
  foreach ($f in 'audio_trace.c','audio_trace.h','types.h','debug_server.h') { Copy-Item "$r\$f" "$chips\" }
  Copy-Item "$recomp\src\hm_ram.h" "$chips\"
}

Push-Location $root
try {
  $cc  = "$llvmDir\bin\x86_64-w64-mingw32-clang.exe"
  $sdl = "$sdlDir\x86_64-w64-mingw32"
  $src = @(Get-ChildItem 'native\*.c' | ForEach-Object { "native\$($_.Name)" })
  $src += Get-ChildItem 'src\*.c' | Where-Object { $_.Name -ne 'hm_decomp.c' -and $_.Name -ne 'hm_io.c' } | ForEach-Object { "src\$($_.Name)" }
  $src += Get-ChildItem 'native\chips\snes\*.c' | ForEach-Object { "native\chips\snes\$($_.Name)" }
  $src += 'native\chips\audio_trace.c'
  # Recomp Achievements (third_party\rl_achievements): the library, cJSON and rcheevos' rules
  $ach = 'third_party\rl_achievements'
  $src += "$ach\src\rl_achievements.c", "$ach\src\rl_ra.c", "$ach\src\rl_ra_http.c", "$ach\third_party\cjson\cJSON.c"
  $src += Get-ChildItem "$ach\third_party\rcheevos\src\runtime\*.c", "$ach\third_party\rcheevos\src\util\*.c" | ForEach-Object { Resolve-Path -Relative $_.FullName }
  $achInc = @("-I$ach\include", "-I$ach\third_party\rcheevos\include", "-I$ach\third_party\rcheevos\src", "-I$ach\third_party\cjson", '-DRC_DISABLE_LUA')
  # file names in UTF-8 (a ROM in a folder with accents opens): native\win\utf8.manifest
  $res = 'build\utf8.res.o'
  New-Item -ItemType Directory -Force 'build' | Out-Null
  & "$llvmDir\bin\x86_64-w64-mingw32-windres.exe" -I native\win native\win\utf8.rc -O coff -o $res
  if ($LASTEXITCODE -eq 0) { $src += $res }
  Write-Host "Building / Compilando: $($src.Count) files..."
  & $cc -O2 -std=gnu11 -w -Inative -Isrc -Inative\chips -Inative\chips\snes @achInc "-I$sdl\include" @src "-L$sdl\lib" -lSDL3 -lwinhttp -mwindows -o HarvestMoonNative.exe
  if ($LASTEXITCODE -ne 0) { throw 'The build failed, see the messages above / La compilacion fallo, mira los mensajes de arriba.' }
  Copy-Item "$sdl\bin\SDL3.dll" $root -Force
  Write-Host ''
  Write-Host 'Done / Listo: HarvestMoonNative.exe (with SDL3.dll next to it). Open it to play / Abrelo para jugar.'
} finally {
  Pop-Location
}
