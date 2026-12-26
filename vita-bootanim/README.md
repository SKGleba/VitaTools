# vita-bootanim

Boot animation plugin for PS Vita / PS TV (enso 3.60–3.73), plus the PC tool (`mkanim`) used to convert animated GIFs into `boot.rcf`.

---

## Requirements (for using `mkanim`)

1. **ImageMagick 7+** (`magick` command) in `PATH`
   - Official download: https://imagemagick.org/script/download.php
   - Windows (Scoop): `scoop install imagemagick`
   - Supports both **Q8** and **Q16 / Q16-HDRI** builds (no *legacy `convert`* needed).
2. **gzip** in `PATH`
   - Compatible with both legacy **gzip 1.3.12** and **gzip >= 1.6**.
   - Windows: `scoop install gzip`, `choco install gzip`, or MSYS2 / Git for Windows.
   - Linux / macOS: usually preinstalled (or install via `apt`, `dnf`, `brew`, etc.).

---

## Quick Start

1. Prepare `boot_animation.gif` (see [GIF Guide](docs/gif-guide.md) for limits and an `ffmpeg` helper).
2. Run `mkanim` in the folder containing `boot_animation.gif`:
   ```powershell
   path\to\vita-bootanim\build\mkanim.exe
   # Custom resolution / logo / loop example:
   path\to\vita-bootanim\build\mkanim.exe -width 640 -height 368 -cache_fb -wipe_cache -priority 1 -loop
   ```
   Run `mkanim -help` to list all options.
3. Copy the generated `boot.rcf` (max size: **108 MiB**) to `ur0:tai/` on your PS Vita.
4. Configure playback under **Settings → Theme & Background → Boot Animation**.
5. Hold **L Trigger** during boot to skip a faulty animation.

---

## Documentation

- **[`mkanim` Arguments Reference](docs/mkanim-options.md)** — detailed explanation of `-cache_fb`, `-wipe_cache`, `-wait_vblank`, `-swap_fb`, `-sram`, `-priority`, `-compression`, and recommended presets.
- **[GIF Guide & Video Conversion](docs/gif-guide.md)** — frame limits, supported resolutions, smoothness tuning, and links to the conversion scripts.
- **[Conversion Scripts (`scripts/`)](scripts/)** — ready-to-use `convert-video.ps1` (Windows) and `convert-video.sh` (Linux/macOS) scripts.
- **[Building from Source & Changes](docs/building.md)** — compiling `mkanim` on Windows/Linux/macOS and recent changes in `source/pc/mkanim.c`.
- **[Troubleshooting](docs/troubleshooting.md)** — common Windows `PATH` issues and PS Vita plugin/menu conflicts.
- **[Prebuilt Binaries](build/README.md)** — overview of the files inside `build/`.
