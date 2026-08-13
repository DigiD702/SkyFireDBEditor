# Generates a Windows-compatible BMP-based ICO from app_icon.png.
# PNG-compressed ICO entries can render as black squares in Explorer on some systems.
param(
    [string]$InputPath = (Join-Path $PSScriptRoot '..\src\resources\app_icon.png'),
    [string]$OutputPath = (Join-Path $PSScriptRoot '..\src\resources\app_icon.ico'),
    [int[]]$Sizes = @(16, 32, 48, 64, 128, 256)
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

function Get-IconImageBytes {
    param([System.Drawing.Bitmap]$Bitmap)

    $size = $Bitmap.Width
    $xorStride = $size * 4
    $andRowBytes = [Math]::Ceiling($size / 32.0) * 4

    $ms = New-Object System.IO.MemoryStream
    $bw = New-Object System.IO.BinaryWriter $ms

    # BITMAPINFOHEADER
    $bw.Write([int32]40)
    $bw.Write([int32]$size)
    $bw.Write([int32]($size * 2))
    $bw.Write([int16]1)
    $bw.Write([int16]32)
    $bw.Write([int32]0)
    $bw.Write([int32]0)
    $bw.Write([int32]0)
    $bw.Write([int32]0)
    $bw.Write([int32]0)
    $bw.Write([int32]0)

    # XOR mask (bottom-up BGRA)
    for ($y = $size - 1; $y -ge 0; $y--) {
        for ($x = 0; $x -lt $size; $x++) {
            $c = $Bitmap.GetPixel($x, $y)
            $bw.Write([byte]$c.B)
            $bw.Write([byte]$c.G)
            $bw.Write([byte]$c.R)
            $bw.Write([byte]$c.A)
        }
    }

    # AND mask (1bpp, opaque where alpha is low)
    for ($y = $size - 1; $y -ge 0; $y--) {
        $row = New-Object byte[] $andRowBytes
        for ($x = 0; $x -lt $size; $x++) {
            $c = $Bitmap.GetPixel($x, $y)
            if ($c.A -lt 128) {
                $byteIndex = [Math]::Floor($x / 8)
                $bitIndex = 7 - ($x % 8)
                $row[$byteIndex] = $row[$byteIndex] -bor (1 -shl $bitIndex)
            }
        }
        $bw.Write($row)
    }

    $bytes = $ms.ToArray()
    $bw.Close()
    $ms.Close()
    return $bytes
}

$resolvedInput = Resolve-Path $InputPath
$src = [System.Drawing.Bitmap]::FromFile($resolvedInput.Path)

$imageData = New-Object System.Collections.Generic.List[byte[]]
foreach ($size in $Sizes) {
    $bmp = New-Object System.Drawing.Bitmap $size, $size, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
    $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $g.Clear([System.Drawing.Color]::Transparent)
    $g.DrawImage($src, 0, 0, $size, $size)
    $g.Dispose()
    $imageData.Add((Get-IconImageBytes -Bitmap $bmp))
    $bmp.Dispose()
}
$src.Dispose()

$outMs = New-Object System.IO.MemoryStream
$outBw = New-Object System.IO.BinaryWriter $outMs
$outBw.Write([uint16]0)
$outBw.Write([uint16]1)
$outBw.Write([uint16]$Sizes.Count)

$offset = 6 + (16 * $Sizes.Count)
for ($i = 0; $i -lt $Sizes.Count; $i++) {
    $dim = [Math]::Min(255, $Sizes[$i])
    $bytes = $imageData[$i]
    $outBw.Write([byte]$dim)
    $outBw.Write([byte]$dim)
    $outBw.Write([byte]0)
    $outBw.Write([byte]0)
    $outBw.Write([uint16]1)
    $outBw.Write([uint16]32)
    $outBw.Write([uint32]$bytes.Length)
    $outBw.Write([uint32]$offset)
    $offset += $bytes.Length
}

foreach ($bytes in $imageData) {
    $outBw.Write($bytes)
}

$resolvedOutput = Join-Path (Resolve-Path (Split-Path $OutputPath -Parent)).Path (Split-Path $OutputPath -Leaf)
[System.IO.File]::WriteAllBytes($resolvedOutput, $outMs.ToArray())
$outBw.Close()
$outMs.Close()

Write-Output "Wrote $resolvedOutput ($((Get-Item $resolvedOutput).Length) bytes)"
