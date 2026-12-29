/*
 * AR100 test: while Linux sits in s2idle, put the DRAM into self-refresh, stop its clocks and PLL, wait, and bring
 * it back with a full controller and PHY setup (the U-Boot driver, included below) without losing its contents.
 *
 * With -DPRODUCTION it is the version that TF-A loads: no checksums, no console output, waits for a wakeup without limit.
 *
 * Parameters (written by run.c): 0x12000 mode (see below), 0x12004 hold in ticks, 0x12008 result. Log from 0x12100.
 */
#include "dram_sun50i_a133.c"

#define PARAM	((volatile u32 *)0x12000)
#define LOG	((volatile u32 *)0x12100)
#define REGS	((volatile u32 *)0x12800)	/* controller registers before */
#define TPUS	24
enum { MODE_WATCH, MODE_DRAM = 1, MODE_WAKE = 2, MODE_PLL = 4, MODE_ALDO4 = 8, MODE_VCPU = 16, MODE_WDOG_TEST = 32, MODE_CLK_TEST = 64, MODE_SYS = 128, MODE_PROBE = 256, MODE_SNAP = 512, MODE_VSYS = 1024 };	/* bits; WAKE: until an interrupt, not HOLD */

static u32 now(void) { u32 t; __asm__ volatile("l.mfspr %0, r0, 0x5001" : "=r"(t)); return t; }
void udelay(unsigned long us) { u32 t = now(); while (now() - t < us * TPUS) ; }

static unsigned int pos;
static void log_(u32 tag, u32 val)
{
	if (pos < 0x700 / 4) { LOG[pos++] = tag; LOG[pos++] = now(); LOG[pos++] = val; }
	writel(tag, 0x07000110);	/* these two survive a watchdog reset */
	writel(val, 0x07000114);
}

void *memcpy(void *d, const void *s, size_t n) { char *a = d; const char *b = s; while (n--) *a++ = *b++; return d; }
static void restart(u32 why);
void abort(void) { restart(0xab); while (1) ; }

static u32 timeouts;
void mctl_await_completion(u32 *reg, u32 mask, u32 val)
{
	u32 t = now();
	while ((readl(reg) & mask) != val)
		if (now() - t > 20000 * TPUS) { timeouts++; writel((u32)reg, 0x07000118); log_(0xbad00000 | ((u32)reg & 0xffff), readl(reg)); return; }
}

#define CTL ((struct sunxi_mctl_ctl_reg *)SUNXI_DRAM_CTL0_BASE)
static bool dram_sleep(void)
{
	void *const ccm = (void *)SUNXI_CCM_BASE;

	setbits_le32(&CTL->pwrctl, BIT(5) | BIT(0));
	mctl_await_completion(&CTL->statr, 7, 3);
	if ((readl(&CTL->statr) & 7) != 3) {	/* still in use: nothing is lost yet, so go back */
		writel(REGS[0x30 / 4], &CTL->pwrctl);
		log_(0xdead0003, readl(&CTL->statr));
		return false;
	}
	udelay(1);
	clrbits_le32((void *)(SUNXI_PRCM_BASE + CCU_PRCM_SYS_PWROFF_GATING), BIT(4));	/* hold the pads */
	writel(0, &CTL->swctl);
	clrsetbits_le32(&CTL->dfimisc, BIT(0), 0x1f00);
	setbits_le32(&CTL->dfimisc, BIT(5));
	writel(1, &CTL->swctl);
	mctl_await_completion(&CTL->dfistat, 1, 0);
	udelay(10);
	log_(0x20, readl(&CTL->statr));
	clrbits_le32(ccm + CCU_H6_PLL5_CFG, CCM_PLL_CTRL_EN);
	clrbits_le32(ccm + CCU_H6_DRAM_CLK_CFG, DRAM_MOD_RESET);
	clrbits_le32(ccm + CCU_H6_DRAM_GATE_RESET, BIT(GATE_SHIFT));
	clrbits_le32(ccm + CCU_H6_DRAM_GATE_RESET, BIT(RESET_SHIFT));
	clrbits_le32(ccm + CCU_H6_MBUS_CFG, MBUS_ENABLE);
	clrbits_le32(ccm + CCU_H6_MBUS_CFG, MBUS_RESET);
	return true;
}

/* Linux stops its watchdog while suspended, so arm it here. n: 0x8 = 10 s, 0xb = 16 s. Linux takes over on resume. */
static void wdog(u32 n)
{
#ifdef PRODUCTION
	return;		/* Linux stopped it, and starts it again */
#endif
	writel(1, 0x030090b4);
	writel(n << 4 | 1, 0x030090b8);
	writel(0xa57 << 1 | 1, 0x030090b0);
}

