# Build the Windows images from the logo. Run it after the logo changes, and commit the results:
#   image/DataTransformPro.ico                  application icon, from image/DataTransformPro.svg
#   image/installer_banner.bmp, _dialog.bmp     installer artwork, from image/DataTransformPro.icns
# Usage: powershell -ExecutionPolicy Bypass -File script\icon\make_windows_images.ps1
# Windows only; Microsoft Edge renders the SVG, so nothing needs to be installed.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

$imageDir = (Resolve-Path (Join-Path $PSScriptRoot '..\..\image')).Path
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
if (-not (Test-Path $edge)) { throw "Microsoft Edge not found: $edge" }

# $source scaled to $size x $size
function New-ScaledBitmap($source, [int]$size) {
    $bitmap = New-Object System.Drawing.Bitmap $size, $size
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.InterpolationMode = 'HighQualityBicubic'
    $graphics.PixelOffsetMode = 'HighQuality'
    $graphics.DrawImage($source, 0, 0, $size, $size)
    $graphics.Dispose()
    return $bitmap
}

# Writes $bitmap as an uncompressed icon image. Some programs read PNG icon images only at 256 px.
function Write-IconBitmap([System.Drawing.Bitmap]$bitmap, [IO.Stream]$stream) {
    $size = $bitmap.Width
    $maskStride = [int][Math]::Ceiling($size / 32) * 4
    $writer = New-Object IO.BinaryWriter $stream
    # BITMAPINFOHEADER; the height counts the colours and the 1-bit mask
    foreach ($value in 40, $size, (2 * $size)) { $writer.Write([int32]$value) }
    $writer.Write([int16]1); $writer.Write([int16]32)
    foreach ($value in 0, (4 * $size * $size + $maskStride * $size), 0, 0, 0, 0) { $writer.Write([int32]$value) }
    for ($y = $size - 1; $y -ge 0; $y--) {
        for ($x = 0; $x -lt $size; $x++) { $writer.Write([int32]$bitmap.GetPixel($x, $y).ToArgb()) }
    }
    # the mask stays empty: the alpha channel has the transparency
    $writer.Write((New-Object byte[] ($maskStride * $size)))
    $writer.Flush()
}

# --- icon: the SVG fills its square, which is the usual shape on Windows ---
$workDir = Join-Path ([IO.Path]::GetTempPath()) ([Guid]::NewGuid())
New-Item -ItemType Directory $workDir | Out-Null
try {
    $svg = Get-Content (Join-Path $imageDir 'DataTransformPro.svg') -Raw
    $svg = $svg.Substring($svg.IndexOf('<svg')) -replace '^<svg width="\d+" height="\d+"', '<svg width="1024" height="1024"'
    $page = Join-Path $workDir 'icon.html'
    $png = Join-Path $workDir 'icon.png'
    Set-Content $page "<!DOCTYPE html><body style='margin:0'>$svg</body>" -Encoding utf8
    Start-Process $edge -Wait -ArgumentList '--headless', '--disable-gpu', '--hide-scrollbars', '--force-device-scale-factor=1',
        '--default-background-color=00000000', '--window-size=1024,1024', "--user-data-dir=`"$workDir\profile`"",
        "--screenshot=`"$png`"", "`"$(([Uri]$page).AbsoluteUri)`""
    if (-not (Test-Path $png)) { throw 'Microsoft Edge did not render the SVG' }

    $logo = [System.Drawing.Image]::FromFile($png)
    $sizes = 16, 20, 24, 32, 40, 48, 64, 128, 256
    $frames = foreach ($size in $sizes) {
        $bitmap = New-ScaledBitmap $logo $size
        $stream = New-Object IO.MemoryStream
        if ($size -eq 256) {
            $bitmap.Save($stream, [System.Drawing.Imaging.ImageFormat]::Png)
        } else {
            Write-IconBitmap $bitmap $stream
        }
        $bitmap.Dispose()
        , $stream.ToArray()
    }
    $logo.Dispose()
} finally {
    Remove-Item $workDir -Recurse -Force -ErrorAction SilentlyContinue
}

# ICO: header, one 16-byte directory entry per size, then the image data
$writer = New-Object IO.BinaryWriter ([IO.File]::Create((Join-Path $imageDir 'DataTransformPro.ico')))
$writer.Write([uint16]0); $writer.Write([uint16]1); $writer.Write([uint16]$sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
    $side = [byte]($sizes[$i] % 256)  # 0 means 256
    $writer.Write($side); $writer.Write($side); $writer.Write([uint16]0)
    $writer.Write([uint16]1); $writer.Write([uint16]32)
    $writer.Write([uint32]$frames[$i].Length); $writer.Write([uint32]$offset)
    $offset += $frames[$i].Length
}
foreach ($frame in $frames) { $writer.Write([byte[]]$frame) }
$writer.Dispose()

# --- installer artwork: the largest PNG in the .icns, whose margin and round corners suit a page ---
# ICNS: 8-byte header, then entries of a 4-byte type, a 4-byte big-endian length (with these 8 bytes) and data
$icns = [IO.File]::ReadAllBytes((Join-Path $imageDir 'DataTransformPro.icns'))
$largest = $null
$pos = 8
while ($pos + 12 -lt $icns.Length) {
    $length = ([int]$icns[$pos + 4] -shl 24) + ([int]$icns[$pos + 5] -shl 16) + ([int]$icns[$pos + 6] -shl 8) + $icns[$pos + 7]
    if ($length -lt 8) { throw 'DataTransformPro.icns is damaged' }
    $isPng = $icns[$pos + 8] -eq 0x89 -and $icns[$pos + 9] -eq 0x50
    if ($isPng) {
        $image = [System.Drawing.Image]::FromStream((New-Object IO.MemoryStream $icns, ($pos + 8), ($length - 8)))
        if ($null -eq $largest -or $image.Width -gt $largest.Width) { $largest = $image }
    }
    $pos += $length
}
if ($null -eq $largest) { throw 'DataTransformPro.icns has no PNG image' }

# WiX sizes: the banner is the top strip (its text is on the left), the dialog is the whole first and
# last page (its text starts 164 px from the left)
function Save-Artwork([string]$name, [int]$width, [int]$height, [int]$sidebar, [int]$x, [int]$y, [int]$size) {
    $bitmap = New-Object System.Drawing.Bitmap $width, $height, ([System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.Clear([System.Drawing.Color]::White)
    $brush = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(0xE3, 0xF1, 0xF2))
    $graphics.FillRectangle($brush, 0, 0, $sidebar, $height)
    $logo = New-ScaledBitmap $largest $size
    $graphics.DrawImage($logo, $x, $y, $size, $size)
    $graphics.Dispose()
    $bitmap.Save((Join-Path $imageDir $name), [System.Drawing.Imaging.ImageFormat]::Bmp)
}
Save-Artwork 'installer_banner.bmp' 493 58 0 436 4 50
Save-Artwork 'installer_dialog.bmp' 493 312 164 12 20 140

Write-Host 'Wrote DataTransformPro.ico, installer_banner.bmp and installer_dialog.bmp in image/'
