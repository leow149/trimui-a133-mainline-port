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
offset on the start address, calculated but not run on a partial area yet.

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
- Not tested: whether a turned load gives the right picture (Brotato draws over it), readback, blits to the window, other programs, KWin popups/overlays.
