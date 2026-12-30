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
