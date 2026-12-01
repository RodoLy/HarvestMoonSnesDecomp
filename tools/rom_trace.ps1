# rom_trace.ps1 - mide que bytes de la ROM (USA) lee el juego en C.
#
# Copia src\ y native\ a una carpeta temporal, les agrega un registro de
# lecturas (hm_bus_rd8 = el codigo del juego; hm_cart_read = los chips, DMA),
# compila ahi una version de medicion (no toca HarvestMoonNative.exe), la corre
# con los guiones de scripts\ y con cada .srm de partidas_prueba\, y junta lo
# leido en dos archivos de un byte por byte de ROM (distinto de 0 = leido):
#   <salida>\lecturas_juego.bin   y   <salida>\lecturas_dma.bin
# Luego: tools\rom_align usa.sfc otra.sfc mapa.txt --trace lecturas_juego.bin informe.txt
#
#   powershell -ExecutionPolicy Bypass -File tools\rom_trace.ps1 [-Out carpeta] [-Rom rom.sfc] [-Saves carpeta]

param([string]$Out = (Join-Path $env:TEMP 'hm_rom_trace'), [string]$Rom = '', [string]$Saves = '')
$ErrorActionPreference = 'Stop'
$root  = Split-Path -Parent $PSScriptRoot
$tools = if (Test-Path "$root\build\tools") { "$root\build\tools" } else { "$root\build\herramientas" }
$cc  = "$tools\llvm-mingw-20251021-ucrt-x86_64\bin\x86_64-w64-mingw32-clang.exe"
$sdl = "$tools\SDL3-3.4.10\x86_64-w64-mingw32"
if (-not (Test-Path $cc)) { throw 'Falta el compilador: corre build.bat una vez.' }
$rom = if ($Rom) { $Rom } else { Join-Path $root 'rom.sfc' }
if (-not (Test-Path $rom)) { throw 'Falta rom.sfc (Harvest Moon USA) junto al proyecto.' }

$b = Join-Path $Out 'build'
Remove-Item -Recurse -Force $b -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $b | Out-Null
Copy-Item -Recurse "$root\src" "$b\src"; Copy-Item -Recurse "$root\native" "$b\native"

