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
