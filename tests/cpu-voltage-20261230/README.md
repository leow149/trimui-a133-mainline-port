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
- Not tested: a cold device, other units, ageing, GPU load at the same time, sleep.
