# Building from Source & Recent Changes

`mkanim` ([source/pc/mkanim.c](../source/pc/mkanim.c)) only depends on standard C headers, `<unistd.h>`, and `source/kernel/vita-bootanim.h`. **VitaSDK is not required** to build the PC tool.

Use a GCC/Clang-compatible compiler (MinGW-w64, Clang, or Zig). MSVC (`cl.exe`) is not supported out of the box because `mkanim.c` uses `<unistd.h>` and `__attribute__((packed))`.

---

## Compiling `mkanim`

### Windows

- **Using Zig:**
  ```powershell
  cd vita-bootanim\source
  zig cc -O2 pc\mkanim.c -o ..\build\mkanim.exe
  ```
- **Using MSYS2 (MinGW-w64 / UCRT64):**
  ```bash
  cd vita-bootanim/source
  gcc -O2 pc/mkanim.c -o ../build/mkanim.exe
  ```

### Linux / macOS

```bash
cd vita-bootanim/source
gcc -O2 pc/mkanim.c -o ../build/mkanim
```

*(Building the PS Vita plugin/VPK in `kernel/`, `user/`, and `installer/` still requires **VitaSDK**, **CMake**, and `make`/`ninja`.)*

---

## Recent Changes (`source/pc/mkanim.c`)

- **ImageMagick 7+ support:** replaced deprecated `convert` calls with `magick` to avoid IMv7 warnings and conflicts with Windows' `System32\convert.exe`.
- **Q16 / Q16-HDRI compatibility:** added `-depth 8` when generating `.rgba` frames and logos so output is always 8-bit per channel (RGBA8888, 4 bytes/pixel), matching what the kernel plugin expects.
- **Automatic Windows detection:** changed `#ifdef WINDOWS` to `#if defined(_WIN32) || defined(WINDOWS)` so compilers select Windows commands (`type` instead of `cat`) without requiring `-DWINDOWS`.
- **Updated error message:** removed the obsolete *legacy `convert`* instruction and linked to the official ImageMagick download page.
- **Legacy `gzip` compatibility:** removed the redundant `-k` (`--keep`) flag from `gzip` calls (the original `.rgba` files were already deleted immediately afterward with `unlink()`). `mkanim` now works with both `gzip 1.3.12` and `gzip >= 1.6`.
- **>100-frame workaround (no Vita plugin rebuild needed):** changed frame filenames from `frame_%d.rgba` to fixed-width `fr_%04d.rgba` (`fr_0000.rgba`–`fr_9999.rgba`). This keeps the `.` always at byte 17 of the gzip header (`data_mv = 23`), bypassing the `src + 18` typo in `source/kernel/main.c` and supporting up to **10,000 frames** (limited by the 108 MiB `boot.rcf` cap).
- **Safety & reliability fixes in `mkanim.c`:**
  - Safe CLI argument parsing (bounds checks on `argv[i + 1]` and proper index advance; validates `-compression` in `1`–`9`, non-zero dimensions, and warns about `-sram` conflicts with `-swap_fb`/`-logo`).
  - Increased command buffer from `128` to `512` bytes, switched to `snprintf`, and quoted file paths (handles spaces in `-logo` safely).
  - Aborts cleanly on ImageMagick failure or when no frames are extracted, handles single-frame GIFs (`frame.png`), and warns if `boot.rcf` exceeds `108 MiB`.
  - Replaced `system("type ...")` / `system("cat ...")` with direct C file copying (`appendFile`/`appendFrame`) for faster and more portable `.rcf` creation.
- **Vita plugin fixes (apply when rebuilding with VitaSDK):**
  - `source/kernel/main.c`: fixed `src + 18` → `src + 19` typo in `ungzip_frame` and added `< 0` checks after `ksceKernelAllocMemBlock`.
  - `source/installer/main.c`: added missing `free(pbf)` in `fap()` and missing `return 0;` in `installVBAnimC()`.