/* The Linux console UART. Its clock may be gated while suspended. */
static void putch(char c) { u32 t = now(); while (!(readl(0x05000014) & BIT(5)) && now() - t < 2000 * TPUS) ; writel(c, 0x05000000); }
static void puthex(u32 v) { for (int i = 28; i >= 0; i -= 4) putch("0123456789abcdef"[v >> i & 15]); putch(' '); }
static void dump_log(void)
{
	setbits_le32(0x0300190c, BIT(16)); setbits_le32(0x0300190c, BIT(0));
	putch('\n');
	for (unsigned int i = 0; i < pos; i += 3) { putch('S'); puthex(LOG[i]); puthex(LOG[i + 1]); puthex(LOG[i + 2]); putch('\r'); putch('\n'); }
}

/* checksums of 64 KB every 32 MB, directly after each other they must not change while all cores are off */
static u32 sums[32];
static u32 dram_sum(unsigned int n) { u32 s = 0, *p = (u32 *)(0x40000000 + n * 0x2000000); for (u32 i = 0; i < 0x4000; i++) s = (s << 1 | s >> 31) + readl(&p[i]); return s; }

/*
 * Wakeup: no core may run while the DRAM is off, so the GIC distributor is turned off for that time. It doesn't show
 * anything as pending then (tried), so look at the sources: the RTC alarm and the NMI pin (PMIC: power button, USB).
 */
#define GICD 0x03021000
static u32 gicd_ctlr;
static u32 wake_pending(void)
{
	return (readl(0x07000030) & readl(0x0700002c) & 1) | (readl(0x07010328) & readl(0x07010324) & 1) << 1;
}

/*
 * R_I2C to the AXP717, polled. The registers that Linux uses are put back. Returns 0 or the state where it failed.
 */
#define TWI SUNXI_R_TWI
#define SUNXI_R_TWI 0x07081400
#define TWI_CNTR (TWI + 0x0c)
#define TWI_STAT (TWI + 0x10)
static u32 twi_step(u32 cntr, u32 want)
{
	u32 t = now(), st;

	writel(cntr | BIT(6) | BIT(3), TWI_CNTR);
	while (!(readl(TWI_CNTR) & BIT(3)))
		if (now() - t > 5000 * TPUS)
			return 0xff;
	st = readl(TWI_STAT);
	return st == want ? 0 : st | 0x100;
}
static u32 twi_byte(u32 v, u32 want) { writel(v, TWI + 8); return twi_step(0, want); }
static u32 slave = 0x34;
static u32 axp(bool wr, u32 reg, u32 *val)
{
	u32 r, t;

	if ((r = twi_step(BIT(5), 0x08))) goto out;
	if ((r = twi_byte(slave << 1, 0x18))) goto out;
	if ((r = twi_byte(reg, 0x28))) goto out;
	if (wr) {
		r = twi_byte(*val, 0x28);
	} else {
		if ((r = twi_step(BIT(5), 0x10))) goto out;
		if ((r = twi_byte(slave << 1 | 1, 0x40))) goto out;
		if ((r = twi_step(0, 0x58))) goto out;
		*val = readl(TWI + 8);
	}
out:
	writel(BIT(6) | BIT(4) | BIT(3), TWI_CNTR);
	for (t = now(); readl(TWI_CNTR) & BIT(4) && now() - t < 1000 * TPUS; ) ;
	return r;
}
/* Linux may have stopped the clock of the I2C controller and put it into reset (runtime PM). */
#define R_TWI_BGR 0x0701019c
static u32 twi_save[3];
static void twi_begin(void)
{
	twi_save[0] = readl(R_TWI_BGR);
	writel(twi_save[0] | BIT(0) | BIT(16), R_TWI_BGR);
	udelay(10);
	twi_save[1] = readl(TWI_CNTR);
	twi_save[2] = readl(TWI + 0x14);
	writel(1, TWI + 0x18);
	udelay(10);
	writel(5 << 3 | 1, TWI + 0x14);		/* 24 MHz / 2 / 6 / 10 = 200 kHz */
	writel(BIT(6), TWI_CNTR);
	udelay(10);
}
static void twi_end(void)
{
	writel(twi_save[2], TWI + 0x14);
	writel(twi_save[1] & ~(BIT(3) | BIT(4) | BIT(5)), TWI_CNTR);
	writel(twi_save[0], R_TWI_BGR);
}

/* Change bits of an AXP717 register, read back. */
static u32 axp_mod(u32 reg, u32 clr, u32 set)
{
	u32 v = 0, r = axp(false, reg, &v), w;

	if (r) { log_(0xbadc0000 | reg, r); return r; }
	w = (v & ~clr) | set;
	r = axp(true, reg, &w);
	if (!r) r = axp(false, reg, &v);
	log_(0x60000000 | reg << 8 | (v & 0xff), r);
	return r || v != w;
}

