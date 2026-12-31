# Is the DRAM the GPU's write limit? (prepared 30 December 2026, not run yet)

GPU picture writes stay at 3.0 GB/s whatever the GPU and MBUS clocks are (../gpu-clock-20261230). Test: the same rates with a lower DRAM clock.

- `uboot-792.bin` (control) and `uboot-696.bin`: built by `ub_dram.sh` with the ROCKNIX toolchain, our U-Boot patches and the installed
  BL31. 792 differs from the installed one in build date and checksums only; 696 from 792 in 26 bytes (clock, timings, checksum).
- 696 and not 672 MHz: up to 672 MHz the PHY setup takes another branch, that would be a second change.
- On the Debian test card, so the ROCKNIX card isn't touched: `measure.sh card 792`, `setboot.sh uboot-792.bin`, restart, `measure.sh`,
  `setboot.sh uboot-696.bin`, restart, `measure.sh`, `setboot.sh before.bin`.
- Don't suspend with 696 MHz: the AR100 firmware sets the DRAM up again for 792 MHz.
- Starting U-Boot over USB (FEL) never got past the SPL on this SoC (sunxi-tools issue 207); not retried since the BL31 address fix.
- Expected if the DRAM is the limit: 12 % lower rates.

## Result (30 December 2026, Debian card)

Everything else fixed: CPU 1.8 GHz, GPU 696 MHz, 0.90 V. 792 = mean of four passes (original and own bootloader, no difference), 696 = two.

