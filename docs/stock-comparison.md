# Stock firmware and our port, measured on the same device (2026-12-27)

Same binaries on both (`sb`, `glcmp`, sources in the `tools/` of the mainline work tree), same laptop as the Wi-Fi peer,
same channel. Stock: Tina Linux 4.9.191, vendor GPU driver 1.19. Ours: Linux 7.4, Mesa 26.3.3 (Zink on the open driver).

| | Stock | Ours |
|---|---|---|
| CPU maximum | 2.0 GHz, 1.8 GHz within seconds under load (75 °C) | 1.8 GHz |
| Integer, 1 / 4 threads (M/s) | 82 / 307 at 2.0 GHz, 75 / 275 at 1.8 | 74 / 277 |
| Matrix, 1 / 4 threads (M/s) | 9.1 / 29-31, 8.3 / 28.9 at 1.8 | 8.2 / 29-30 |
| memcpy, 1 / 4 threads (GB/s) | 0.94 / 1.2 | 1.15 / 1.63 |
| Memory latency (ns) | 195 | 215 |
| eMMC, sequential / random 4k | 82 MB/s / 3900 IOPS | 80.5 MB/s / 4700 IOPS |
| Wi-Fi receive / send (Mbit/s) | 64-66 / 73 | 80-82 / 69-70 |
| Ping, average | 55 ms | 7 ms |
| GPU clock | 702 MHz | 696 MHz |
| Sleep, charger off, at the USB input | 179-201 mW (deep sleep) | 824-843 mW (s2idle) |

OpenGL ES, 720x1280, ms per frame (median). Zink's own overhead is part of our numbers.

| | Stock | Ours |
|---|---|---|
| clear + flat | 1.8 | 2.8 |
| textured | 2.7 | 4.7 |
| 2 layers, blended | 2.7 | 13.0 |
| 8 layers, blended | 4.6 | 54.6 |
| 640x480 scaled up | 2.1 | 4.9 |
| heavy shader (48 loop rounds) | 21.5 | 208 |
| 60000 triangles | 5.5 | 7.4 |
| upload 640x480 + draw | 5.7 | 7.3 |
| draw + read back | 10.7 | not finished in ~10 s |

Blending is just as slow through Vulkan alone (`vkpass src=linear blend=1`): 2.65 ms for one opaque layer, 46.7 ms for 8
blended ones. So it's the driver or its shader compiler, not Zink. Cause unknown. That the vendor driver really draws
all 8 layers wasn't checked (the picture was not read back).

## OpenGL ES repeated with the driver of image 20261230 (30 December 2026)

Same `glcmp`, GPU at 696 MHz (stock 702), two runs each, ms per frame (median). Needs `PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1`,
otherwise it silently runs on the CPU (softpipe).

| | Stock | Ours, 27 Dec | Ours, 30 Dec |
|---|---|---|---|
| clear + flat | 1.8 | 2.8 | 1.9 |
| textured | 2.7 | 4.7 | 2.9 |
| 2 layers, blended | 2.7 | 13.0 | 3.1 |
| 8 layers, blended | 4.6 | 54.6 | 5.8 |
| 640x480 scaled up | 2.1 | 4.9 | 2.4 |
| heavy shader (48 loop rounds) | 21.5 | 208 | 30.8 |
| 60000 triangles | 5.5 | 7.4 | 6.8 |
| upload 640x480 + draw | 5.7 | 7.3 | 5.2 |
| draw + read back | 10.7 | not finished | 10.0 |
