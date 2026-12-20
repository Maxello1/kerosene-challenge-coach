# Render the actual commands recorded by the simulated Kerosene host. The game,
# its fonts and its artwork are not used. Windows GDI+ approximates HUD text.
using namespace System.Drawing
using namespace System.Drawing.Drawing2D
using namespace System.Drawing.Text
using namespace System.Globalization
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$root = Split-Path -Parent $PSScriptRoot

function Convert-Rgba([long] $color) {
    return [Color]::FromArgb(($color -band 255), ($color -shr 24 -band 255),
        ($color -shr 16 -band 255), ($color -shr 8 -band 255))
}
function Write-Label($label, $x, $y, $pixels, $family, $color, $right = $false, $maxWidth = 0) {
    $brush = [SolidBrush]::new($color)
    $font = [Font]::new($family, [float]$pixels, [FontStyle]::Regular, [GraphicsUnit]::Pixel)
    $format = [StringFormat]::GenericTypographic
    $format.LineAlignment = [StringAlignment]::Center
    $format.Alignment = if ($right) { [StringAlignment]::Far } else { [StringAlignment]::Near }
    $state = $graphics.Save()
    try {
        $length = $graphics.MeasureString($label, $font, 2000, $format).Width
        $graphics.TranslateTransform([float]$x, [float]$y)
        if ($maxWidth -gt 0 -and $length -gt $maxWidth) { $graphics.ScaleTransform(($maxWidth / $length), 1) }
        $graphics.DrawString($label, $font, $brush, [PointF]::new(0,0), $format)
    } finally { $graphics.Restore($state); $format.Dispose(); $brush.Dispose(); $font.Dispose() }
}
function Write-Panel($x,$y,$w,$h,$radius,$color) {
    $path = [GraphicsPath]::new()
    $diameter = [math]::Min([single]$w, [single](2 * $radius))
    $brush = [SolidBrush]::new($color)
    try {
        if ($diameter -gt 0) {
            $path.AddArc($x,$y,$diameter,$diameter,180,90)
            $path.AddArc(($x+$w-$diameter),$y,$diameter,$diameter,270,90)
            $path.AddArc(($x+$w-$diameter),($y+$h-$diameter),$diameter,$diameter,0,90)
            $path.AddArc($x,($y+$h-$diameter),$diameter,$diameter,90,90)
            $path.CloseFigure()
        } else {
            $path.AddRectangle([RectangleF]::new($x,$y,$w,$h))
        }
        $graphics.FillPath($brush, $path)
        if ($radius -gt 5) {
            $pen = [Pen]::new([Color]::FromArgb(60,211,235,255), 1)
            $graphics.DrawPath($pen, $path)
            $pen.Dispose()
        }
    } finally { $brush.Dispose(); $path.Dispose() }
}
function Convert-Number($n) { return [float]::Parse($n, [CultureInfo]::InvariantCulture) }
function Write-Widget($frame, $x, $y, $scale) {
    $saved = $graphics.Save()
    $graphics.TranslateTransform($x,$y)
    $graphics.ScaleTransform($scale,$scale)
    foreach ($line in Get-Content -LiteralPath (Join-Path $root "build/sim/$frame.txt")) {
        $word = $line.Split(' ')
        switch ($word[0]) {
            'box' {
                Write-Panel (Convert-Number $word[1]) (Convert-Number $word[2]) (Convert-Number $word[3]) (Convert-Number $word[4]) (Convert-Number $word[6]) (Convert-Rgba $word[5])
            }
            'poly' {
                $points = for ($i=2; $i -lt $word.Length; $i+=2) {
                    [PointF]::new((Convert-Number $word[$i]), (Convert-Number $word[$i+1]))
                }
                $brush = [SolidBrush]::new((Convert-Rgba $word[1]))
                $graphics.FillPolygon($brush, [PointF[]]$points)
                $brush.Dispose()
            }
            'text' {
                $font = @('Segoe UI Semibold','Impact','Bahnschrift Condensed','Bahnschrift SemiCondensed')[[int]$word[5]]
                $label = ($line -split ' ',9)[8]
                Write-Label $label $word[1] $word[2] $word[3] $font (Convert-Rgba $word[4]) (([int]$word[6] -band 2) -gt 0) ([float]$word[7])
            }
        }
    }
    $graphics.Restore($saved)
}

$bitmap = [Bitmap]::new(1280,720)
$graphics = [Graphics]::FromImage($bitmap)
try {
    $graphics.SmoothingMode = [SmoothingMode]::AntiAlias
    $graphics.TextRenderingHint = [TextRenderingHint]::AntiAliasGridFit
    $graphics.Clear([Color]::FromArgb(10,18,30))
    $white = [Color]::FromArgb(246,247,252)
    $mint = [Color]::FromArgb(77,239,195)
    $slate = [Color]::FromArgb(176,193,213)
    $disc = [SolidBrush]::new([Color]::FromArgb(14,35,48))
    $graphics.FillEllipse($disc, 537,-24,802,802)
    $disc.Dispose()
    # Dial ticks and split-time marks frame the two snapshots.
    for ($i = 0; $i -lt 120; $i++) {
        $major = ($i % 5) -eq 0
        $angle = [math]::PI * $i / 60
        $r = if ($major) { 345 } else { 360 }
        $color = if ($major) { [Color]::FromArgb(52,106,116) } else { [Color]::FromArgb(33,66,79) }
        $pen = [Pen]::new($color, $(if ($major) {4} else {2}))
        $graphics.DrawLine($pen,[float](938+$r*[math]::Cos($angle)),[float](377+$r*[math]::Sin($angle)),
            [float](938+373*[math]::Cos($angle)),[float](377+373*[math]::Sin($angle)))
        $pen.Dispose()
    }
    $arc = [Pen]::new($mint, 7)
    $graphics.DrawArc($arc,551,-10,774,774,191,47)
    $arc.Dispose()
    $arc = [Pen]::new([Color]::FromArgb(255,131,117), 7)
    $graphics.DrawArc($arc,551,-10,774,774,102,38)
    $arc.Dispose()
    for ($i=0; $i -lt 3; ++$i) {
        $pen = [Pen]::new($mint,10)
        $graphics.DrawLine($pen,(72+$i*16),138,(83+$i*16),112)
        $pen.Dispose()
    }
    Write-Label 'GTA VI   /   STORY MODE' 142 125 23 'Segoe UI Semibold' $white
    $state = $graphics.Save()
    $shear = [Matrix]::new()
    $shear.Shear(-.075,0)
    $graphics.MultiplyTransform($shear)
    Write-Label 'CHALLENGE' 84 288 124 'Impact' $white $false 470
    Write-Label 'COACH' 87 438 185 'Impact' $mint $false 472
    $graphics.Restore($state)
    $shear.Dispose()
    Write-Label '80 STORY CHALLENGES' 71 568 24 'Segoe UI Semibold' $white
    Write-Label '62 CHEAT REQUIREMENTS' 71 601 24 'Segoe UI Semibold' $slate
    Write-Label 'COMPACT HUD   /   v0.3.0' 817 116 19 'Segoe UI Semibold' $slate
    Write-Widget 'compact' 675 156 1.56
    Write-Widget 'combat' 675 435 1.56
    $dest = New-Item -Path (Join-Path $root 'workshop') -ItemType Directory -Force
    $bitmap.Save((Join-Path $dest.FullName 'thumbnail.png'), [Imaging.ImageFormat]::Png)
} finally { $graphics.Dispose(); $bitmap.Dispose() }
