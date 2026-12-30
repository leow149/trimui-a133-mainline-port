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