/*
 * vdd-cpu is a TCS4838 at 0x41: bit 7 of the two voltage registers is the enable bit. Which one is active depends on a
 * pin, so use both. Only when the cluster is off.
 */
static bool vcpu_off;
static u32 vcpu_sel[2];
static void vcpu_down(void)
{
	twi_begin();
	slave = 0x41;
	if (axp(false, 0, &vcpu_sel[0]) || axp(false, 1, &vcpu_sel[1]) || !(vcpu_sel[0] & BIT(7))) {
		log_(0xbad80000, vcpu_sel[0]);
	} else {
		vcpu_off = true;
		axp_mod(1, BIT(7), 0);
		axp_mod(0, BIT(7), 0);
	}
	slave = 0x34;
	twi_end();
}
static void vcpu_up(void)
{
	u32 i, bad = 1;

	if (!vcpu_off)
		return;
	twi_begin();
	slave = 0x41;
	for (i = 0; i < 20 && bad; i++) {
		bad = axp_mod(0, 0, vcpu_sel[0] & BIT(7)) | axp_mod(1, 0, vcpu_sel[1] & BIT(7));
		if (bad)
			udelay(1000);
	}
	slave = 0x34;
	twi_end();
	udelay(3000);
	log_(0x93, i);
	if (bad)
		restart(0x93);
}

/* Watchdog in the always-on part; the other one loses its clock and power. Writes need the key in the upper half. */
static void r_wdog(u32 n)
{
	writel(0x16aa0001, 0x07020414);
	writel(0x16aa0000 | (n ? n << 4 | 1 : 0), 0x07020418);
	writel(0xa57 << 1 | 1, 0x07020410);
}

/*
 * Something didn't come back, or the DRAM contents can't be trusted: Linux must not continue and write them to the SD
 * card. Let the PMIC turn everything off and on. The watchdog only resets the SoC and leaves the supplies as they are.
 */
static void restart(u32 why)
{
	u32 t = now();

	log_(0xdeadf000 | why, timeouts);
	r_wdog(0xb);
	slave = 0x34;
	twi_begin();
	while (now() - t < 2000000u * TPUS) {
		axp_mod(0x27, 0, BIT(1));
		udelay(10000);
	}
	r_wdog(1);
	while (1) ;
}

/*
 * The AR100 and its I2C on the 24 MHz crystal (0) or the internal oscillator (2), 13 MHz measured. Linux leaves that one
 * off, and switching to a clock that doesn't run hangs the AR100.
 */
#define DCXO_CTRL 0x07000160
#define RC16M_EN BIT(0)
static void ar100_clk(u32 src)
{
	if (src == 2) {
		setbits_le32(DCXO_CTRL, RC16M_EN);
		udelay(500);
	}
	clrsetbits_le32(SUNXI_PRCM_BASE + 0x10, 7 << 24, src << 24);
	clrsetbits_le32(SUNXI_PRCM_BASE, 7 << 24, src << 24);
	udelay(10);
	if (!src)
		clrbits_le32(DCXO_CTRL, RC16M_EN);
}

/*
 * ALDO4 supplies the PLLs, and without it the 24 MHz clock seems to be gone too (the AR100 stopped). So the AR100 runs
 * from the internal oscillator, and nothing outside the always-on part may be accessed until ALDO4 is back. Only switch it off when the PMIC answers, and when it reads as on. */
#define AXP_LDO_EN 0x90
static bool aldo4_off;
static void aldo4_down(void)
{
	u32 v = 0;

	twi_begin();
	if (axp(false, AXP_LDO_EN, &v) || !(v & BIT(3)) || axp_mod(AXP_LDO_EN, 0, 0)) {
		log_(0xbad90000, v);
		return;
	}
	writel(0, 0x030090b8);		/* the normal watchdog */
	ar100_clk(2);
	{	/* what Linux left on: DCDCs, LDOs */
		u32 d = 0, l = 0, c = 0;

		axp(false, 0x80, &d); axp(false, AXP_LDO_EN, &l); axp(false, 0x91, &c);
		log_(0x92, d << 16 | l << 8 | c);
	}
	aldo4_off = true;		/* also when only the answer got lost */
	log_(0x90, axp_mod(AXP_LDO_EN, BIT(3), 0));
}
static void aldo4_up(void)
{
	u32 i;

	for (i = 0; i < 20 && axp_mod(AXP_LDO_EN, 0, BIT(3)); i++)
		udelay(1000);
	log_(0x91, i);
	if (i == 20)
		restart(0x91);
	udelay(5000);
	ar100_clk(0);
	log_(0x92, 0);
	wdog(0x8);
	twi_end();
}

