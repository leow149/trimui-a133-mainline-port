# CPU voltage and clock limits of this A133P, measured 2026-12-30

One device, CPU supply TCS4838 (0.7125 V minimum, 12.5 mV steps). Load: `bt` (result-checked matrix, integer and
memory work on 4 cores), SD card read-only, voltage held by `mod/vtest.ko` with `test.dts`. Power: FNB58 at the USB
port, charge current 0, backlight off, mean of two passes with 12 s per point. Idle 1.49 W.

| MHz | now | lowest pass, short | lowest pass, long | power now | power at limit |
|---|---|---|---|---|---|
| 408 | 0.900 | 0.7125 | 0.7125 (60 s) | 1.73 W | 1.64 W |
| 600 | 0.900 | 0.725 | - | - | - |
| 816 | 0.900 | 0.725 | 0.725 (90 s) | 1.92 W | 1.78 W |
| 1008 | 0.900 | 0.750 | 0.750 (90 s) | 2.00 W | 1.85 W |
| 1200 | 0.9375 | 0.800 | 0.800 (90 s) | 2.13 W | 1.96 W |
| 1416 | 1.025 | 0.8625 | 0.8625 (90 s) | 2.48 W | 2.11 W |
| 1608 | 1.100 | 0.9375 | 0.9375 (90 s) | 2.75 W | 2.38 W |
| 1800 | 1.1875 | 1.0125 | 1.025 (90 s) | 3.29 W | 2.65 W |
| 1896 | - | 1.0625 | - | - | 2.79 W |
| 1992 | (1.250) | 1.1125 | 1.1125 (25 s) | 3.81 W | 3.04 W |
| 2040 | - | 1.1375 | - | - | - |
| 2088 | - | 1.1625 | - | - | - |
| 2160 | - | fails at 1.2125, throttled at 1.225 and above | - | - | - |

- `curve50.dts` (limits + 50 mV, up to 1.8 GHz): 2 min at 1.8 GHz and 8 min of random clock changes (16812), no errors.
  2 min at 1.8 GHz: 2.87 W and 84 C instead of 3.40 W and 94 C.
- One real crash: 1416 MHz at 0.850 V. The other two were 2040 MHz at 1.125 V after minutes at the thermal limit, and two
  overlapping runs (own mistake, in sweep.log at 14:05). In all other cases the calculation errors came first.
- The TCS4838 keeps its voltage over a watchdog reset; the bootloader runs at 1008 MHz.
- Not tested: a cold device, other units, ageing.

## Boost test (`boost.dts`: 50 mV curve, 1992 MHz at 1.1625 V, 2088 MHz at 1.2125 V, boost only below 80 C, 20 us settling time)

- 2088 MHz: 1 core 45 s at 68 C; 2 cores 38 s until 80 C; 4 cores about 2 s, then 1.8 GHz most of the time (344.9 it/s in 60 s,
  not more than plain 1.8 GHz with 349). 8677 random clock changes, 8/8 sleeps (4 from full load): no errors, no crash.
- Short loads, 1.8 -> 2.088 GHz, ondemand: gzip of 6 MB 1200 -> 1039 ms, python start 709 -> 659 ms, 2 s of work 2010 -> 1732 ms.
- schedutil is slower than ondemand for 5 and 20 ms of work after a rest (15.0 and 40.1 ms against 11.7 and 26.9 ms).
- Games (2 runs each, fps): conker 46.8/47.0 -> 48.1/47.4, schedutil 47.3/48.4; nfs 58.6/59.2 -> 59.2/59.2; mph 59.2 in all.
  Gran Turismo didn't start (zip file).
- The first 4-core runs in `stab.out` overlap (script error), the clean repeat is in `slp.txt`.

## Boost on the slider (`slider.dts`, this unit only)

