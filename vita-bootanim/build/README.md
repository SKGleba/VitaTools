# vita-bootanim — Prebuilt Binaries

This folder contains the ready-to-use binaries for **vita-bootanim**.

| File | Platform | Description |
| --- | --- | --- |
| `mkanim.exe` | Windows (PC) | **Updated** GIF-to-RCF converter built from [source/pc/mkanim.c](../source/pc/mkanim.c). Uses ImageMagick 7+ (`magick` with `-depth 8`), supports both Q8 and Q16/Q16-HDRI builds, auto-detects Windows (`_WIN32`), and avoids conflicts with `System32\convert.exe`. |
| `mkanim_OLD.exe` | Windows (PC) | **Legacy** original binary kept for reference. Uses the deprecated `convert` command (requires ImageMagick's *legacy `convert`* utility and Q8 builds) and `gzip >= 1.6` (`-k`). |
| `vbanim.vpk` | PS Vita / PS TV | Homebrew installer package containing the `vbanim.skprx` kernel plugin, `vbanim.suprx` user plugin, LiveArea assets, and a default `boot.rcf`. Install it on your Vita with VitaShell. |

## Which `mkanim` should I use?

- Use **`mkanim.exe`** for modern setups (ImageMagick 7+, no *legacy `convert`* needed).
- Only keep **`mkanim_OLD.exe`** if you specifically depend on the original unmodified build (e.g., an older ImageMagick 6 installation that only provides `convert`).

## Basic Usage

- **PC (`mkanim.exe`):** Place your GIF as `boot_animation.gif` in a folder and run `mkanim.exe` from a terminal in that folder. Run `mkanim.exe -help` for all options. See [../README.md](../README.md) for setup, building, and troubleshooting instructions.
- **PS Vita (`vbanim.vpk`):** Transfer and install the VPK with VitaShell, then copy your generated `boot.rcf` (max 108 MiB) to `ur0:tai/`. Hold **L Trigger** during boot to skip a faulty animation.

> **Note:** Make sure `mkanim.exe` is recompiled from [source/pc/mkanim.c](../source/pc/mkanim.c) to include the latest fixes (`gzip 1.3.12` compatibility without `-k` and `fr_%04d.rgba` naming for >100 frames). See [../docs/building.md](../docs/building.md).
