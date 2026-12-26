#!/usr/bin/env bash
# Converts a video file into a vita-bootanim-compatible boot_animation.gif using ffmpeg.
#
# Usage:
#   ./convert-video.sh -i input.mp4 [options]

set -euo pipefail

input=""
output="boot_animation.gif"
duration="10"
speed="2"
fps="12"
resolution="640x368"
max_colors="128"
dither="none"
bayer_scale="3"

usage() {
    cat <<EOF
Usage: $(basename "$0") -i INPUT [options]

Options:
  -i, --input FILE         Input video file (required)
  -o, --output FILE        Output GIF file (default: boot_animation.gif)
  -t, --duration SEC       Seconds from the INPUT video (default: 10)
  -s, --speed FACTOR       Playback speedup factor (default: 2)
  -f, --fps FPS            Output FPS (default: 12)
  -r, --resolution WxH     960x544 | 768x408 | 640x368 | 512x272 (default: 640x368)
  -c, --max-colors N       Palette colors, 128-256 recommended (default: 128)
  -d, --dither MODE        none | bayer (default: none)
  -b, --bayer-scale N      Bayer scale 1-5 when using -d bayer (default: 3)
  -h, --help               Show this help message
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        -i|--input)       input="${2:-}"; shift 2 ;;
        -o|--output)      output="${2:-}"; shift 2 ;;
        -t|--duration)    duration="${2:-}"; shift 2 ;;
        -s|--speed)       speed="${2:-}"; shift 2 ;;
        -f|--fps)         fps="${2:-}"; shift 2 ;;
        -r|--resolution)  resolution="${2:-}"; shift 2 ;;
        -c|--max-colors)  max_colors="${2:-}"; shift 2 ;;
        -d|--dither)      dither="${2:-}"; shift 2 ;;
        -b|--bayer-scale) bayer_scale="${2:-}"; shift 2 ;;
        -h|--help)        usage; exit 0 ;;
        *) echo "Error: unknown option '$1'" >&2; usage >&2; exit 1 ;;
    esac
done

if [[ -z "$input" ]]; then
    echo "Error: input file is required (-i)." >&2
    usage >&2
    exit 1
fi

if ! command -v ffmpeg >/dev/null 2>&1; then
    echo "Error: ffmpeg was not found in PATH." >&2
    exit 1
fi

if [[ ! -f "$input" ]]; then
    echo "Error: input file not found: $input" >&2
    exit 1
fi

case "$resolution" in
    512x272)
        scale_pad="scale=480:272:force_original_aspect_ratio=decrease:flags=lanczos,pad=512:272:0:0:color=black"
        ;;
    768x408)
        scale_pad="scale=720:408:force_original_aspect_ratio=decrease:flags=lanczos,pad=768:408:0:0:color=black"
        ;;
    960x544|640x368)
        w="${resolution%x*}"
        h="${resolution#*x}"
        scale_pad="scale=${w}:${h}:force_original_aspect_ratio=decrease:flags=lanczos,pad=${w}:${h}:(ow-iw)/2:(oh-ih)/2:color=black"
        ;;
    *)
        echo "Error: unsupported resolution '$resolution'. Use 960x544, 768x408, 640x368, or 512x272." >&2
        exit 1
        ;;
esac

case "$dither" in
    none)  dither_opt="dither=none" ;;
    bayer) dither_opt="dither=bayer:bayer_scale=${bayer_scale}" ;;
    *)     echo "Error: unsupported dither '$dither'. Use 'none' or 'bayer'." >&2; exit 1 ;;
esac

est_frames="$(LC_ALL=C awk -v d="$duration" -v s="$speed" -v f="$fps" 'BEGIN {
    if (d <= 0 || s <= 0 || f <= 0) exit 1;
    printf "%d", int((d / s) * f);
}')" || { echo "Error: duration, speed, and fps must be greater than 0." >&2; exit 1; }

pts="$(LC_ALL=C awk -v s="$speed" 'BEGIN { printf "%.4f", 1.0 / s }')"

echo "Target: $resolution | ~${est_frames} frames (${duration}s / ${speed}x @ ${fps}fps)"
if (( est_frames >= 100 )); then
    echo "Warning: estimated frame count ($est_frames) exceeds vita-bootanim's 100-frame limit (0-99)!" >&2
fi

palette="$(mktemp "${TMPDIR:-/tmp}/vbanim_palette.XXXXXX.png")"
trap 'rm -f "$palette"' EXIT

ffmpeg -y -t "$duration" -i "$input" \
    -vf "setpts=${pts}*PTS,fps=${fps},${scale_pad},palettegen=max_colors=${max_colors}:stats_mode=diff" \
    "$palette"

ffmpeg -y -t "$duration" -i "$input" -i "$palette" \
    -filter_complex "setpts=${pts}*PTS,fps=${fps},${scale_pad}[x];[x][1:v]paletteuse=${dither_opt}" \
    "$output"

echo "Created: $output"