/* All PLLs but PLL_DDR, and the bus clocks, which run from the 24 MHz crystal meanwhile. */
static const u16 plls[] = { 0x000, 0x020, 0x028, 0x030, 0x040, 0x048, 0x050, 0x058, 0x060, 0x068, 0x078 };
static const u16 buses[] = { 0x500, 0x510, 0x51c, 0x520, 0x524 };
static u32 pll_save[ARRAY_SIZE(plls)], bus_save[ARRAY_SIZE(buses)];
static void plls_off(void)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(buses); i++) {
		bus_save[i] = readl(SUNXI_CCM_BASE + buses[i]);
		clrbits_le32(SUNXI_CCM_BASE + buses[i], 7 << 24);
	}
	udelay(20);
	for (i = 0; i < ARRAY_SIZE(plls); i++) {
		pll_save[i] = readl(SUNXI_CCM_BASE + plls[i]);
		log_(0x70000000 | plls[i], pll_save[i]);
		clrbits_le32(SUNXI_CCM_BASE + plls[i], BIT(31));
	}
	for (i = 0; i < ARRAY_SIZE(buses); i++)
		log_(0x71000000 | buses[i], bus_save[i]);
}
static void plls_on(void)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(plls); i++) {
		writel(pll_save[i], SUNXI_CCM_BASE + plls[i]);
		if (pll_save[i] & BIT(31))
			mctl_await_completion((u32 *)(SUNXI_CCM_BASE + plls[i]), BIT(28), BIT(28));
	}
	udelay(100);
	for (i = 0; i < ARRAY_SIZE(buses); i++)
		writel(bus_save[i], SUNXI_CCM_BASE + buses[i]);
	udelay(5);
}

/*
 * MODE_SYS: full system suspend with our TF-A (branch a133-2.16-suspend). BL31 flushes the caches, writes the command to
 * the mailbox and waits in WFI. Core 0 starts again from reset, at the entry point that BL31 left in the mailbox.
 */
#define MBOX ((volatile u32 *)0x12e00)
#define CPUCFG 0x09010000
#define R_CPUCFG 0x07000400
#define CORE_REG(n) (CPUCFG + 0x60 + 4 * (n))
#define CORE_PWR(n) (R_CPUCFG + 0x70 + 4 * (n))
static void cluster_off(void)
{
	u32 i, t = now();

	setbits_le32(CPUCFG + 0x14, BIT(0));		/* no more snoops, then the L2 cache goes idle */
	while (!(readl(CPUCFG + 0x80) & BIT(0)) && now() - t < 20000 * TPUS)
		;
	log_(0xa0, readl(CPUCFG + 0x80));
	for (i = 0; i < 4; i++)
		clrbits_le32(CORE_REG(i), BIT(8) | 7);	/* debug, resets */
	writel(0, CPUCFG);
	writel(0, R_CPUCFG + 0x40);
	for (i = 0; i < 4; i++)
		clrbits_le32(CORE_PWR(i), BIT(0));
	writel(0, R_CPUCFG + 0xa0);
	udelay(1000);
	setbits_le32(CORE_PWR(0), BIT(1));		/* output clamp */
	writel(0xff, R_CPUCFG + 0x50);			/* power switch */
	log_(0xa1, 0);
}
static void cluster_on(u32 entry)
{
	static const u8 steps[] = { 0xfe, 0xf8, 0xe0, 0x80, 0x00 };
	u32 i;

	for (i = 0; i < ARRAY_SIZE(steps); i++) {
		writel(steps[i], R_CPUCFG + 0x50);
		udelay(20);
	}
	clrbits_le32(CORE_PWR(0), BIT(1));
	writel(1, R_CPUCFG + 0xa0);
	writel(BIT(16), R_CPUCFG + 0x40);
	udelay(10);
	writel(0, CPUCFG);
	clrbits_le32(CPUCFG + 0x10, BIT(4));		/* clear the caches on reset */
	for (i = 0; i < 4; i++)
		clrbits_le32(CORE_REG(i), BIT(4) | 7);
	clrbits_le32(CPUCFG + 0x14, BIT(0));
	udelay(10);
	writel(0x13000100, CPUCFG);
	for (i = 0; i < 4; i++)
		setbits_le32(CORE_REG(i), 0x106);
	writel(entry, 0x08100040);
	writel(0, 0x08100044);
	setbits_le32(0x08100020, BIT(0));		/* AArch64 */
	log_(0xa2, readl(0x08100040));
}
static void core0_go(void)
{
	log_(0xa3, 0);
	setbits_le32(CORE_PWR(0), BIT(0));
	udelay(10);
	setbits_le32(CORE_REG(0), BIT(0));
}

static u32 cpus(void) { return readl(0x09010080); }