- At least 0.85 V up to 1200 MHz, limits + 50 mV above that, 1992 and 2088 MHz as `turbo-mode` points, boost only below 80 C.
- Slider right = boost (`input_sense`, `DEVICE_BOOST_SWITCH`). Needs "cpufreq: fix policy max not returning to non-boost freq
  on boost disable" (v7, on linux-pm), otherwise the limit stays at 2088 MHz.
- Tested: 4 moves, moved while asleep, start of the service with the slider on, 4 sleeps from full load.
- Sources of the voltages: Allwinner's BSP has the c0 table up to 1.8 GHz; the 2 GHz point (1.25 V) is only in TrimUI's.
  MinUI-Zero measured a Brick with limits within 12.5 mV of these, and warns about light loads at 816 MHz and below.

## Faster clock changes (30 Dec 2026, stock voltages, 1.8 GHz)

`burst.c`: median time for 5 / 20 ms of work after a rest. ondemand 300 Hz 12.4 / 27.7, ondemand 1000 Hz 8.2 / 23.8,
schedutil 16.3 / 35.8, schedutil + uclamp.min=max 5.6 / 20.7, performance 5.0 / 20.0. One switch takes 0.2-0.5 ms.

Games, fps / mean MHz: NFS ondemand 59.0, 59.2 / 1470, 1481; schedutil 59.2 (3 runs) / 1698-1732; clamped 59.2 / 1765.
Conker ondemand 47.2 / 1751; schedutil 47.7, 47.8 / 1800; clamped 46.1 / 1795. Menu at rest: 880, 790, clamped 1370 MHz.

- Games live in `games.slice`; the clamp must be set on the slice AND the group inside it. Runs `nfs-uc` before 18:20 and
  `conker-uc` before 18:26 were NOT clamped (wrong group).
- UCLAMP_TASK changes struct layouts: all modules have to be rebuilt with the kernel.
- Power not measured.

## Boost in games: the 50 mV curve is NOT safe (30 Dec 2026)

- `slider2.dts` (limits + 50 mV, 2088 MHz at 1.2125 V), schedutil, game clamped to max: Conker froze after about 2 min. Core 3 stopped,
  RCU stall, no answer to IPIs, only the power button helped. NFS ran twice.
- `stockv.dts` (vendor voltages, 1992 and 2088 MHz at 1.25 V), the rest unchanged: 3 of 3 Conker runs fine. So most likely the voltage;
  the limits above come from a pure CPU load and are too optimistic for games. The low curve froze only once, not repeated.
- `turbo-mode` OPPs are useless with schedutil + clamp: 100 % is the highest non-turbo clock. Use normal OPPs and `scaling_max_freq`.
  Then 408 -> 2088 MHz takes 0.4-0.9 ms.
- Conker fps (stutters/min): ondemand 1.8 GHz 47.2, 46.9 (12.9, 12.9); schedutil 1.8 GHz 47.7, 47.8 (8.0, 8.0), clamped 46.1 (12.9);
  boost at 1.25 V 47.1, 48.1, 48.2 (12.0, 8.0, 6.0), 84-87 C, throttled. NFS: full speed everywhere, 67 C against 76 C.

## Final slider version, one-time start (30 Dec 2026, `stockv.dts`)

Slider -> `scaling_max_freq` (1.8 / 2.088 GHz) and `kernel.sched_util_clamp_min` (0 / 1024); games are started with `uclampset -m 1024`.
- NFS 59.2 fps (81 C, throttled), slider moving 59.2; Conker 47.5 (90 C, throttled), slider moving 46.5. 91 of 92 samples matched the slider,
  the other one was taken during a change. 6 of 6 sleeps from full load (98 C with 4 busy cores), no kernel errors.
- Conker on average: ondemand 47.1, schedutil 1.8 GHz 47.8, boost 47.7 (4 runs): the governor helps, the higher clock does not show.

Installed with image 20261230 (kernel 214a856d). After a full restart with the slider on the right the boost is on; NFS started from the image has the clamp.
