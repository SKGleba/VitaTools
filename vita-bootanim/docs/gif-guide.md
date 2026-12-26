# GIF Guide & `ffmpeg` Helper

Guidelines to ensure your animation loads reliably and plays smoothly on PS Vita, plus a reusable PowerShell helper function for converting videos to `boot_animation.gif`.

---

## Requirements & Smooth Playback

1. **Frame count:**
   - With the **updated `mkanim`** (uses fixed-width `fr_%04d.rgba` filenames), up to **10,000 frames** (`0000`–`9999`) are supported without modifying the PS Vita plugin. The practical limit is the **108 MiB** `boot.rcf` size cap.
   - With the **legacy `mkanim_OLD.exe`** (variable-width `frame_%d.rgba`), there is a **100-frame limit** (`0`–`99`) due to a typo in `ungzip_frame` ([source/kernel/main.c](../source/kernel/main.c): third check reads `src + 18` instead of `src + 19`).
   - For fast boot and smooth playback, aiming for **20–120 frames** is still recommended.
2. **Resolution & aspect ratio:**
   - `mkanim` forces the target size with `-resize WxH!`, so match the target aspect ratio (with padding if needed) to avoid stretching.
   - Supported resolutions:
     - `960x544` — native PS Vita resolution (sharpest, heaviest per frame)
     - `768x408` — only `720x408` is visible (`fb.width = 720`)
     - `640x368` — balanced quality and speed (full frame displayed)
     - `512x272` — only `480x272` is visible (`fb.width = 480`, **fastest/smoothest**)
   - If using `-logo`, prepare a 16:9 image (it is forced to `960x544!`).
3. **File size & background:**
   - Maximum `boot.rcf` size: **108 MiB**.
   - Frames are stored as gzip-compressed raw **RGBA8888**. Solid opaque backgrounds (e.g., black) and cleaner gradients compress better and load faster. Avoid transparency.
4. **GIF frame delays & loop metadata are ignored:**
   - `play_bootanim` draws frames back-to-back as fast as the CPU decompresses them (or synced to VBlank with `-wait_vblank`).
   - **Too slow?** Lower resolution (`640x368` or `512x272`), use `-cache_fb -wipe_cache`, try `-compression 1`–`3` (larger file, faster decode), or set `-priority 1`.
   - **Too fast?** Enable `-wait_vblank` or duplicate frames (staying under 100 total).
5. **Recommended `mkanim` command:**
   ```powershell
   mkanim.exe -width 640 -height 368 -cache_fb -wipe_cache -priority 1 -compression 6
   ```
   Add `-loop` to repeat until boot finishes. Raise `-priority` (e.g., `4` or `16`) for safer boot behavior. See **[`mkanim` Arguments Reference](mkanim-options.md)** for full details on `-cache_fb`, `-wipe_cache`, `-wait_vblank`, `-swap_fb`, and `-sram`.

---

## Video-to-GIF Scripts

Use the ready-made scripts in [`scripts/`](../scripts/) to run both `ffmpeg` passes automatically, apply safe aspect-ratio padding (including left-aligned padding for `512x272` and `768x408`), avoid locale decimal-comma issues, warn if the estimated frame count exceeds 99, and clean up the temporary palette file.

### Windows (PowerShell) — [scripts/convert-video.ps1](../scripts/convert-video.ps1)

```powershell
# Default (640x368, 10s input sped up 2x @ 12fps = ~60 frames, 128 colors, no dither)
.\scripts\convert-video.ps1 -InputFile ".\Media\PlayStation 2 Startup HD.mp4"

# Native 960x544 with more colors and light dithering for dark gradients
.\scripts\convert-video.ps1 -InputFile ".\Media\PlayStation 2 Startup HD.mp4" `
    -Resolution "960x544" -MaxColors 256 -Dither "bayer" -BayerScale 3

# Fastest playback on PS Vita (512x272, 480x272 visible, left-aligned pad)
.\scripts\convert-video.ps1 -InputFile ".\Media\intro.mp4" `
    -Resolution "512x272" -Duration 8 -Speed 2 -Fps 12
```

### Linux / macOS (Bash) — [scripts/convert-video.sh](../scripts/convert-video.sh)

Make it executable once (`chmod +x ./scripts/convert-video.sh`), then run:

```bash
# Default (640x368, 10s input sped up 2x @ 12fps = ~60 frames, 128 colors, no dither)
./scripts/convert-video.sh -i "./Media/PlayStation 2 Startup HD.mp4"

# Native 960x544 with more colors and light dithering for dark gradients
./scripts/convert-video.sh -i "./Media/PlayStation 2 Startup HD.mp4" \
    -r 960x544 -c 256 -d bayer -b 3

# Fastest playback on PS Vita (512x272, 480x272 visible, left-aligned pad)
./scripts/convert-video.sh -i "./Media/intro.mp4" \
    -r 512x272 -t 8 -s 2 -f 12
```

### Options Reference

| PowerShell | Bash | Default | Description |
| --- | --- | --- | --- |
| `-InputFile` | `-i`, `--input` | *(required)* | Source video file |
| `-Output` | `-o`, `--output` | `boot_animation.gif` | Output GIF path |
| `-Duration` | `-t`, `--duration` | `10` | Seconds from the **input** video (placed before `-i`) |
| `-Speed` | `-s`, `--speed` | `2` | Speedup factor (`2` = 2× faster, half the frames) |
| `-Fps` | `-f`, `--fps` | `12` | Output frame rate |
| `-Resolution` | `-r`, `--resolution` | `640x368` | `960x544`, `768x408`, `640x368`, or `512x272` |
| `-MaxColors` | `-c`, `--max-colors` | `128` | GIF palette colors (`128`–`256` recommended) |
| `-Dither` | `-d`, `--dither` | `none` | `none` (better gzip compression) or `bayer` |
| `-BayerScale` | `-b`, `--bayer-scale` | `3` | Bayer scale (`1`–`5`) when dithering is `bayer` |

> **Note:** `-t` is placed **before `-i`** so duration limits the *input* video length. Putting `-t 10` on the output with `setpts=0.5*PTS` @ `12fps` produces up to 120 frames, which exceeds the 100-frame limit. `-loop 0` is omitted because `vita-bootanim` controls looping separately.