/* registers while Linux is suspended, to compare: {address, value} is read out with snapread.c. SRAM 0xc000 to 0x11fff */
static void snap(void)
{
	static const struct { u32 a, n; } r[] = { { 0x03000000, 0x200 }, { 0x03001000, 0xd00 }, { 0x0300a000, 0x100 },
		{ 0x0300b000, 0x400 }, { 0x07010000, 0x400 }, { 0x07022000, 0x200 }, { 0x04020000, 0x100 }, { 0x04021000, 0x100 },
		{ 0x04022000, 0x100 }, { 0x05000400, 0x20 }, { 0x05096000, 0x340 }, { 0x05100400, 0x40 }, { 0x05101800, 0x20 },
		{ 0x05200800, 0x20 }, { 0x06504000, 0x100 }, { 0x06505000, 0x120 }, { 0x06511000, 0x200 }, { 0, 0 } };
	volatile u32 *o = (volatile u32 *)0xc000;
	unsigned int i, j;

	for (i = 0; r[i].n; i++)
		for (j = 0; j < r[i].n; j += 4) {
			*o++ = readl(r[i].a + j);
			writel(r[i].a + j, 0x07000118);		/* where it stopped, if it does */
		}
	*o = 0x51a951a9;
}

/*
 * MODE_VSYS: also turn off DCDC2, vdd-sys. Everything outside of the always-on part (RTC, PRCM, R_ devices, SRAM A2)
 * loses its registers then, and most Linux drivers don't restore them. So save them here, and write them back before
 * core 0 starts. Blocks that are in reset are left out, their drivers set them up on resume. The DRAM controller, the
 * NSI and the CPU cluster are set up from scratch.
 */
static const struct { u32 addr; u16 size, bgr; } blocks[] = {
	{ 0x03000000, 0x200, 0 },	/* SYS_CFG */
	{ 0x0300b000, 0x400, 0 },	/* PIO */
	{ 0x03009000, 0x0c0, 0 },	/* timers, watchdog */
	{ 0x03002000, 0x030, 0x70c },	/* DMA, common part */
	{ 0x030f0000, 0x0a0, 0x7bc },	/* IOMMU */
	{ 0x0300a000, 0x200, 0x7ac },	/* PWM */
	{ 0x05070400, 0x100, 0x9fc },	/* THS */
	{ 0x05070800, 0x010, 0xa9c },	/* LRADC */
	{ 0x05096000, 0x340, 0xa5c },	/* codec */
	{ 0x06000000, 0x040, 0x60c },	/* DE clocks */
	{ 0x06100000, 0x010, 0x60c },	/* mixer: global, blender, layers */
	{ 0x06101000, 0x100, 0x60c },
	{ 0x06102000, 0x100, 0x60c },
	{ 0x06103000, 0x090, 0x60c },
	{ 0x06104000, 0x090, 0x60c },
	{ 0x06510000, 0x040, 0xabc },	/* DPSS_TOP */
	{ 0x06504000, 0x200, 0xb4c },	/* DSI, D-PHY */
	{ 0x06505000, 0x120, 0xb4c },
	{ 0x06511000, 0x200, 0xb7c },	/* TCON */
	{ 0x05100400, 0x040, 0xa8c },	/* USB PHYs */
	{ 0x05101800, 0x020, 0xa8c },
	{ 0x05200800, 0x020, 0xa8c },
	{ 0x03021004, 0x004, 0 },	/* GIC distributor, without the enable register */
	{ 0x03021080, 0x020, 0 }, { 0x03021100, 0x020, 0 }, { 0x03021400, 0x100, 0 }, { 0x03021800, 0x100, 0 },
	{ 0x03021c00, 0x040, 0 },
};
#define SYS_SAVE	((volatile u32 *)0xc000)	/* up to 0x11fff */
#define SYS_SAVE_END	((volatile u32 *)0x12000)
static bool vsys_saved, vsys_is_off;
static u32 ccu_save[0xd00 / 4], blocks_used;

