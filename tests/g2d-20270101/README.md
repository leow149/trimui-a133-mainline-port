# G2D rotation on the A133 (1 Jan 2027)
Question: can the 2D unit turn frames for the portrait panel instead of the GPU?

- **Hardware:** rotation block at 0x06480000 + 0x28000, same registers as the A83T DE2 rotation unit, so the mainline V4L2 driver sun8i-rotate
  works unmodified. Needed: a clock/reset variant for the G2D top registers (gates 0x00/0x04, reset 0x08, divider 0x0c, rotation = bit 1) and
  device tree nodes (SPI 91, IOMMU master 5). `g2d-test.patch`, kernel branch `g2d-test`, test only (no binding documents, not split up).
- **Correct:** `rot.c`, 4 sizes x 4 angles, 300 frames each, every pixel of the last frame compared: 0 wrong, no IOMMU faults.
- **Speed at 300 MHz:** 1280x720 by 90 degrees median 2.66 ms (max 5.3 ms), about one pixel per clock; CPU 0.2 ms per frame.
- **Against the GPU** (`mix.c`, steady CPU clock, median of 5 runs, ms per frame, G2D running in parallel to the GPU):

| textured layers | no rotation | GPU turns | G2D turns |
|---|---|---|---|
| 0 (rotation only) | - | 3.05 | 2.49 |
| 1 | 3.00 | 5.84 | 4.83 |
| 3 | 3.70 | 6.52 | 5.27 |
| 6 | 6.13 | 8.94 | 7.38 |

- The GPU needs about 2.8 ms per turned frame; the G2D still costs 1.3-1.8 ms, presumably because both share the memory. Saving 1.0-1.6 ms per frame.
- Programs that draw turned themselves and go straight to the display (RetroArch, PPSSPP, DraStic) save the whole 2.8 ms and the copy.
- Not tested: buffers shared between GPU, G2D and display; other G2D clock rates; KWin.
- **Superseded:** the GPU can write its tiles turned at no cost, see `../pbe-rotation-20270101/`.
