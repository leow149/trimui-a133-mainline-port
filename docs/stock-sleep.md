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
| BLDO3 3.3 V | none listed | off in the DT, but on (live, below) | always on |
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

## Traced live on the stock firmware (2026-12-27)

The progress markers all go through one small function. It was redirected, in the SCP's RAM only, to a recorder that
stores the marker and registers at every step. 38 steps for one `echo mem`, in this order (only what changes):

| Marker | State when it is reached |
|---|---|
| 0xf3f31000 to 0xf3f33002 | `0x07010000` = 0x3000002, `0x07010010` = 0, `0x07010250/254/260` = 0x10/2/1, `0x07000470` 0x11 -> 0x10 (CPU 0 off) |
| 0xf3f33003 | DRAM in self-refresh, `0x07010250` = 0x110 |
| 0xf3f33004 | `0x07010250` = 0x100, PLL_DDR 0x28004100, MBUS 0x1000002, `0x03001800` = 0x80000003, `0x0300180c` = 0 |
| 0xb003 to 0xb005 | cluster off: `0x07000440` 0x10000 -> 0, `0x07000470` = 0x12 |
| 0xf3f33006 | all PLLs off (CPU 0x0a003100, PERI0 0x3100); PSI/AHB/APB on the slow source (0x1000002, CPU 0x1000301); `0x07010000` = 0x2000002, `0x07010010` = 0x2000000 |
| 0xf3f33007 | `0x07010250/254/260` = 0x104/1/0 |
| 0xf3f33008 to 0xf3f36000 | supplies off, waiting for the wakeup |
| 0xf3f37002, 7003 | supplies on, `0x07010250/254/260` = 0x100/2/1 |
| 0xf3f37004 | PLLs and bus clocks back, `0x07010000` = 2, `0x07010010` = 0 |
| 0xb006 to 0xb00b | cluster on again |
| 0xf3f37006 | PLL_DDR, MBUS and the DRAM clock on, `0x07010250` = 0x110 |
| 0xf3f37007 to 0xf3f38000 | DRAM back, `0x07010250` = 0x10, CPU 0 released (`0x07000470` = 0x11) |

Supplies while asleep, read from the AXP717 right after the wakeup, before the SCP switches anything on:

- off: DCDC2 (vdd-sys), ALDO4 (PLL), BLDO1 (Wi-Fi/BT), CLDO1 and CLDO4 (panel), and ALDO1, BLDO4, DCDC4, CLDO2, which
  are off while awake as well. The TCS4838 (vdd-cpu) is the SCP's "vdd-cpu"; it was not read back.
- on: DCDC1, DCDC3 (DRAM), ALDO2, ALDO3, BLDO2, BLDO3, CLDO3, CPUSLDO.

USB input power, charger off, Wi-Fi on before: **200 and 201 mW** (two sleeps of 72 s). Ours in s2idle: 824-843 mW.
A later pair of 31 s sleeps: 179 mW with the charger off, 3460 mW with it on (battery at about 98 %).

### DRAM controller and PHY (same method, live)

Read only while the DRAM clock runs. Entering, in this order: `0x04820030` |= 0x21; wait for `0x04820004` & 7 == 3;
clear bit 4 of `0x07010250`; `0x04820320` = 0; `0x048201b0` |= 0x1f00, bit 0 cleared, |= 0x20; `0x04820320` = 1; wait for
`0x048201bc` bit 0 == 0; `0x0482000c` = 0; then PLL_DDR, `0x03001800`, `0x0300180c` and MBUS off.

All 364 words of `0x04820000-0x048205af` just before the clocks stop, compared with awake, differ only in:

| Register | Awake | Self-refresh |
|---|---|---|
| `0x04820004` (STAT) | 0x1 | 0x223 (`0x008` and `0x00c` read the same) |
| `0x04820030` (PWRCTL) | 0 | 0x21 |
| `0x048201b0` (DFIMISC) | 0 | 0x1f20 |
| `0x048201bc` (DFISTAT) | 1 | 0 |
| `0x04820308` | 0x36000000 | 0x37000000 |

Waking up: the controller loses its state with vdd-sys, so it's set up from scratch.

| Point | STAT | PWRCTL | DFISTAT | `0x07010250` | `0x04810008` | PHY `0x04830180` |
|---|---|---|---|---|---|---|
| controller configured | 0x223 | 0x20 | 0 | 0x100 | 0x2000200 | not read |
| PHY configured | 0x223 | 0x20 | 0 | 0x100 | 0x3000000 | 0x12 |
| self-refresh left, before the training | 0x1 | 0 | 1 | 0x110 | 0x3000000 | 0x16 |
| training done | 0x1 | 0 | 1 | 0x110 | 0x3000000 | 0x16 |

So the DRAM stays in software self-refresh (bit 5) during the setup; the pad hold (`0x07010250` bit 4) is released after
the PHY is ready, and only then bit 5 is cleared. Afterwards all 364 controller words are the same as before the sleep.
