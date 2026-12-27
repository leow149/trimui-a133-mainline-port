# SCP (AR100) firmware for deep sleep, work in progress

Reference: how the stock firmware does it, in the port repo `docs/stock-sleep.md`. Clean-room: no vendor code.

`stage1/`: test program for the AR100, loaded from running Linux over `/dev/mem` (`run MODE HOLD_US`), nothing installed.
`stage1.py` (encoder `enc.py`) writes `stage1.h`; `run.c` loads it, arms the watchdog (10 s) and compares 128 MB of DRAM.
A hang ends in a watchdog reset. SRAM A2 doesn't survive that reset, RTC registers do: the last step and value are in
0x07000110/114.

AR100 facts: address 0 = SRAM A2 0x100000, reset vector 0x100 (only its first word is writable, the next reads as l.nop),
released by bit 0 of 0x07000400, 24 MHz after reset, tick counter SPR 0x5001. Vectors 0x101f80-0x103fff aren't RAM.

Results 2026-12-27, Linux running with all four cores:

| Mode | What | Result |
|---|---|---|
| 1 | self-refresh by software (PWRCTL bit 5) | 100 ms, data intact |
| 5 | + DRAM clock and bus gate off | 100 ms, data intact |
| 13 | + PLL_DDR off | controller returns to normal (STAT 1), but the DRAM doesn't work: watchdog reset |
| 3 (first version) | + DFI low power (DFIMISC 0x1f20), clocks on | hangs, step unknown (no RTC trace then) |

So once the PLL was off, the PHY has to be set up again with the DRAM held in self-refresh, as stock does.
Next: the U-Boot DRAM code (controller, PHY, training) built for the AR100.

`stage2/`: the U-Boot DRAM driver (unchanged, from the U-Boot tree) built for the AR100 with `or1k-elf-gcc`. `run2 1 HOLD_MS`
suspends Linux (s2idle, RTC wakeup after 9 s). Once all cores are off for 1 s, the AR100 puts the DRAM into
self-refresh, turns off its clocks, resets and PLL, waits, and does the full controller, PHY and calibration setup.
The AR100 log goes to the console UART (`uartlog.py`).

Results 2026-12-27: 4 of 4 runs good (1 x 1 s, 3 x 4 s): all 364 controller registers as before, no time-outs, 128 MB
unchanged, Linux resumes. USB input power with the charger off: about 885 mW in s2idle with the AR100 busy, about
648 mW with the DRAM part off (0.24 W less).

Lessons:
- `l.muli` gives wrong results on this AR100. `build.sh` only accepts instructions that the stock firmware uses too.
- The DRAM controller must not be read between its reset and the unlock in `mctl_com_init()`: the bus hangs.
- Resetting the controller loses pending accesses, so all cores (and DMA) must be off. `0x09010080` reads 0x000f0000 then.
- Linux stops its watchdog while suspended, the AR100 has to arm it.
- Non-secure code reads some PRCM registers as 0, the AR100 sees the real values.

Later the same day, mode bits 2 (wait for a wakeup) and 4 (all PLLs off, buses on the 24 MHz crystal):
- wakeup by the RTC alarm: 5 of 5 (1 x mode 3, 4 x mode 7), DRAM usable about 7 ms after the alarm. The PMIC interrupt is
  watched too, but not tested yet. HOLD_MS is the time limit then.
- power with everything off: **561 mW** (648 with only the DRAM part off).
- The GIC distributor is off meanwhile, so that no core starts. It shows nothing as pending in that state, so the AR100
  looks at the RTC and NMI registers directly. A loop that waits forever and feeds the watchdog needs a time limit.

Open: the power button, telling the AR100 when Linux really suspends (idle cores alone aren't enough: the display reads
the DRAM), loading this at boot, and vdd-cpu / vdd-sys / PLL supply off. The last one
loses all SoC registers, so it needs PSCI SYSTEM_SUSPEND in TF-A and drivers that restore their state.
