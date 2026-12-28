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
- wakeup by the RTC alarm: 5 of 5 (1 x mode 3, 4 x mode 7), DRAM usable about 7 ms after the alarm. The power button (PMIC
  interrupt) woke it as well, 1 of 1. HOLD_MS is the time limit then.
- power with everything off: **561 mW** (648 with only the DRAM part off).
- The GIC distributor is off meanwhile, so that no core starts. It shows nothing as pending in that state, so the AR100
  looks at the RTC and NMI registers directly. A loop that waits forever and feeds the watchdog needs a time limit.

Mode bit 8 (PLL supply ALDO4 off, needs bit 4):
- 4 of 4 runs good (mode 15, RTC wakeup), contents intact, about **510 mW**. DRAM usable less than 20 ms after the alarm.
- Without ALDO4 the 24 MHz clock seems to be gone as well: with the AR100 on it, it stopped. It has to run from the
  internal oscillator (13.1 MHz measured), with nothing outside the always-on part accessed.
- Linux leaves that oscillator off (`0x07000160` bit 0). Switching the AR100 to it then hangs the AR100.
- The I2C controller may be in reset with its clock off (runtime PM), so the AR100 turns it on and puts it back.
- The always-on watchdog (`0x07020410`..) needs the key 0x16aa in the upper half of its config and mode registers. Tested.
- If it fails with ALDO4 off, the watchdog reset brings the supply back too (seen twice).

`stage2/fwtest MODE SECS` runs the firmware while Linux runs (32: watchdog reset, 64: clock switching), `try.sh` does one
suspend run with the console log. If Linux refuses to suspend (`musb_bus_suspend ... a_wait_bcon`), unbind `musb-hdrc`:
a USB-C charger pulls the ID line low, and the USB controller can get stuck in host mode after boot. That also blocks the
normal standby, so it needs a real fix.

## System suspend with TF-A (2026-12-27)

TF-A branch `a133-2.16-suspend` offers PSCI SYSTEM_SUSPEND, but only for the boot after `dsmark` (mark 0x44534c50 in RTC
register 0x0700011c, cleared at once), and it refuses the call unless the AR100 firmware has set the ready word in the
mailbox (SRAM 0x112e00). BL31 flushes the caches and waits in WFI, the AR100 does the rest and starts core 0 from reset.
Test code: the OS can write the mailbox, which holds register ranges for BL31 to save (not used yet).

| Mode | Off | Result | Power |
|---|---|---|---|
| 130 | CPU cluster | 1 of 1 | not measured |
| 143 | + DRAM, all PLLs, ALDO4 | 1 of 1 | 514 mW |
| 159 | + vdd-cpu (TCS4838) | 1 of 1 | 505 mW |

RTC wakeup, 128 MB compared, all four cores back.

One-way test (mode 415, ends with a watchdog reset) with more supplies off, one after the other:

| Also off | Power | Saves |
|---|---|---|
| DCDC2 (vdd-sys) | 397 mW | 108 mW |
| BLDO1 (Wi-Fi/BT) | 303 mW | 94 mW |
| CLDO1 + CLDO4 (panel) | 228 mW | 75 mW |
| ALDO1, BLDO4, CLDO2, DCDC4 | 228 mW | nothing |

Stock: 180 to 200 mW. HOLD is in 24 MHz ticks, so waits on the 13 MHz oscillator take 1.8 times as long.

With a kernel that turns off the Wi-Fi and panel supplies in suspend (linux-7.4 branch `wip/suspend-rails`), charger off:

| | sound output stopped | menu running (PCM open) |
|---|---|---|
| s2idle | 0.60 W | 0.69 W |
| mode 159 | 0.28 to 0.29 W (3 runs) | 0.35 to 0.36 W (6 runs) |

The difference is the DAC, its clock and the speaker amplifier (PH6): the sun4i-codec driver had no suspend callbacks,
so a running stream stayed on. Found with mode 512 (records registers while Linux is suspended, `snapread` prints them).
With the callbacks (`snd_soc_pm_ops`) and the menu running: s2idle 0.62 W (2 runs), mode 159 0.29 W (1 run), playback goes on
after each sleep. The audio PLL and the codec clock still stay on.

The MBUS reset in `dram_sleep()` also clears the NSI port priorities that U-Boot sets (0x03100000). Without them the
display underruns under GPU load (random lines in games): 359 and 375 underflows in 7 s, 0 with them (glmark2 texture,
`tools/tcon_underflow.c`). The firmware now sets them again; anything that resets the MBUS has to.

Wi-Fi came back after every sleep once the `driver_ready` race in xradio was fixed. Without that fix it stayed off once.
Compare dumps on the laptop: the BusyBox `diff` on the device prints the unified format, `grep '^[<>]'` finds nothing.

### vdd-sys off (mode 1024, so 1183 for everything)

**0.225 W**, menu running, charger off (stock 0.18 to 0.20 W). DCDC2 is off, with the PRCM isolation in the order of the
stock firmware. The AR100 saves the CCU and the registers of 27 blocks to SRAM (`blocks[]` in main.c) and writes them back
before core 0 starts, because most Linux drivers don't. No changes to TF-A or the kernel were needed. Blocks in reset are
left out. 13 runs, all came back with 128 MB unchanged. Needed on the way:

- PLL_COM (0x060) was missing in the PLL list: the display engine runs from it, no vblanks without it.
- `mctl_clk_init()` leaves the MBUS clock (0x540) at 24 MHz: 26 fps and underflows. Put back after it, with 0x804.
- glmark2 texture (7 s) after a fresh boot 59 and 67 fps, after a sleep 63 and 61; no underflows beyond 1 at the start.

What still differs when written back are status and data registers (THS data, FIFO status, PWM ready bits).

### Without a test program

TF-A (2.16, sunxi_suspend.c) contains the firmware built with -DPRODUCTION, copies it to SRAM A2 and starts it for each
system suspend. So `systemctl suspend` is deep sleep, 0.220 to 0.226 W. If the firmware doesn't answer, TF-A refuses, and
systemd goes on to s2idle (SuspendState=mem standby freeze; the refusal itself is not tested). Found on the way:

- The mailbox survives a restart, TF-A has to clear it at boot.
- The system counter stands still while asleep, so TF-A moves it forward by the time asleep. CNTFRQ_EL0 is still 0 at
  that point of the warm boot. The R_TIMER (0x07020010, on the 32768 Hz crystal) keeps running and measures the time;
  the RTC alone only has seconds, and with its alarm the clock gained 0.5 s per sleep. Now 0.4 ms in 10 sleeps.

Seen once: after a restart Linux hung at 4.6 s with "mv64xxx: I2C bus locked" and core 0 stalled. Cause unknown, 4 of 4
restarts after a full power-off were good.

Open: restoring the SoC registers after vdd-sys was off, Wi-Fi and panel supplies off in suspend (kernel), loading the
firmware at boot. (The older notes on this follow.)

Open: telling the AR100 when Linux really suspends (idle cores alone aren't enough: the display reads
the DRAM), loading this at boot, and vdd-cpu / vdd-sys / PLL supply off. The last one
loses all SoC registers, so it needs PSCI SYSTEM_SUSPEND in TF-A and drivers that restore their state.
