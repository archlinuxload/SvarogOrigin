Add-Type -AssemblyName System.Drawing

$assetDir = Join-Path $PSScriptRoot '.github\assets'
$iconPath = Join-Path $assetDir 'svaorg_icon.png'
$versionPath = Join-Path $PSScriptRoot 'VERSION'
if (!(Test-Path -LiteralPath $iconPath)) { throw "Missing icon: $iconPath" }
$version = if (Test-Path -LiteralPath $versionPath) { (Get-Content -LiteralPath $versionPath -Raw).Trim() } else { 'v1' }
if ([string]::IsNullOrWhiteSpace($version)) { $version = 'v1' }

function New-RoundedRectPath {
    param([float]$X, [float]$Y, [float]$W, [float]$H, [float]$R)
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $R * 2
    $path.AddArc($X, $Y, $d, $d, 180, 90)
    $path.AddArc($X + $W - $d, $Y, $d, $d, 270, 90)
    $path.AddArc($X + $W - $d, $Y + $H - $d, $d, $d, 0, 90)
    $path.AddArc($X, $Y + $H - $d, $d, $d, 90, 90)
    $path.CloseFigure()
    return $path
}

function Draw-RadialGlow {
    param($G, [float]$Cx, [float]$Cy, [float]$Rx, [float]$Ry, [System.Drawing.Color]$Color)
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $path.AddEllipse($Cx - $Rx, $Cy - $Ry, $Rx * 2, $Ry * 2)
    $brush = New-Object System.Drawing.Drawing2D.PathGradientBrush($path)
    $brush.CenterPoint = New-Object System.Drawing.PointF($Cx, $Cy)
    $brush.CenterColor = $Color
    $clear = [System.Drawing.Color]::FromArgb(0, $Color.R, $Color.G, $Color.B)
    $surround = New-Object 'System.Drawing.Color[]' $path.PointCount
    for ($i = 0; $i -lt $path.PointCount; $i++) { $surround[$i] = $clear }
    $brush.SurroundColors = $surround
    $G.FillPath($brush, $path)
    $brush.Dispose()
    $path.Dispose()
}

$icon = [System.Drawing.Image]::FromFile($iconPath)

# Banner
$bmp = New-Object System.Drawing.Bitmap(1600, 600)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit

$rect = New-Object System.Drawing.Rectangle(0, 0, 1600, 600)
$bg = New-Object System.Drawing.Drawing2D.LinearGradientBrush($rect, [System.Drawing.Color]::FromArgb(10, 12, 18), [System.Drawing.Color]::FromArgb(30, 21, 15), 18)
$g.FillRectangle($bg, $rect)
$bg.Dispose()

Draw-RadialGlow $g 830 330 620 260 ([System.Drawing.Color]::FromArgb(72, 255, 142, 38))

$topLine = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(24, 255, 255, 255))
$g.FillRectangle($topLine, 0, 0, 1600, 3)
$topLine.Dispose()

$iconH = 176
$iconW = [float]($iconH * $icon.Width / $icon.Height)
$iconX = 58
$iconY = 52
Draw-RadialGlow $g ($iconX + $iconW / 2) ($iconY + $iconH / 2) 150 130 ([System.Drawing.Color]::FromArgb(52, 255, 158, 60))
$g.DrawImage($icon, $iconX, $iconY, $iconW, $iconH)

$sf = [System.Drawing.StringFormat]::GenericTypographic.Clone()
$sf.FormatFlags = $sf.FormatFlags -bor [System.Drawing.StringFormatFlags]::NoWrap

$fontTitle = New-Object System.Drawing.Font('Segoe UI', 166, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
$part1 = 'Sva'
$part2 = 'Org.cc'
$size1 = $g.MeasureString($part1, $fontTitle, 2000, $sf)
$size2 = $g.MeasureString($part2, $fontTitle, 2000, $sf)
$totalW = $size1.Width + $size2.Width - 16
$titleX = (1600 - $totalW) / 2
$titleY = 200
$part2X = $titleX + $size1.Width - 16

$shadowBrush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(105, 0, 0, 0))
$whiteBrush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(246, 247, 250))
$amberBrush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 163, 54))

$g.DrawString($part1, $fontTitle, $shadowBrush, $titleX + 1, $titleY + 6, $sf)
$g.DrawString($part2, $fontTitle, $shadowBrush, $part2X + 1, $titleY + 6, $sf)
$g.DrawString($part1, $fontTitle, $whiteBrush, $titleX, $titleY, $sf)
$g.DrawString($part2, $fontTitle, $amberBrush, $part2X, $titleY, $sf)

$fontVer = New-Object System.Drawing.Font('Segoe UI', 32, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
$verSize = $g.MeasureString($version, $fontVer, 1000, $sf)
$pillW = [Math]::Max(132, $verSize.Width + 48)
$pillH = 56
$pillX = (1600 - $pillW) / 2
$pillY = 400
$pillPath = New-RoundedRectPath $pillX $pillY $pillW $pillH 28
$pillFill = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(38, 255, 155, 52))
$g.FillPath($pillFill, $pillPath)
$pillPen = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(205, 255, 159, 58), 2)
$g.DrawPath($pillPen, $pillPath)

$verFormat = New-Object System.Drawing.StringFormat
$verFormat.Alignment = [System.Drawing.StringAlignment]::Center
$verFormat.LineAlignment = [System.Drawing.StringAlignment]::Center
$verBrush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 255, 206, 142))
$verRect = [System.Drawing.RectangleF]::new($pillX, ($pillY - 1), $pillW, $pillH)
$g.DrawString($version, $fontVer, $verBrush, $verRect, $verFormat)

$verFormat.Dispose(); $verBrush.Dispose(); $pillPen.Dispose(); $pillFill.Dispose(); $pillPath.Dispose()
$amberBrush.Dispose(); $whiteBrush.Dispose(); $shadowBrush.Dispose()
$fontVer.Dispose(); $fontTitle.Dispose(); $sf.Dispose()
$bmp.Save((Join-Path $assetDir 'svarogorigin_banner.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()

# Logo
$bmp = New-Object System.Drawing.Bitmap(512, 512)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality

$rect = New-Object System.Drawing.Rectangle(0, 0, 512, 512)
$bg = New-Object System.Drawing.Drawing2D.LinearGradientBrush($rect, [System.Drawing.Color]::FromArgb(10, 12, 18), [System.Drawing.Color]::FromArgb(30, 21, 15), 45)
$g.FillRectangle($bg, $rect)
$bg.Dispose()

Draw-RadialGlow $g 256 248 250 230 ([System.Drawing.Color]::FromArgb(78, 255, 142, 38))
$logoH = 292
$logoW = [float]($logoH * $icon.Width / $icon.Height)
$g.DrawImage($icon, (512 - $logoW) / 2, (512 - $logoH) / 2, $logoW, $logoH)

$bmp.Save((Join-Path $assetDir 'svarogorigin_logo.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
$icon.Dispose()

'assets regenerated, version ' + $version
