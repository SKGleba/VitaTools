<#
.SYNOPSIS
    Converts a video file into a vita-bootanim-compatible boot_animation.gif using ffmpeg.

.EXAMPLE
    .\convert-video.ps1 -InputFile ".\Media\intro.mp4"

.EXAMPLE
    .\convert-video.ps1 -InputFile ".\Media\ps2.mp4" -Resolution "960x544" -MaxColors 256 -Dither "bayer" -BayerScale 3
#>

[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$InputFile,
    [string]$Output = "boot_animation.gif",
    [double]$Duration = 10,        # Seconds from the INPUT video (placed before -i)
    [double]$Speed = 2,            # Playback speedup factor (2 = 2x faster, half the frames)
    [int]$Fps = 12,
    [ValidateSet("960x544", "768x408", "640x368", "512x272")]
    [string]$Resolution = "640x368",
    [int]$MaxColors = 128,         # 128-256 recommended for gradients
    [ValidateSet("none", "bayer")]
    [string]$Dither = "none",      # "none" compresses better with gzip
    [int]$BayerScale = 3           # Only used when -Dither bayer (1-5)
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

if (-not (Get-Command ffmpeg -ErrorAction SilentlyContinue)) {
    Write-Error "ffmpeg was not found in PATH."
    exit 1
}

if (-not (Test-Path -LiteralPath $InputFile)) {
    Write-Error "Input file not found: $InputFile"
    exit 1
}

if ($Speed -le 0 -or $Duration -le 0 -or $Fps -le 0) {
    Write-Error "Duration, Speed, and Fps must be greater than 0."
    exit 1
}

$estFrames = [math]::Floor(($Duration / $Speed) * $Fps)
Write-Host "Target: $Resolution | ~${estFrames} frames (${Duration}s / ${Speed}x @ ${Fps}fps)"
if ($estFrames -ge 100) {
    Write-Warning "Estimated frame count ($estFrames) exceeds vita-bootanim's 100-frame limit (0-99)!"
}

$pts = (1.0 / $Speed).ToString("0.####", [cultureinfo]::InvariantCulture)

switch ($Resolution) {
    "512x272" { $scalePad = "scale=480:272:force_original_aspect_ratio=decrease:flags=lanczos,pad=512:272:0:0:color=black" }
    "768x408" { $scalePad = "scale=720:408:force_original_aspect_ratio=decrease:flags=lanczos,pad=768:408:0:0:color=black" }
    default {
        $w, $h = $Resolution -split "x"
        $scalePad = "scale=${w}:${h}:force_original_aspect_ratio=decrease:flags=lanczos,pad=${w}:${h}:(ow-iw)/2:(oh-ih)/2:color=black"
    }
}

$ditherOpt = if ($Dither -eq "bayer") { "dither=bayer:bayer_scale=$BayerScale" } else { "dither=none" }
$palette = Join-Path ([System.IO.Path]::GetTempPath()) "vbanim_palette_$([guid]::NewGuid().ToString('N')).png"

try {
    ffmpeg -y -t $Duration -i $InputFile `
        -vf "setpts=${pts}*PTS,fps=${Fps},${scalePad},palettegen=max_colors=${MaxColors}:stats_mode=diff" `
        $palette
    if ($LASTEXITCODE -ne 0) { throw "ffmpeg palette pass failed (exit $LASTEXITCODE)." }

    ffmpeg -y -t $Duration -i $InputFile -i $palette `
        -filter_complex "setpts=${pts}*PTS,fps=${Fps},${scalePad}[x];[x][1:v]paletteuse=${ditherOpt}" `
        $Output
    if ($LASTEXITCODE -ne 0) { throw "ffmpeg GIF pass failed (exit $LASTEXITCODE)." }

    Write-Host "Created: $Output" -ForegroundColor Green
}
finally {
    Remove-Item -LiteralPath $palette -ErrorAction SilentlyContinue
}
