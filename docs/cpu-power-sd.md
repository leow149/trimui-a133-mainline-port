# CPU frequencies, supplies, thermal limits and SD card modes (2026-12-25)

## CPU

- The TrimUI Smart Pro has an **A133P**: the first 16 bits of the SID read `0x8000`, and the vendor kernel
  logs "using table: c0". The A133 stops at 1464 MHz, the A133P goes to 2 GHz in the vendor table.
- The CPU supply is a **TCS4838** at address 0x41 of the PMIC bus (register compatible with the SYR828,
  `fan53555` driver), not DCDC1 of the AXP717. Before patch `0103` it stayed at its default of 1 V.
- `0102` adds the A133P operating points up to **1.8 GHz**, `0156` adds a boost clock of **1992 MHz** at 1.25 V, the voltage
  the stock system uses for 2 GHz, but more than the 1.2 V recommended in the A133 datasheet. It is only allowed below 80 °C, ROCKNIX switches it with the slider.
- Gain over 1464 MHz: about 21 % in short runs, 8-11 % under long CPU + GPU load, where heat is the limit.

## Supplies

| Rail | Use | Voltage |
|---|---|---|
| TCS4838 | CPU | 0.9-1.18 V, by frequency |
| AXP717 DCDC1 | system | 0.94 V, fixed (`0108`, U-Boot `0004`) |
| AXP717 DCDC2 | GPU | 0.90 V, fixed |

These are the values of the stock firmware. The 1.0 V used before only cost heat (2-3 degrees).

A warm restart doesn't reset the TCS4838. `0106` therefore restarts through the PMIC, which cycles all rails.
When going back to a kernel without these patches, cut the power or restart from a kernel that has `0106`.

## Thermal limits

The datasheet recommends a junction temperature of up to 110 degrees (absolute maximum 125). The CPU
throttles at 90, 97 and 103 degrees, critical is 110 (`0104`).

## SD card

SDR104 at 150 MHz with 1.8 V signaling (`0105`-`0107`): read 22.9 -> 62.9 MB/s, write 18.4 -> 44.8 MB/s with
one test card. The card's supply can't be switched off, so it stays in 1.8 V mode over a SoC reset; this is
the other reason for the restart through the PMIC. Not tested: a watchdog reset in this mode, other cards.