| | 792 MHz | 696 MHz (-12.1 %) | change |
|---|---|---|---|
| CPU write / read / copy, 4 threads, MB/s | 4190 / 4729 / 1940 | 3677 / 4230 / 1701 | -12.2 / -10.6 / -12.4 % |
| GPU picture write, MB/s | 2956 | 2676 | -9.5 % (includes about 0.4 ms per pass that don't depend on memory) |
| texture, random reads, Mtexel/s | 44.8 | 40.2 | -10.3 % |
| texture from RAM, Mtexel/s | 1238 | 1149 | -7.2 % |
| compute copy, MB/s | 1357 | 1324 | -2.5 % |
| shader, compute, cached texture, fill | | | within 0.6 % |

The DRAM is the limit for these, for the CPU as well as the GPU. No wrong words in 30 s of `memchk` (400 MB) at either clock. The
original bootloader is back on the card (compared). The Debian system may need 90 s to shut down (a user service's stop timeout).
Next: higher DRAM clocks, 816 MHz and up.

The device names flipped between restarts (the card was mmcblk0, then mmcblk2, then mmcblk0). `setboot.sh` takes the disk of the running root
file system and refuses disks with boot partitions; never pass a fixed name.

## Upwards: 816, 840, 864 MHz (30 December 2026)

Same card and method, all voltages unchanged (vdd-dram 1.10 V, vdd-sys 0.94 V). `check.sh`: 70 s `memchk` with 550 MB and four threads, then
12 s of GPU pictures compared with those made at 792 MHz.

| | 816 | 840 | 864 MHz |
|---|---|---|---|
| wrong words, wrong pictures, kernel errors | 0 | 0 | 0 |
| DDR sensor after the check | 75 C | 77 C | 79 C |

| | 792 MHz | 864 MHz (+9.1 %) | change |
|---|---|---|---|
| CPU write / read / copy, 4 threads, MB/s | 4190 / 4729 / 1940 | 4525 / 5211 / 2074 | +8.0 / +10.2 / +6.9 % |
| GPU picture write, MB/s | 2956 | 3205 | +8.4 % |
| texture from RAM, Mtexel/s | 1238 | 1302 | +5.2 % |
| texture, random reads, Mtexel/s | 44.8 | 46.9 | +4.7 % |
| compute copy, MB/s | 1357 | 1383 | +1.9 % |
| shader, compute, cached texture, fill | | | within 0.6 % |

The limit wasn't reached. Not tested: more than 864 MHz, hours of load, a cold start in the cold, suspend (the AR100 firmware sets the
DRAM up for 792 MHz and must be built with the same clock), games. The manual's maximum is 792 MHz. The original bootloader is back.

## 888, 912, 936 MHz (30 December 2026)

Same card, voltages and checks (70 s `memchk` 550 MB, 12 s GPU pictures). No wrong word, wrong picture or kernel error at any of them;
DDR sensor 78 / 80 / 81 C. At 936 MHz another 30 s of `memchk` in `measure.sh`, also clean. Forced file system check afterwards: clean.

| | 792 MHz | 936 MHz (+18.2 %) | change |
|---|---|---|---|
| CPU write / read / copy, 4 threads, MB/s | 4190 / 4729 / 1940 | 4952 / 5597 / 2241 | +18.2 / +18.3 / +15.5 % |
| GPU picture write, MB/s | 2956 | 3399 | +15.0 % |
| texture from RAM, Mtexel/s | 1238 | 1369 | +10.6 % |
| texture, random reads, Mtexel/s | 44.8 | 50.3 | +12.2 % |
| compute copy, MB/s | 1357 | 1385 | +2.0 % |

The limit still wasn't reached. The mode registers the driver sets (MR2 0x1b, MR1 0x34) stand for read latency 20 and nWR 20, which
LPDDR4 allows up to 1066 MHz as far as I remember the standard (to be checked). Above that the latencies have to change.

Memory chip, read off the package: Samsung K4F8E3S4HB-MHCJ (SEC 834, probably week 34 of 2018). 8 Gbit, 32 bit, LPDDR4. A Samsung sheet
for the 16 Gbit part with the same ending (K4F6E3D4HB-MHCJ) gives 3733 Mbit/s and -40 to 105 C, automotive. So 936 MHz (1872 Mbit/s)
is half of what the chip is made for; the limit will be the A133's controller, its PHY or the board.

## 984 MHz: the first errors (30 December 2026)

It starts and detects 1 GiB, but `memchk` (550 MB, 70 s) finds 1,136 wrong words in 16.6 billion read (132.5 GB), i.e. 1 in 14.6 million,
about 16 a second. For comparison 936 MHz: 0 in 22.0 billion. The GPU pictures were all right, so that check alone wouldn't have noticed.
The 12 printed errors (3 per thread, the rest are only counted) are single bits, all in the upper half of the 64-bit word:
5x data line 9 (1 -> 0) and 7x data line 10 (0 -> 1). Both are in the same byte lane, so it may be its timing rather than
the whole memory; not examined.

1032 and 1056 MHz weren't started, 960 MHz wasn't tested. Afterwards: original bootloader back, forced file system check clean, `memchk`
at 792 MHz clean, `dpkg --verify` shows no changed program files.

## The limit under heat (30 December 2026)

`hot.sh`: `memchk` with 450 MB and the GPU load at the same time, CPU governor performance (the CPU throttles to about 1.2 GHz).

| DRAM clock | 70 s, normal | 90 s, hot | 10 min, hot |
|---|---|---|---|
| 984 MHz | 1136 wrong of 16.6e9 words | - | - |
| 960 MHz | 0 | 22 of 17.5e9 (90 C; lines 9: 3, 10: 12, 13: 7) | - |
| 948 MHz | - | 0 (92 C) | 2 of 108.8e9 (95 C; line 10) |
| 936 MHz | 0 | - | 0 of 103.2e9 (96 C) |

So 936 MHz is the highest clock without an error, 948 MHz the lowest with one (972 MHz not started). One handheld, room temperature, stock voltages. Data lines
9, 10 and 13 are all in byte lane 1: its delays limit the clock first. A 70 s test isn't enough, 960 MHz passed it.
The original bootloader is back on the Debian card, forced file system check clean.

## Games: DRAM 792 / 864 MHz x GPU 696 / 792 MHz (31 December 2026)

ROCKNIX image 20261230 with the gvtest kernel, schedutil, CPU up to 1.8 GHz, `games.sh`, two runs per cell (fps). All 792 MHz DRAM runs came
first, then all 864 MHz runs. GPU 696 MHz at 0.90 V, 792 MHz at 1.00 V. No GPU hangs, no kernel errors in any of the 24 runs.

| Game | today (792/696) | DRAM 864 only | GPU 792 only | both |
|---|---|---|---|---|
| Rogue Squadron | 40.4 40.2 | 40.5 40.6 (+0.6 %) | 44.1 44.1 (+9.4 %) | 44.0 44.4 (+9.7 %) |
| Perfect Dark | 44.6 44.6 | 46.4 46.5 (+4.1 %) | 46.8 46.4 (+4.5 %) | 47.0 47.3 (+5.7 %) |
| Conker | 45.9 47.1 | 47.6 47.5 (+2.3 %) | 46.5 45.5 (-1.1 %) | 47.3 46.1 (+0.4 %) |

On top of the faster GPU, the DRAM clock adds 0.3 to 1.5 %, which is about the spread between runs. Perfect Dark stutters per minute: 66/60 today, 37/32 DRAM,
24/29 GPU, 23/20 both. Hottest CPU: 84-89 C today, 89-92 C with GPU 792.

Afterwards the original bootloader went back on the ROCKNIX card (read back, 792 MHz confirmed), test kernel removed. KERNEL and SYSTEM equal
the image; KERNEL.md5 and SYSTEM.md5 on /flash are older files the update doesn't replace, so `md5sum -c` there always fails.
