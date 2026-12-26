# How the stock firmware sleeps (2026-12-26)

Source: `monitor` (BL31 v1.0, AArch64, runs at 0x48000000) and `scp` (OpenRISC, 32-bit words stored little-endian)
from the boot package at 0xc00000 of the eMMC backup. Read with Ghidra 12.2 and `vendor_data/tfa_re/gs/scpfn.py`.
Facts only; do not copy vendor code into our tree or upstream. Static analysis, unless marked "live".

## Two mechanisms

1. **CPU idle** (PSCI CPU_SUSPEND, stock DT `cpu-sleep-0` 0x10000, `cluster-sleep-0` 0x1010000): done by BL31 and a
   hardware unit, without the SCP.
2. **System suspend** (PSCI SYSTEM_SUSPEND, `echo mem`): BL31 saves its state, sends message 0x22 to the SCP and does WFI.

## CPU idle hardware

The path depends on `0x03000024 & 7`: 0, 3, 4 use V1, others V2. This device: 0x306 (live) = revision 6 = V2
(the stock boot log says "cpuidle init version V2.0").

Init, both: `0x07000544` = `0x07000540` = 0x18, `0x07000500` = 0xaa160001, `0x09010014` = 2.
- V2: set bit 0 of `0x08100020`, bit 4 of `0x07000470 + 4*cpu`.
- V1: set bit 4 of `0x08100000`, `0x0700050c` = 0xf.

Enter: write the resume address to `0x08100040 + 8*cpu` (high word 0), disable the GIC CPU interface, then
- V2: set bit 8 (core) or bit 16 (core + cluster) of `0x07000470 + 4*cpu`;
- V1: `0x07000504` = BIT(cpu) (core) or BIT(16 + cpu) (cluster);
then WFI. After waking, BL31 sets up the GIC CPU interface again.

Live under our firmware: `0x07000470..7c` = 1, `0x07000500` = 0, `0x08100020` = 0, so the unit is off. Mainline TF-A only
uses the V1 registers, for switching a core off for good, and has no CPU_SUSPEND for native PSCI (empty idle state list).

## System suspend, in the SCP

Progress markers 0xf3f3xxxx go to an RTC register. Order:
1. read the DT node `standby_param`: vdd-cpu 0x1, vdd-sys 0x2, vcc-pll 0x80, osc24m-on 1
2. switch off the CPU cores and the cluster, set the wakeup interrupts
3. optional checksum of the DRAM
4. DRAM into self-refresh (controller 0x04820000: 0x30, 0x04, 0x1b0, 0x1bc, 0x0c), PLL_DDR and the DRAM clock off
5. bus clocks to a slow source, all PLLs off, power gates at `0x07010250/254/260`
6. regulators off: vdd-cpu, vdd-sys, vcc-pll
7. wait for a wakeup interrupt, then everything in reverse, with a complete DRAM init from saved parameters

Regulator bit numbers in `standby_param`: 0-3 = DCDC1-4, 4-7 = ALDO1-4, 8-11 = BLDO1-4, 12-15 = CLDO1-4, 16 = CPUSLDO.
So vdd-sys = **DCDC2** and vcc-pll = **ALDO4**. For vdd-cpu the SCP looks for the TCS4838 (0x41, register 3) and, if
it is there, switches that off instead of DCDC1. The 24 MHz crystal stays on. All other rails are left to the kernel.

## What this means for us

- CPU idle in TF-A: registers known, no SCP needed. Needs CPU_SUSPEND support + `idle-states` in the DT.
- Deep suspend: needs code for the OpenRISC core (DRAM self-refresh + re-init is the hard part), or the stock SCP binary.
- Not measured: how much either saves. Our s2idle: ~160 mA average.

## Update, same day: CPU idle works in our TF-A

`patches/tf-a/0003` and `patches/u-boot/0006` add it. "Live under our firmware" above describes the state before.

## Rails in standby, stock and ours (from the device trees, no measurements)

`regulator-state-mem` has no effect for us: we only have s2idle, and the regulator core has no state for it
(`regulator_get_suspend_state()` returns NULL). A driver, or a switchable supply, has to turn a rail off.

| Rail | Consumers in the stock DT | Stock | Ours |
|---|---|---|---|
| TCS4838 vdd-cpu, DCDC2, ALDO4 (PLL) | | off, by the SCP | on, needed without SCP code |
| BLDO3 3.3 V | none listed | off in suspend | always on |
| ALDO1 1.8 V, BLDO4 1.8 V | only camera sensors | not always-on | always on |
| CLDO1 1.8 V, CLDO4 3.3 V | panel; CLDO1 also SD 1.8 V and headphone supply | not always-on | always on, panel stays dark otherwise |
| BLDO1 3.3 V | Wi-Fi/BT | switched by the driver | switched by the driver, on in standby |
| ALDO2, ALDO3, BLDO2, DCDC1, DCDC3 | amplifier/I2C, Wi-Fi IO, -, system, DRAM | always on | always on |

Order for tests: ALDO1 + BLDO4 (this device has no camera), then BLDO3 only during standby. Switching off one of the
always-on rails has hung the board before (see the DT comment), so test one at a time, from a one-time boot. A rail
without a load saves next to nothing. Wi-Fi in standby and the DRAM are more likely to matter; measure Wi-Fi off first.

## Measured: CPU idle doesn't lower the standby drain

s2idle, unplugged, Wi-Fi on, one sleep without a wakeup each (`tests/battery/`):

| TF-A | Time | Battery | Per hour |
|---|---|---|---|
| without CPU idle | 7.20 h | 100 -> 77 % | 3.2 % |
| with CPU idle | 7.62 h | 83 -> 55 % | 3.7 % |

All four cores stayed off for the whole second sleep. The start levels differ and the gauge isn't linear, so the
difference may not be real, but there is no saving. The ~0.6 W go elsewhere.
