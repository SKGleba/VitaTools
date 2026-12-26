# Troubleshooting

## Windows (`mkanim.exe`)

### `"magick"` or `"gzip"` works in PowerShell, but `mkanim.exe` says it is not recognized
- `mkanim` calls `system()`, which executes through **`cmd.exe`**.
- Check both System (`Machine`) and User `PATH` variables for a **stray double quote (`"`)**. PowerShell ignores unmatched quotes when searching `PATH`, whereas `cmd.exe` breaks every `PATH` entry that comes after it.
- Quick check in PowerShell (current session only):
  ```powershell
  $env:PATH = $env:PATH -replace '"', ''
  cmd /c "where magick"
  cmd /c "where gzip"
  ```
- Permanent fix (Admin PowerShell) if the stray quote is in the Machine `PATH`:
  ```powershell
  $m = [Environment]::GetEnvironmentVariable("Path", "Machine")
  [Environment]::SetEnvironmentVariable("Path", ($m -replace '"', ''), "Machine")
  ```
- Restart your terminal after installing ImageMagick/gzip or editing `PATH`.

---

## PS Vita (`vbanim.skprx` / `vbanim.suprx`)

### The Vita shows a different animation (e.g., `ENSO`) or `Boot Screen` menu instead of `Boot Animation`
- `vita-bootanim` **does not** add a `Boot Screen` menu (`Default / Static Image / Animation / Console Info`) and has **no file picker** — it always reads `ur0:tai/boot.rcf`.
- Its settings submenu under **Settings → Theme & Background** is named **`Boot Animation`** and contains `Use vita-bootanim`, `Enable animation loop`, `Enable FB caching`, `Clean FB cache after every frame`, `Restrict to SRAM`, `Wait for vblank`, `Dual Buffering`, and `Priority`.
- Verify these files on your Vita with VitaShell:
  1. **`ur0:tai/boot_config.txt`** (not `config.txt`) must load the kernel module:
     ```text
     # VBANIM
     - load	ur0:tai/vbanim.skprx
     ```
  2. **`ur0:tai/config.txt`** must load the user module under `*NPXS10015`:
     ```text
     # VBANIM
     *NPXS10015
     ur0:tai/vbanim.suprx
     ```
     If another plugin under `*NPXS10015` also replaces `theme_settings_plugin`, it can conflict with `vbanim.suprx`.
  3. **`ur0:tai/boot.rcf`** must exist, be smaller than `108 MiB`, and not have been overwritten by re-running the installer's default animation option. (If you are still using `mkanim_OLD.exe` or an older build of `mkanim`, animations with **100 or more frames** fail silently due to the `frame_%d.rgba` naming bug.)
  4. Make sure **`Use vita-bootanim`** is toggled on inside **Settings → Theme & Background → Boot Animation**.
