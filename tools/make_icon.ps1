# Writes native/win/HarvestMoon.ico, the program's icon in Windows (Explorer, the taskbar, RecompLauncher):
# the window's own icon (window_icon in native/main.c), the harvest moon over a hill with the farm's
# house, drawn pixel by pixel at 32 x 32 and enlarged without blurring to 48, 64, 128 and 256.
# Run it again only if window_icon changes: powershell -File tools/make_icon.ps1
#
# Escribe native/win/HarvestMoon.ico, el icono del programa en Windows: el mismo dibujo que el de la
# ventana (window_icon en native/main.c), a 32 x 32 y ampliado sin difuminar.

Add-Type -AssemblyName System.Drawing
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root 'native\win\HarvestMoon.ico'

# the 32 x 32 drawing, as window_icon draws it
$px = New-Object 'int[,]' 32, 32
function Set-Rect($x, $y, $w, $h, $c) { for ($j = $y; $j -lt $y + $h; $j++) { for ($i = $x; $i -lt $x + $w; $i++) { $px[$i, $j] = $c } } }
Set-Rect 0 0 32 32 0x18204C
for ($y = 0; $y -lt 32; $y++) {
  for ($x = 0; $x -lt 32; $x++) {
    $dx = $x - 18; $dy = $y - 12
    if ($dx * $dx + $dy * $dy -le 81) { $px[$x, $y] = $(if ($dy -gt 3) { 0xF2A23A } else { 0xFFE28C }) }
    if ($y -gt 24 - [int][math]::Truncate(4 * [math]::Sin($x * 0.2))) { $px[$x, $y] = 0x2E5426 }
  }
}
Set-Rect 5 18 8 7 0x7E2620
for ($j = 0; $j -lt 5; $j++) { Set-Rect (4 + $j) (17 - $j) (10 - 2 * $j) 1 0x4A1614 }

# one PNG for each size; 16 is the 32 one halved, the others the 32 one enlarged
$sizes = 16, 32, 48, 64, 128, 256
$images = foreach ($size in $sizes) {
  $bmp = New-Object System.Drawing.Bitmap $size, $size, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
  for ($y = 0; $y -lt $size; $y++) {
    for ($x = 0; $x -lt $size; $x++) {
      $c = $px[[int][math]::Floor($x * 32 / $size), [int][math]::Floor($y * 32 / $size)]
      $bmp.SetPixel($x, $y, [System.Drawing.Color]::FromArgb(255, ($c -shr 16) -band 255, ($c -shr 8) -band 255, $c -band 255))
    }
  }
  $ms = New-Object System.IO.MemoryStream
  $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
  , $ms.ToArray()
}

# the .ico: a header, one entry per image, then the PNGs
$file = New-Object System.IO.MemoryStream
$w = New-Object System.IO.BinaryWriter $file
$w.Write([uint16]0); $w.Write([uint16]1); $w.Write([uint16]$sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
  $s = $sizes[$i] % 256
  $w.Write([byte]$s); $w.Write([byte]$s); $w.Write([byte]0); $w.Write([byte]0)
  $w.Write([uint16]1); $w.Write([uint16]32)
  $w.Write([uint32]$images[$i].Length); $w.Write([uint32]$offset)
  $offset += $images[$i].Length
}
foreach ($img in $images) { $w.Write($img) }
$w.Flush()
[IO.File]::WriteAllBytes($out, $file.ToArray())
"wrote $out ($($file.Length) bytes)"