static bool ccu_later(u32 off)	/* PLLs, bus clocks, and what the DRAM setup does */
{
	unsigned int i;

	if (off < 0x100 || (off >= 0x800 && off <= 0x80c) || off == 0x540)
		return true;
	for (i = 0; i < ARRAY_SIZE(buses); i++)
		if (off == buses[i])
			return true;
	return false;
}
/* while the PLLs are still on */
static void sys_save(void)
{
	volatile u32 *o = SYS_SAVE;
	unsigned int i, j;

	for (i = 0; i < ARRAY_SIZE(ccu_save); i++)
		ccu_save[i] = readl(SUNXI_CCM_BASE + 4 * i);
	for (i = 0; i < ARRAY_SIZE(blocks); i++) {
		u32 bgr = blocks[i].bgr;

		/* the IOMMU has no reset bit */
		if (bgr && !(ccu_save[bgr / 4] & (bgr == 0x7bc ? 1 : 0xffff0000)))
			continue;
		if (o + blocks[i].size / 4 > SYS_SAVE_END) {
			log_(0xbad50000 | i, (u32)o);
			return;
		}
		if (bgr)	/* gates on, to be able to read it */
			writel(ccu_save[bgr / 4] | ccu_save[bgr / 4] >> 16, SUNXI_CCM_BASE + bgr);
		udelay(2);
		writel(blocks[i].addr, 0x07000118);
		for (j = 0; j < blocks[i].size; j += 4)
			*o++ = readl(blocks[i].addr + j);
		if (bgr)
			writel(ccu_save[bgr / 4], SUNXI_CCM_BASE + bgr);
		blocks_used |= BIT(i);
	}
	vsys_saved = true;
	log_(0xb0, (u32)o); log_(0xb1, blocks_used);
}
/* needs plls_on() first */
static void sys_restore(void)
{
	volatile u32 *o = SYS_SAVE;
	unsigned int i, j, n = 0;

	for (i = 0; i < ARRAY_SIZE(blocks); i++) {
		u32 bgr = blocks[i].bgr;

		if (!(blocks_used & BIT(i)))
			continue;
		if (bgr)
			writel(ccu_save[bgr / 4] | ccu_save[bgr / 4] >> 16, SUNXI_CCM_BASE + bgr);
		udelay(5);
		writel(blocks[i].addr, 0x07000118);
		for (j = 0; j < blocks[i].size; j += 4)
			writel(o[j / 4], blocks[i].addr + j);
		for (j = 0; j < blocks[i].size; j += 4)
			if (readl(blocks[i].addr + j) != o[j / 4] && n++ < 40) {
				log_(0xc1000000 | ((blocks[i].addr + j) & 0xffffff), o[j / 4]);
				log_(0xc2000000 | ((blocks[i].addr + j) & 0xffffff), readl(blocks[i].addr + j));
			}
		o += blocks[i].size / 4;
		if (bgr)
			writel(ccu_save[bgr / 4], SUNXI_CCM_BASE + bgr);
	}
	log_(0xb4, n);
}
static void ccu_restore(void)
{
	unsigned int i;

	for (i = 0x100 / 4; i < ARRAY_SIZE(ccu_save); i++)
		if (!ccu_later(4 * i))
			writel(ccu_save[i], SUNXI_CCM_BASE + 4 * i);
}
static void vsys_down(void)
{
	clrbits_le32(SUNXI_PRCM_BASE + 0x260, BIT(0));
	clrsetbits_le32(SUNXI_PRCM_BASE + 0x254, BIT(1), BIT(0));
	setbits_le32(SUNXI_PRCM_BASE + 0x250, BIT(2));
	vsys_is_off = true;		/* it's disconnected already, so vsys_up() is needed in any case */
	log_(0xb2, axp_mod(0x80, BIT(1), 0));
}
static void vsys_up(void)
{
	unsigned int i;

	for (i = 0; i < 20 && axp_mod(0x80, 0, BIT(1)); i++)
		udelay(1000);
	log_(0xb3, i);
	if (i == 20)
		restart(0xb3);
	udelay(5000);
}
static void vsys_connect(void)
{
	setbits_le32(SUNXI_PRCM_BASE + 0x260, BIT(0));
	clrsetbits_le32(SUNXI_PRCM_BASE + 0x254, BIT(0), BIT(1));
	clrbits_le32(SUNXI_PRCM_BASE + 0x250, BIT(2));
	udelay(100);
	ccu_restore();
	log_(0xb5, 0);
}
static void uart_init(void)
{
	setbits_le32(0x0300190c, BIT(16)); setbits_le32(0x0300190c, BIT(0));
	udelay(10);
	writel(0x83, 0x0500000c); writel(13, 0x05000000); writel(0, 0x05000004); writel(3, 0x0500000c); writel(7, 0x05000008);
}

