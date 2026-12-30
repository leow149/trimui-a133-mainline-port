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
