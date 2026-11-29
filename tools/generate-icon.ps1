# SPDX-License-Identifier: GPL-3.0-only
# © 2026 MorpheusUK. All Rights Reserved.
# Recreate the application's vector-drawn, multi-resolution Windows icon.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$root = Split-Path $PSScriptRoot -Parent
$frames = @()
foreach ($size in @(16, 24, 32, 48, 64, 128, 256)) {
    $bitmap = [Drawing.Bitmap]::new($size, $size)
    $g = [Drawing.Graphics]::FromImage($bitmap)
    $g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.ScaleTransform($size / 256.0, $size / 256.0)
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    foreach ($arc in @(@(12,12,48,48,180), @(196,12,48,48,270), @(196,196,48,48,0), @(12,196,48,48,90))) {
        $path.AddArc($arc[0], $arc[1], $arc[2], $arc[3], $arc[4], 90)
    }
    $path.CloseFigure()
    $panel = [Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml('#14567D'))
    $light = [Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml('#E4F2FA'))
    $screen = [Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.Point]::new(40,48), [Drawing.Point]::new(210,178), [Drawing.ColorTranslator]::FromHtml('#288DD0'), [Drawing.ColorTranslator]::FromHtml('#6344B1'))
    $arrow = [Drawing.Pen]::new([Drawing.Color]::White, 12)
    $arrow.StartCap = [Drawing.Drawing2D.LineCap]::Round
    $arrow.EndCap = [Drawing.Drawing2D.LineCap]::Round
    $g.FillPath($panel,$path)
    $g.FillRectangle($light,32,44,192,142)
    $g.FillRectangle($screen,42,54,172,122)
    $g.FillRectangle($light,116,185,24,21)
    $g.FillRectangle($light,84,207,88,12)
    $g.DrawLines($arrow,[Drawing.Point[]]@([Drawing.Point]::new(66,91),[Drawing.Point]::new(92,91),[Drawing.Point]::new(162,143),[Drawing.Point]::new(188,143)))
    $g.DrawLines($arrow,[Drawing.Point[]]@([Drawing.Point]::new(66,143),[Drawing.Point]::new(92,143),[Drawing.Point]::new(162,91),[Drawing.Point]::new(188,91)))
    $g.DrawLines($arrow,[Drawing.Point[]]@([Drawing.Point]::new(174,77),[Drawing.Point]::new(188,91),[Drawing.Point]::new(174,105)))
    $g.DrawLines($arrow,[Drawing.Point[]]@([Drawing.Point]::new(174,129),[Drawing.Point]::new(188,143),[Drawing.Point]::new(174,157)))
    $stream = [IO.MemoryStream]::new()
    $bitmap.Save($stream,[Drawing.Imaging.ImageFormat]::Png)
    $frames += ,@($size,$stream.ToArray())
    $stream.Dispose(); $arrow.Dispose(); $screen.Dispose(); $light.Dispose(); $panel.Dispose(); $path.Dispose(); $g.Dispose(); $bitmap.Dispose()
}
$file = [IO.File]::Create((Join-Path $root 'src\app.ico'))
$writer = [IO.BinaryWriter]::new($file)
try {
    $writer.Write([uint16]0); $writer.Write([uint16]1); $writer.Write([uint16]$frames.Count)
    $offset = 6 + 16 * $frames.Count
    foreach ($frame in $frames) {
        $dimension = if ($frame[0] -eq 256) { 0 } else { $frame[0] }
        $writer.Write([byte]$dimension); $writer.Write([byte]$dimension); $writer.Write([uint16]0)
        $writer.Write([uint16]1); $writer.Write([uint16]32); $writer.Write([uint32]$frame[1].Length); $writer.Write([uint32]$offset)
        $offset += $frame[1].Length
    }
    foreach ($frame in $frames) { $writer.Write([byte[]]$frame[1]) }
} finally { $writer.Dispose() }
