# GPU clock and voltage limits (30 December 2026)

Test kernel with `gvtest.c` (sets the GPU clock while the GPU is off, and AXP717 DCDC2) and `gpu.dts`, started once.
`gpuload.c` compares every picture with a reference pixel by pixel; `gp.sh` also counts GPU resets. About 6 s per point, 62-76 C,
one handheld. Nothing of this is installed.

| GPU clock | lowest error-free | first errors |
|---|---|---|
| 600 MHz | 0.82 V | 0.81 V |
| 648 MHz | 0.85 V | 0.84 V |
| 696 MHz (installed, 0.90 V) | 0.89 V | 0.88 V (in some of the runs) |
| 720 MHz | 0.91 V | 0.90 V (in some of the runs) |
| 744 MHz | 0.93 V | 0.92 V |
| 768 MHz | 0.96 V | 0.95 V |
| 792 MHz | 0.97 V | 0.96 V |
| 816 MHz | 1.00 V | 0.99 V |
| 840, 888 MHz | - | 1.00 V |

- Hot, all CPU cores loaded, 25 s: 696 MHz 0.90 V (87 C), 744 MHz 0.95 V (83 C), 792 MHz 1.00 V (85 C) without errors.
- 504 MHz: fine at 0.80 V, the whole system froze below that (last point started: 0.78 V) and the watchdog reset it. DCDC2 feeds
  more than the GPU. Don't go below 0.80 V.
- Blending is by far the most sensitive load. Maximum tested voltage 1.00 V.
- Speed 696 -> 792 MHz (+14 %): arithmetic shader and blending follow in part (32.2 -> 28.5 ms, 5.81 -> 5.32 ms), heavy
  texture reads don't (55 ms at every clock from 480 to 888 MHz): memory is the limit there.

| 60 s, schedutil, 1.8 GHz, fps | 696 MHz 0.90 V | 792 MHz 1.00 V |
|---|---|---|
| Conker | 46.8 | 45.7, 47.0 |
| Majora's Mask (50 is the limit) | 49.8 | 49.8 |
| Rogue Squadron | 40.4 | 44.0 |
| Perfect Dark | 44.8 | 46.0 |

One run each, except Conker at 792 MHz. No GPU hangs in 9 runs. The second Conker run at 792 MHz reached 91 C and throttled the CPU.
Power wasn't measured (no meter).

Open: `note-deadlock.txt`, a deadlock in the powervr driver after GPU hangs. Also check whether Perfect Dark's hang with more than two
depth bias entries (docs/gpu-perf-vs-stock.md) still happens at a higher voltage; it was only examined at 0.90 V, 0.01-0.02 V above
the limit.

## Synthetic benchmarks: only the GPU clock changes

Voltage 1.00 V throughout, CPU fixed at 1.8 GHz, DRAM 792 MHz. `glbench.c` (off-screen, one property per test), `bench.sh`, passes up
and down averaged, difference between the passes at most 1.1 %, no GPU hangs, 69-75 C. Table: `an.py bench1.txt`.

| | 504 | 600 | 696 | 744 | 792 MHz | 792 vs 696 |
|---|---|---|---|---|---|---|
| fill, blended, Mpixel/s | 760 | 899 | 1036 | 1104 | 1171 | +13.1 % |
| texture, cached, Mtexel/s | 1181 | 1391 | 1598 | 1702 | 1802 | +12.8 % |
| texture from RAM, Mtexel/s | 1064 | 1164 | 1239 | 1273 | 1305 | +5.4 % |
| texture, random reads, Mtexel/s | 44.6 | 44.8 | 44.6 | 44.6 | 44.9 | +0.5 % |
| pixel shader, GFLOP/s | 10.95 | 13.00 | 15.05 | 16.09 | 17.11 | +13.6 % |
| triangles, Mtri/s | 7.53 | 8.82 | 10.02 | 10.59 | 11.08 | +10.6 % |
| compute float, GFLOP/s | 2.03 | 2.42 | 2.79 | 2.99 | 3.17 | +13.6 % |
| compute integer, GIOP/s | 1.38 | 1.64 | 1.90 | 2.04 | 2.16 | +13.7 % |
| compute copy, MB/s | 1031 | 1201 | 1359 | 1424 | 1494 | +9.9 % |

One run each: vkmark 397 / 450 / 468 and glmark2 (1280x720, off-screen) 190 / 205 / 211 at 504 / 696 / 792 MHz (`vk1.txt`, `gm1.txt`).
Their heavy scenes gain 9-12 %, the ones above 300 fps hardly anything (overhead per frame).

Open: compute reaches a fifth of the pixel shader's rate for the same arithmetic.

`gvtest`: a clock change requested too early cancels the GPU's pending runtime suspend; `setclk.sh` waits for it.

### Why glmark2 gains so little

Frame times at three clocks split into a part that follows the clock and a fixed one: glmark2 `texture`, `effect2d`: 7 % follow the clock,
2.5-2.7 ms are fixed; `terrain` 78 %, vkmark `effect2d` 91-93 %. `glpass.c` (one trivial draw per pass, 696 MHz): about 0.4 ms per pass
whatever its size, plus 1.3 ms per million pixels, i.e. about 3.1 GB/s for writing the finished RGBA8 picture to RAM. CPU part 0.04 ms.
Stock needs the same for a 720x1280 clear (1.8 ms, ours 1.9 ms). Not explained yet: about 1 ms of glmark2's fixed part; perhaps the
depth buffer is written to RAM as well (unchecked).

## Internal bus (MBUS) and memory rates

`gvtest` with an `mbus` control, `mb.sh`: only the MBUS clock changes (GPU 696 MHz 0.90 V, CPU 1.8 GHz, LPDDR4 792 MHz, i.e. 6.3 GB/s
in theory). Each clock twice, 528 MHz four times; no errors and no new kernel messages. Register read back by the clock driver.

| | 396 | 528 (stock and ours) | 600 MHz |
|---|---|---|---|
| GPU picture write, MB/s | 2955 | 2976 | 2970 |
| compute copy, MB/s | 1353 | 1359 | 1361 |
| texture from RAM, Mtexel/s | 1229 | 1237 | 1242 |
| CPU write, 4 threads, MB/s | 4264 | 4193 | 4197 |
| CPU read, 4 threads, MB/s | 4746 | 4700 | 4744 |

MBUS isn't the limit for CPU or GPU. The display, video and DMA masters weren't measured. No reason to change it.

GPU picture write against the GPU clock (`glpass`, 2048x2048): 5.88 ms at 504, 5.64 at 696, 5.61 at 792 MHz, so it doesn't depend on
the GPU clock either. The GPU writes 3.0 GB/s, the CPU 4.2. Open: is it the DRAM or the GPU's own port? A lower DRAM clock
would tell (rates follow it or not) with less risk than a higher one.
