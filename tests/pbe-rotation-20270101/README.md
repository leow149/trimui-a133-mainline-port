# Rotation in the GPU's pixel back end (1 Jan 2027)
Question: can the GE8300 write finished tiles to memory turned, so that frames for the portrait panel need no copy?

PBESTATE_REG_WORD0 has a 2-bit `rotation` field; Mesa's pvr driver always sets 0 degrees ("FIXME: Remove rotation and y_flip hardcoding if
needed"). `test-driver.diff` (branch `pbe-rotation` in mesa-hic) sets it from PVR_TEST_ROT. `pbe.c` draws pixels that hold their own position, finds
the mapping to memory and compares every pixel. Steady CPU clock, 40 passes each, median.

- **Linear target: works.** 1280x720, 1279x717, 333x211 and 256x128: every pixel in place at all angles tested. Value 1 = 90 degrees clockwise
  (top left ends up top right), 2 = 180, 3 = 270. The result starts at the base address; nothing is written in front of it.
- **No cost:** 1280x720 8.27 ms without, 8.26 / 8.27 / 8.27 ms with 90 / 180 / 270 degrees; heavy shader 136.70 / 136.70 / 136.72 ms.
  (8.27 ms is this test's shader; only the difference counts.)
- **Twiddled target: does not work.** Blocks of 16x16 pixels move to the right place, the pixels inside them are not turned. The display reads linear pictures.
- No GPU faults. Not tested: render areas smaller than the picture, loading a turned picture back into the tiles, partial renders, y_flip,
  other pixel formats, real programs.

## Real programs (window pictures), 1 January 2027, evening

`window-pictures.diff` (test driver, not installed): the Vulkan window code creates the picture turned, the driver stores it turned and turns the
coordinates when it loads it back. GL programs get there with `MESA_LOADER_DRIVER_OVERRIDE=zink`; angle from `MESA_VK_WSI_WL_STORE_ROTATION=90`.
Scripts: `gl.sh`, `brot.sh` (Brotato's title screen without sound), `fb.py` (which picture the display shows), `jobs.py`.

Smaller render areas: the turned picture moves, because the hardware counts from the far edge of the area (pbe.c with `AREA=`); corrected with an
offset on the start address, checked with `ops.c`.

| | fps |
|---|---|
| glmark2 texture, fullscreen: unturned / 90 / 90 again | 278 / 355 / 338 |
| Brotato title, normal route (dri2) | 29 (three runs, one at 28) |
| Brotato title, Vulkan window code, unturned / 90, explicit sync | 24 / 24 |
| Brotato title, Vulkan window code, unturned, implicit sync | 29 |
| Brotato title, Vulkan window code, 90, implicit sync | 32, repeated 32 |

- With 90 the display shows the program's own picture (format and size in the DRM state), KWin copies nothing. Screenshots are upright.
- Explicit sync: SDL waits for KWin's frame callback; the GPU was idle 19-25 % of the time (firmware log), 2 % on the normal route. Present mode
  mailbox/immediate and a fifth picture changed nothing; hiding the explicit sync protocol in the driver did. Suspected reason: KWin patch 0005 skips the
  wait only for implicit fences.
- Brotato loads the window picture back every frame, on both routes. Its main pass takes about 24 ms of GPU time per frame.

### All kinds of access, and the angle

`ops.c`/`ops.sh` (results: `ops.txt`) ask for the turned storage directly, without a window, and compare every pixel with the same operation on a normal
picture: 25 operations at 3 angles and 2 sizes. Continuing a picture (whole/part, render pass/dynamic), clearing, reading back, uploading, copying and
unsmoothed scaling are exact. Smoothly scaled copies differ by one colour step in 0.4-1.7 % of the pixels they cover.

- Copies into a turned picture use the PBE rotation as well, copies out of one swap the axes in the copy shader (`coords * scale + offset`).
- Render passes make their load programs before the picture is known; a fitting one is taken from the device's cache when the pass starts.
- Binding a second `wl_output` on the program's connection crashes SDL (KWin reports `wl_surface.enter` with it), so the driver asks for the angle on a
  connection of its own: 1.4-1.6 ms per swapchain. Only used if there is exactly one display. An outdated angle costs speed, not the right picture.
  Probably not acceptable upstream like this; `wl_surface.preferred_buffer_transform` only reaches the program itself.
- Without any angle setting: glmark2 352 fps (275 unturned), Brotato title 32 fps (implicit sync).
- Open: a program that uses its window picture as a texture gets it turned. The driver logs this ("ROT sampled"); neither program did it.

### Menu, RetroArch, KWin

`kwin-attach-explicit-fences.patch`: KWIN_NO_IMPLICIT_FENCE_WAIT for explicit sync. `99-zink.conf`: in /usr/share/drirc.d it sends all OpenGL programs through the Vulkan
window code, no switch per program (glmark2 253 -> 323 fps, menu).

- Menu: turned picture identical, scanned out directly, KWin CPU 12 -> 4 %.
- Brotato title: 32 fps with the KWin patch, 24 without (29 on the old window route).
- Rogue Squadron (seconds 60-90, N64 = OpenGL), unpatched KWin: turned by the driver 36.5-36.6 fps, by RetroArch 36.8-37.1; by KWin 33.5 (patched KWin).
- **Patched KWin + N64 through the Vulkan window code: 54-245 stutters per minute**, 2-12 with either one alone. See below. These programs use mailbox and
  wait for the frame callback in EGL, not wp_fifo, so the fifo exception in the patch does not help. Do not use the KWin patch like this.
- Super Mario World (Vulkan in RetroArch), turned by the driver: 50.1 fps, no stutters, one 15 s run.
- Trap: the menu start runs `systemctl import-environment`, so a variable in a test drop-in of essway leaks into KWin and every game until
  `systemctl unset-environment`. It was set in the runs 221305-225634 and the "+m" ones; those N64 runs used the new window route.

### Where the N64 stutters come from (Rogue Squadron, one 20 s run per case)

`timeline.sh` records the Wayland messages, `timeline*.py` evaluates them. All cases reach 36.5-38.1 fps.

| KWin | OpenGL route | stutters/min |
|---|---|---|
| patched | old (dri2) | 6 |
| patched | Vulkan window code | 197 |
| patched | same, two more pictures (6) | 128 |
| patched | same, implicit sync | 75 |
| patched | same, GPU gets its work before the wait (`kopper-flush-first.diff`) | 176 |
| original | Vulkan window code | 9 |
| original | same, GPU gets its work before the wait | 287 |

- Kopper waits for the frame callback before it flushes, dri2 flushes first. Changing that removes a delay of up to 20 ms before the commit, not the stutters.
- There are two patterns with the same rate, 1-2-2 and 1-1-3 refreshes, and a run switches between them. The Vulkan window code falls into 1-1-3 as soon as
  it does not wait for the finished picture; the old route stayed in 1-2-2. What makes it switch is not known.
- The stutter counter overstates it: the game draws something new for about every second picture, so new pictures come after about 2-4-4 instead of 3-3-4.
- KWin cannot tell Brotato (gains from not waiting) and N64 (loses) apart: both use mailbox and wait for the frame callback.

So: no KWin patch, and OpenGL stays on the old route. To turn OpenGL pictures, the old route (EGL dri2 on Wayland) needs the turned storage itself.

## OpenGL on its normal route (EGL dri2), 2 January

`egl-pictures.diff`: EGL asks for the angle when a window is created (own connection as above), passes it as two bits with the picture's use flags, Zink chains it to
the image (`wsi_image_create_info::store_rotation`), the PowerVR driver does the rest as before. Original KWin, no setting per program, no change of route.

| | today | turned |
|---|---|---|
| glmark2 texture, fullscreen | 257 fps | 388 fps |
| Brotato title | 29 fps | 32 fps |
| Rogue Squadron, two 30 s runs | 37.3 / 36.7 fps, 4 / 4 stutters per min (RetroArch turns) | 38.9 / 36.4 fps, 6 / 6 (RetroArch's turning switched off) |
| Menu | KWin 12 % CPU | 5 %, 50 pixels differ from before |

No GPU faults. Open: no check that the Vulkan driver knows the angle (an older one would show a wrong picture); damage is always the whole window; a program that
sets a buffer transform itself (DraStic's and PPSSPP's setting) must not get a second one, today the output is unrotated for those; sampling the window
picture; only tried with fullscreen windows; the angle is read once per window.

## Safety check, missing cases, PPSSPP and DraStic, 2 January

- Zink asks the Vulkan driver (`wsi_image_format_properties::store_rotation`, chained to VkImageFormatProperties2) and EGL only turns if it says yes. New OpenGL
  files with the installed Vulkan driver: turning stays off, all results as before.
- Turned window pictures are never used as a texture: `zink_blit` takes an upright copy first, `glReadPixels` into a buffer takes the ordinary path (it returned
  wrong pixels before).
- `glops.c`/`glops.sh`: 19 reads, copies, blits and overdraws at 4 angles, window and fullscreen, with and without alpha, after 5 pictures and after a resize. All
  exact, except `blit, part, smaller` (nearest, with alpha): 1.2 to 2.5 % of the pixels come from the source pixel next door, where the sample point lies exactly between
  two. Careful: busybox `diff` marks lines with `+`, so a count of `>` is always 0.
- PPSSPP without its rotation setting: 59.2 / 59.1 fps, 2 / 4 stutters per min, as today (59.0, 4). `start_ppsspp.sh` switches LowLatencyPresent off only
  together with DEVICE_APP_ROTATION; with it on: 43.6 fps.
- DraStic without its rotation setting: depends on the start, 53 to 59 fps and 0 to 370 stutters per min (13 starts), with OpenGL ES as well as OpenGL. Our SDL2 patch 0010 queues frames
  (wp_fifo) only if SDL turns them. With `sdl2-queue-fullscreen.patch` (queue for every fullscreen window): 5 of 5 starts 59.0-59.1 fps, 0 to 2 stutters in 10 s. Brotato (32 fps) and
  the menu are the same with it.
- DraStic hung at its start in 3 of 5 runs with the new files, the turning off and its own rotation setting: its main thread waits in its own code for one of its own threads (a
  debugger wakes it up); all graphics threads idle. Not seen in 4 starts with the installed files, nor in 18 with the driver turning. Unexplained why this combination hits it.

Open: a long run in real games; damage is always the whole window; the angle is read once per window; removal of the rotation settings in runemu.sh (RetroArch, PPSSPP,
DraStic) must come in the same image, or SDL's and EGL's turning collide.

## Image 20270102 with the change (installed on the handheld)

Mesa 0056/0057, SDL2 0010 (queue), no rotation settings in RetroArch, PPSSPP
and DraStic. governor schedutil, no GPU faults in any run.

| Test | fps | stutters/min |
|---|---|---|
| New Super Mario Bros. (DS), short / 5 min | 59.2 / 59.0 | 0 / 15.6 (longest 34 ms) |
| Need for Speed (PSP), short / 5 min | 58.8 / 59.2 | 4.8 / 0.6 |
| Rogue Squadron (N64), short / 5 min | 41.8 / 46.2 | 6.0 / 20.4 |
| Conker, first start / three repeats | 43.9 / 46.8, 46.9, 47.3 | 20.9 / 11, 9, 7 |
| Perfect Dark, first start / three repeats | 43.4 / 46.1, 46.2, 46.0 | 56.8 / 35, 39, 53 |
| Super Mario World (SNES) | 50.2 | 0 |
| Brotato title screen, 7 min | 31-32 | - |

First starts are slower because a new driver means new shader caches. Pictures
upright in all games, in the menu and after one sleep/wake cycle.
Brotato ends with SIGABRT when systemd stops it at the time limit; harmless.

## Without our Mesa patch 0010 (core linear-filter bit for linear images)

Installed driver vs the same without 0010: mksc 59.2/59.2 vs 59.1/59.1, smw
50.2/50.1 vs 50.1/50.2, glmark2 texture 377/373 vs 355/382, desktop 43 vs 43,
terrain 11 vs 11. Conker once without it: 43.9 (new shader cache, no repeat).