int main(void)
{
	struct dram_config cfg = { .cols = 10, .rows = 15, .banks = 3, .bankgrps = 0, .ranks = 0, .bus_full_width = true };
	static const u32 watch[] = { 0x08100080, 0x07000440, 0x07000444, 0x07000450, 0x07000454, 0x07000458, 0x0700045c,
		0x07000470, 0x07000480, 0x09010080, 0x07010250, 0x07010000, 0x07010244, 0x07010254, 0x07010260, 0x03001010, 0x03001540 };
	u32 t0 = now(), last = 0, i, bad = 0, *r = (u32 *)SUNXI_DRAM_CTL0_BASE;

	for (i = 0; i < ARRAY_SIZE(watch); i++) log_(watch[i], readl(watch[i]));
	if (PARAM[0] == MODE_WDOG_TEST) {
		log_(0x7d020400, readl(0x07020400)); log_(0x7d020414, readl(0x07020414)); log_(0x7d020418, readl(0x07020418));
		r_wdog(4);
		return 0;
	}
	if (PARAM[0] == MODE_CLK_TEST) {	/* ticks per RTC second at each clock, Linux keeps running */
		static const struct { u32 reg, val; } step[] = {
			{ 0, 0 }, { 0x10, 2 << 24 }, { 0x00, 2 << 24 | 2 }, { 0x00, 2 << 24 }, { 0x00, 0 }, { 0x10, 0 } };
		r_wdog(0xb);
		setbits_le32(DCXO_CTRL, RC16M_EN);
		udelay(500);
		log_(0x7d000160, readl(0x07000160)); log_(0x7d000000, readl(0x07000000));
		for (i = 0; i < ARRAY_SIZE(step); i++) {
			u32 s, t;
			log_(0xc0000000 | i, 0);
			if (i) writel(step[i].val, SUNXI_PRCM_BASE + step[i].reg);
			log_(0xc1000000 | i, readl(SUNXI_PRCM_BASE + step[i].reg));
			for (s = readl(0x07000014); s == readl(0x07000014); ) ;
			for (t = now(), s = readl(0x07000014); s == readl(0x07000014); ) ;
			log_(0xc2000000 | i, now() - t);
		}
		clrbits_le32(DCXO_CTRL, RC16M_EN);
		r_wdog(0);
		PARAM[2] = 0x600d600d;
		return 0;
	}
	if (PARAM[0] == MODE_WATCH) {
		/* per 250 ms: bits that were always set, bits that were ever set, number of changes */
		for (i = 0; i < 56; i++) {
			u32 all = ~0, any = 0, n = 0, c;
			for (t0 = now(); now() - t0 < 250000u * TPUS; last = c) { c = cpus(); all &= c; any |= c; n += c != last; }
			log_(all, any); LOG[pos - 2] = n;
		}
		for (i = 0; i < ARRAY_SIZE(watch); i++) log_(watch[i], readl(watch[i]));
		PARAM[2] = 0x600d600d;
		return 0;
	}
	if (PARAM[0] & MODE_SYS) {
		MBOX[1] = 0;
		MBOX[3] = 0;
		MBOX[0] = 0x5c9a11fe;
		r_wdog(0xb);	/* stays on until run2 is running again */
		while (MBOX[1] != 0x5c9a50ff || !(readl(CPUCFG + 0x80) & BIT(16)))
			if (now() - t0 > 20000000u * TPUS) { MBOX[0] = 0; log_(0xdead0002, cpus()); r_wdog(0); return 0; }
			else
				writel(0xa57 << 1 | 1, 0x07020410);
		MBOX[0] = 0;
		udelay(1000);
		log_(4, MBOX[2]);
	} else	/* all cores in WFI or off for a whole second */
	for (last = now(); now() - last < 1000000u * TPUS; )
		if (cpus() != 0xf0000) {	/* all four off */
			last = now();
			if (now() - t0 > 14000000u * TPUS) { log_(0xdead, cpus()); return 0; }
		}
	log_(2, cpus());
	for (i = 0; i < 0x5b0 / 4; i++) REGS[i] = readl(&r[i]);
#ifndef PRODUCTION
	for (i = 0; i < 32; i++) sums[i] = dram_sum(i);
	for (i = 0; i < 32; i++) if (sums[i] != dram_sum(i)) log_(0x5a000000 | i, sums[i]);
#endif
	log_(3, 0);
	wdog(0x8);
	gicd_ctlr = readl(GICD);
	writel(0, GICD);
	udelay(1000);
	if (PARAM[0] & MODE_SYS) {
		cluster_off();
		if (PARAM[0] & MODE_VCPU)
			vcpu_down();
	} else if (cpus() != 0xf0000 || wake_pending()) {
		writel(gicd_ctlr, GICD);
		log_(0xdead0001, wake_pending());
		return 0;
	}
	if (PARAM[0] & MODE_SNAP)
		snap();
	if (PARAM[0] & MODE_VSYS)
		sys_save();
	writel(0, 0x07000118);
	if ((PARAM[0] & MODE_DRAM) && !dram_sleep()) {
		if (!(PARAM[0] & MODE_SYS)) {
			writel(gicd_ctlr, GICD);
			return 0;
		}
		vcpu_up();
		cluster_on(MBOX[2]);
		goto out;
	}
	timeouts = 0;		/* it is in self-refresh, from here on they count */
	log_(0x30, readl(0x03001010));
	if (PARAM[0] & MODE_PLL)
		plls_off();
	r_wdog(0xb);
	if ((PARAM[0] & (MODE_ALDO4 | MODE_PLL)) == (MODE_ALDO4 | MODE_PLL))
		aldo4_down();
	if (vsys_saved && aldo4_off)
		vsys_down();
	log_(0x31, gicd_ctlr);
	if (PARAM[0] & MODE_PROBE) {
		/*
		 * One way: turn off supplies one after the other and measure outside, HOLD each. The same ones are off on the
		 * stock system. Then everything on again and a watchdog reset.
		 */
		static const struct { u8 reg, off; } rail[] = {
			{ 0x80, BIT(1) },			/* DCDC2, vdd-sys */
			{ 0x90, BIT(4) },			/* BLDO1, Wi-Fi */
			{ 0x91, BIT(0) | BIT(3) },		/* CLDO1, CLDO4: panel */
			{ 0x90, BIT(0) | BIT(7) },		/* ALDO1, BLDO4 */
			{ 0x91, BIT(1) },			/* CLDO2 */
			{ 0x80, BIT(3) } };			/* DCDC4 */
		u32 was[3] = { 0, 0, 0 }, t;

		axp(false, 0x80, &was[0]); axp(false, 0x90, &was[1]); axp(false, 0x91, &was[2]);
		clrbits_le32(SUNXI_PRCM_BASE + 0x260, BIT(0));
		clrsetbits_le32(SUNXI_PRCM_BASE + 0x254, BIT(1), BIT(0));
		setbits_le32(SUNXI_PRCM_BASE + 0x250, BIT(2));
		for (i = 0; i < ARRAY_SIZE(rail); i++) {
			axp_mod(rail[i].reg, rail[i].off, 0);
			for (t = now(); now() - t < PARAM[1]; udelay(1000))
				writel(0xa57 << 1 | 1, 0x07020410);
		}
		axp_mod(0x80, 0, was[0]); axp_mod(0x90, 0, was[1]); axp_mod(0x91, 0, was[2]);
		log_(0x7777, was[0] << 16 | was[1] << 8 | was[2]);
		r_wdog(1);
		for (;;) ;
	}
	if (PARAM[0] & MODE_WAKE) {
		u32 w, t = now();	/* HOLD is the limit here */
		while (!(w = wake_pending()) && (!PARAM[1] || now() - t < PARAM[1])) { udelay(1000); if (!aldo4_off) wdog(0x8); writel(0xa57 << 1 | 1, 0x07020410); }
		log_(0x3f, w);
	} else
		udelay(PARAM[1] / TPUS);
	if ((PARAM[0] & (MODE_ALDO4 | MODE_PLL)) == (MODE_ALDO4 | MODE_PLL))
	{
		if (vsys_is_off)
			vsys_up();
		aldo4_up();
		if (vsys_is_off)
			vsys_connect();
	}
	log_(0x40, 0);
	if (PARAM[0] & MODE_PLL)
		plls_on();
	if (vsys_is_off) {
		sys_restore();
#ifndef PRODUCTION
		uart_init();
#endif
	}
	if (PARAM[0] & MODE_SYS) {
		vcpu_up();
		cluster_on(MBOX[2]);
	}
	if (PARAM[0] & MODE_DRAM) {
	mctl_clk_init(para.clk);
	if (vsys_is_off) {	/* mctl_clk_init() leaves the MBUS clock at 24 MHz */
		writel(ccu_save[0x540 / 4], SUNXI_CCM_BASE + 0x540);
		writel(ccu_save[0x804 / 4], SUNXI_CCM_BASE + 0x804);
		udelay(10);
	}
	log_(0x41, 0);	/* the controller is still locked, reading it hangs the bus */
	mctl_com_init(&para, &cfg);
	log_(0x42, readl(&CTL->statr));
	mctl_phy_init(&para, &cfg);
	log_(0x43, readl(&CTL->statr));
	mctl_dfi_init(&para);
	log_(0x44, readl(&CTL->statr));
	bad = !mctl_calibrate_phy(&para, &cfg);
	log_(0x45, bad);
	if (bad || timeouts)
		restart(0x45);
	nsi_set_master_priority();	/* lost with the MBUS reset; without it the display underruns under GPU load */
	writel(REGS[0x30 / 4], &CTL->pwrctl);
#ifndef PRODUCTION
	for (i = 0; i < 0x5b0 / 4; i++)
		if (REGS[i] != readl(&r[i]) && bad++ < 20) { log_(0xd1ff0000 | i * 4, REGS[i]); log_(0xd2ff0000 | i * 4, readl(&r[i])); }
#endif
	}
	log_(0x50, bad); log_(0x51, timeouts);
#ifndef PRODUCTION
	for (i = 0, bad = 0; i < 32; i++) {
		u32 a = dram_sum(i), b = dram_sum(i);
		if (a != sums[i]) { bad++; log_(0x5b000000 | i, a); log_(0x5c000000 | i, b); }
	}
#endif
	log_(0x52, bad);
out:
	r_wdog(PARAM[0] & MODE_SYS ? 0xb : 0);
	wdog(0xb);
#ifndef PRODUCTION
	dump_log();
#endif
	writel(gicd_ctlr, GICD);
	PARAM[2] = 0x600d600d;
	if (PARAM[0] & MODE_SYS)
		core0_go();
	return 0;
}
