Add-Type -AssemblyName System.Drawing

function Draw-ForgeSun {
    param($g, [float]$cx, [float]$cy, [float]$r)

    $amber = [System.Drawing.Color]::FromArgb(255, 166, 61)
    $orange = [System.Drawing.Color]::FromArgb(226, 107, 31)
    $dark = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(18, 21, 28))

    $glow = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(38, 255, 166, 61))
    $g.FillEllipse($glow, $cx - $r * 1.35, $cy - $r * 1.35, $r * 2.7, $r * 2.7)
    $glow.Dispose()

    $outer = New-Object System.Drawing.SolidBrush($amber)
    $inner = New-Object System.Drawing.SolidBrush($orange)
    for ($i = 0; $i -lt 8; $i++) {
        $a = $i * [Math]::PI / 4
        $len = if ($i % 2 -eq 0) { $r * 1.28 } else { $r * 0.96 }
        $w = $r * 0.22
        $tip = New-Object System.Drawing.PointF(($cx + [Math]::Cos($a) * $len), ($cy + [Math]::Sin($a) * $len))
        $left = New-Object System.Drawing.PointF(($cx + [Math]::Cos($a + 1.5708) * $w), ($cy + [Math]::Sin($a + 1.5708) * $w))
        $right = New-Object System.Drawing.PointF(($cx + [Math]::Cos($a - 1.5708) * $w), ($cy + [Math]::Sin($a - 1.5708) * $w))
        $g.FillPolygon($outer, @($left, $tip, $right))
    }
    $outer.Dispose()

    $g.FillEllipse($dark, $cx - $r * 0.78, $cy - $r * 0.78, $r * 1.56, $r * 1.56)
    $g.FillEllipse($inner, $cx - $r * 0.58, $cy - $r * 0.58, $r * 1.16, $r * 1.16)
    $g.FillEllipse($dark, $cx - $r * 0.34, $cy - $r * 0.34, $r * 0.68, $r * 0.68)
    $inner.Dispose()
}

$dir = Join-Path $PSScriptRoot '.github\assets'
New-Item -ItemType Directory -Path $dir -Force | Out-Null

# Banner
$bmp = New-Object System.Drawing.Bitmap(1600, 600)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$rect = New-Object System.Drawing.Rectangle(0, 0, 1600, 600)
$bg = New-Object System.Drawing.Drawing2D.LinearGradientBrush($rect, [System.Drawing.Color]::FromArgb(13, 16, 23), [System.Drawing.Color]::FromArgb(33, 22, 16), 20)
$g.FillRectangle($bg, $rect)
$bg.Dispose()

Draw-ForgeSun $g 330 300 150

$font = New-Object System.Drawing.Font('Segoe UI', 92, [System.Drawing.FontStyle]::Bold)
$white = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(245, 245, 245))
$amber = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 166, 61))
$part1 = 'Svarog'
$part2 = 'Origin'
$w1 = $g.MeasureString($part1, $font).Width
$w2 = $g.MeasureString($part2, $font).Width
$g.DrawString($part1, $font, $white, 600, 195)
$g.DrawString($part2, $font, $amber, 600 + $w1 - 6, 195)

$linePen = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(226, 107, 31), 7)
$g.DrawLine($linePen, 606, 365, 600 + $w1 + $w2 - 12, 365)
$linePen.Dispose()

$subFont = New-Object System.Drawing.Font('Segoe UI', 28, [System.Drawing.FontStyle]::Regular)
$gray = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(176, 182, 192))
$g.DrawString('SvaOrg.cc fork for x64 Team Fortress 2', $subFont, $gray, 606, 382)
$gray.Dispose()
$bmp.Save((Join-Path $dir 'svarogorigin_banner.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()

# Logo
$bmp = New-Object System.Drawing.Bitmap(512, 512)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
$rect = New-Object System.Drawing.Rectangle(0, 0, 512, 512)
$bg = New-Object System.Drawing.Drawing2D.LinearGradientBrush($rect, [System.Drawing.Color]::FromArgb(13, 16, 23), [System.Drawing.Color]::FromArgb(33, 22, 16), 45)
$g.FillRectangle($bg, $rect)
$bg.Dispose()
Draw-ForgeSun $g 256 256 120
$bmp.Save((Join-Path $dir 'svarogorigin_logo.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()

Get-ChildItem -LiteralPath $dir -Filter 'svaorg.cc_*' -File | Remove-Item -Force
'assets regenerated'