function Set-Patch($file, $old, $new) {
  $t = [IO.File]::ReadAllText($file)
  $old = $old -replace "`r`n", "`n"; $new = $new -replace "`r`n", "`n"
  if ($t.Contains("`r`n")) { $old = $old -replace "`n", "`r`n"; $new = $new -replace "`n", "`r`n" }
  if (-not $t.Contains($old)) { throw "No encontre en $file el texto a cambiar: $old" }
  [IO.File]::WriteAllText($file, $t.Replace($old, $new))
}
# 1) lecturas del codigo del juego
$h = "$b\src\hm_decomp.h"
Set-Patch $h "    return g_rom[(uint32_t)(bank & 0x3F) << 15 | (a & 0x7FFF)];" `
  "  { uint32_t o_ = (uint32_t)(bank & 0x3F) << 15 | (a & 0x7FFF); if (g_hm_rom_trace) g_hm_rom_trace[o_] |= 1; return g_rom[o_]; }"
Set-Patch $h "extern const uint8_t *g_rom;" "extern const uint8_t *g_rom;`nextern uint8_t *g_hm_rom_trace;"
# 2) lecturas de los chips (DMA) y el archivo al salir
$w = "$b\native\hw.c"
Set-Patch $w "    return g_rom[(((uint32_t)(b & 0x3F) << 15) | (a & 0x7FFF)) % s_rom_size];" `
  "  { uint32_t o_ = (((uint32_t)(b & 0x3F) << 15) | (a & 0x7FFF)) % s_rom_size; if (g_hm_rom_trace) g_hm_rom_trace[o_] |= 2; return g_rom[o_]; }"
Set-Patch $w "const uint8_t *g_rom;" @"
const uint8_t *g_rom;
uint8_t *g_hm_rom_trace;
static uint32_t s_trace_n;
static void rom_trace_save(void)
{
  const char *p = getenv("HM_ROM_TRACE");
  if (!p || !g_hm_rom_trace) return;
  FILE *f = fopen(p, "wb"); if (f) { fwrite(g_hm_rom_trace, 1, s_trace_n, f); fclose(f); }
}
static void rom_trace_start(uint32_t n)
{
  if (g_hm_rom_trace || !getenv("HM_ROM_TRACE")) return;
  g_hm_rom_trace = calloc(1, n); s_trace_n = n; atexit(rom_trace_save);
}
"@
Set-Patch $w "bool native_hw_init(const uint8_t *rom, uint32_t rom_size, uint8_t *sram, uint32_t sram_size)`n{`n  g_rom = rom; s_rom_size = rom_size;" "bool native_hw_init(const uint8_t *rom, uint32_t rom_size, uint8_t *sram, uint32_t sram_size)`n{`n  rom_trace_start(rom_size);`n  g_rom = rom; s_rom_size = rom_size;"

Push-Location $b
try {
  $src = @(Get-ChildItem 'native\*.c' | ForEach-Object { "native\$($_.Name)" })
  $src += Get-ChildItem 'src\*.c' | Where-Object { $_.Name -ne 'hm_decomp.c' -and $_.Name -ne 'hm_io.c' } | ForEach-Object { "src\$($_.Name)" }
  $src += Get-ChildItem 'native\chips\snes\*.c' | ForEach-Object { "native\chips\snes\$($_.Name)" }
  $src += 'native\chips\audio_trace.c'
  Write-Host "Compilando la version de medicion ($($src.Count) archivos)..."
  & $cc -O2 -std=gnu11 -w -Inative -Isrc -Inative\chips -Inative\chips\snes "-I$sdl\include" @src "-L$sdl\lib" -lSDL3 -lwinhttp -mconsole -o HMTrace.exe
  if ($LASTEXITCODE -ne 0) { throw 'La compilacion fallo.' }
  Copy-Item "$sdl\bin\SDL3.dll" . -Force
} finally { Pop-Location }

# los guiones del proyecto, y cada partida de prueba (un diario, salir y caminar un dia)
$walk = Join-Path $Out 'caminar.txt'
@"
wait 600
press start 2
wait 347
press a 2
wait 300
press a 2
wait 600
press left 30
press down 70
press right 26
press down 40
wait 300
press a 2
wait 200
press a 2
wait 200
press down 200
wait 60
press right 300
wait 60
press up 300
wait 60
press left 300
wait 3000
quit
"@ | Out-File -Encoding ascii $walk
$runs = @(Get-ChildItem "$root\scripts\*.txt" | ForEach-Object { @{ n = $_.BaseName; s = $_.FullName; srm = $null } })
if (-not $Saves) { $Saves = "$root\partidas_prueba" }
if (Test-Path $Saves) {
  $runs += @(Get-ChildItem "$Saves\*.srm" | ForEach-Object { @{ n = $_.BaseName; s = $walk; srm = $_.FullName } })
}
$size = (Get-Item $rom).Length
$game = New-Object byte[] $size; $dma = New-Object byte[] $size
foreach ($r in $runs) {
  $d = Join-Path $Out "run_$($r.n)"
  Remove-Item -Recurse -Force $d -ErrorAction SilentlyContinue; New-Item -ItemType Directory -Force "$d\out" | Out-Null
  Copy-Item $rom "$d\rom.sfc"; if ($r.srm) { Copy-Item $r.srm "$d\rom.srm" }
  $env:HM_ROM_TRACE = "$d\lecturas.bin"
  $p = Start-Process "$b\HMTrace.exe" -ArgumentList "`"$d\rom.sfc`" --script `"$($r.s)`" --headless --dump-dir `"$d\out`"" `
       -WorkingDirectory $b -NoNewWindow -PassThru -RedirectStandardError "$d\err.txt" -RedirectStandardOutput "$d\out.txt"
  if (-not $p.WaitForExit(300000)) { $p.Kill(); Write-Host "$($r.n): se paso de 5 minutos" }
  if (Test-Path "$d\lecturas.bin") {
    $t = [IO.File]::ReadAllBytes("$d\lecturas.bin"); $c = 0
    for ($i = 0; $i -lt $t.Length; $i++) {
      if ($t[$i] -band 1) { $game[$i] = 1 }
      if ($t[$i] -band 2) { $dma[$i] = 1 }
      if ($t[$i]) { $c++ }
    }
    Write-Host ("{0,-22} {1} bytes leidos" -f $r.n, $c)
  } else { Write-Host "$($r.n): no dejo registro" }
}
Remove-Item Env:HM_ROM_TRACE
[IO.File]::WriteAllBytes((Join-Path $Out 'lecturas_juego.bin'), $game)
[IO.File]::WriteAllBytes((Join-Path $Out 'lecturas_dma.bin'), $dma)
Write-Host "Listo: $Out\lecturas_juego.bin y lecturas_dma.bin"
