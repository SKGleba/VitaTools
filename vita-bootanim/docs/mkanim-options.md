# `mkanim` Arguments Reference

Every option below writes directly into the `boot.rcf` header (`animation_header` in [source/kernel/vita-bootanim.h](../source/kernel/vita-bootanim.h)) or controls how `mkanim` builds the file. Most playback flags can also be toggled later on the PS Vita under **Settings → Theme & Background → Boot Animation**.

---

## Resolution & Assets

| Option | Default | Description |
| --- | --- | --- |
| `-width X` | `960` | Animation frame width in pixels. |
| `-height X` | `544` | Animation frame height in pixels. |
| `-logo X` | *(none)* | Replaces the ending full-resolution image with image file `X` (forced to `960x544!`, RGBA8888, compressed and stored as the first frame). Not compatible with `-sram`. |

**Supported resolutions:**
- **`960x544`** — native PS Vita resolution (sharpest, heaviest to decompress per frame).
- **`768x408`** — only `720x408` is visible on screen (`fb.width = 720`).
- **`640x368`** — full frame visible; good balance between quality and speed.
- **`512x272`** — only `480x272` is visible on screen (`fb.width = 480`); fastest and smoothest.

---

## Compression & Scheduling

| Option | Default | Description |
| --- | --- | --- |
| `-compression X` | `6` | gzip compression level (`1`–`9`). Lower values compress faster and slightly reduce CPU cost during boot, at the expense of a larger `boot.rcf`. Higher values shrink file size up to the **108 MiB** limit. |
| `-priority X` | `0` | Kernel thread priority (`ksceKernelCreateThread`). **Higher `X` = lower priority** = less risk of bootloop / starving system startup, while lower `X` (e.g. `1`) gives smoother playback. In the Vita Settings UI, selectable presets are `oof (0)`, `high (1)`, `medium (4)`, `low (16)`, and `other (2)`. |
| `-loop` | off | Repeats the animation from frame 0 until the PS Vita shell starts (`ksceKernelSysrootGetShellPid() >= 0`). |

---

## Framebuffer, Cache & Sync Flags

These flags map directly to hardware memory attributes and display synchronization inside [source/kernel/main.c](../source/kernel/main.c):

### `-cache_fb` *(Settings: "Enable FB caching")*
- Allocates the framebuffer memory block with **CPU write-back caching** (`0x6020D006`) instead of uncached memory (`0x60208006`).
- **Effect:** dramatically faster decompression and drawing, because `ksceDeflateDecompress` writes into cached RAM instead of hitting main memory on every byte.
- **Trade-off:** the display controller reads physical RAM directly, so stale/unflushed cache lines can leave horizontal lines or visual glitches (**cache artifacts**). Combine with `-wipe_cache` to fix this.

### `-wipe_cache` *(Settings: "Clean FB cache after every frame")*
- Calls `ksceKernelCpuDcacheAndL2WritebackRange(dst, out_size)` right after decompressing each frame.
- **Effect:** flushes the CPU D-cache and L2 cache back to RAM so the display hardware always reads the complete, up-to-date frame.
- **Trade-off:** slightly slower than `-cache_fb` alone, **but removes most/all cache artifacts**.
- **Recommendation:** almost always use **`-cache_fb -wipe_cache` together** for the best combination of speed and clean visuals. Using `-wipe_cache` without `-cache_fb` adds unnecessary work.

### `-wait_vblank` *(Settings: "Wait for vblank")*
- Calls `ksceDisplayWaitVblankStart()` before decompressing/drawing each frame (ignored when `-swap_fb` is enabled).
- **Effect:** syncs frame updates with the screen's vertical blanking interval, reducing tearing and capping frame rate on very fast animations.
- **Trade-off:** can slow down playback if frames already take longer than a single refresh cycle.

### `-swap_fb` *(Settings: "Dual Buffering")*
- Alternates between two 2 MiB framebuffer regions (`framebuffer[0]` and `framebuffer[1]`) inside the 4 MiB `phycont_anim` block and calls `ksceDisplaySetFrameBuf` after each frame.
- **Effect:** reduces visible tearing / half-drawn frames while decompressing.
- **Trade-off:** slightly slower; automatically disabled when `-sram` is active. (The original source notes this as `"useless atm"` in the Settings UI description, though it does flip buffers on each frame.)

### `-sram` *(Settings: "Restrict to SRAM")*
- Draws directly into camera SRAM (`camsram`, 2 MiB at `0x1C000000`) instead of allocating a separate 4 MiB physically contiguous RAM block.
- **Effect:** the last rendered frame stays visible until the warning screen; uses less RAM.
- **Trade-off:** **not compatible with `-swap_fb` or `-logo`** (the kernel disables `swap` if both are set, and skips loading `fullres_frame` when `sram` is enabled).

---

## Recommended Presets

```powershell
# Balanced quality and smoothness (recommended starting point)
mkanim.exe -width 640 -height 368 -cache_fb -wipe_cache -priority 1 -compression 6

# Fastest playback (great for heavier/longer animations)
mkanim.exe -width 512 -height 272 -cache_fb -wipe_cache -priority 1 -compression 6 -loop

# Native resolution with custom ending logo
mkanim.exe -width 960 -height 544 -logo my_logo.png -cache_fb -wipe_cache -priority 4 -compression 6

# Safer priority if testing an animation that stutters boot
mkanim.exe -width 640 -height 368 -cache_fb -wipe_cache -priority 16
```
