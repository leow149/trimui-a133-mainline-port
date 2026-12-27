/*
 * AR100 test: while Linux sits in s2idle, put the DRAM into self-refresh, stop its clocks and PLL, wait, and bring
 * it back with a full controller and PHY setup (the U-Boot driver, included below) without losing its contents.
 *
 * Parameters (written by run.c): 0x12000 mode, 0x12004 hold in ticks, 0x12008 result. Log from 0x12100.
 */
#include "dram_sun50i_a133.c"

#define PARAM	((volatile u32 *)0x12000)
#define LOG	((volatile u32 *)0x12100)
#define REGS	((volatile u32 *)0x12800)	/* controller registers before */
#define TPUS	24
enum { MODE_WATCH, MODE_DRAM };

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
void abort(void) { log_(0xab0b0000, 0); while (1) ; }

static u32 timeouts;
void mctl_await_completion(u32 *reg, u32 mask, u32 val)
{
	u32 t = now();
	while ((readl(reg) & mask) != val)
		if (now() - t > 20000 * TPUS) { timeouts++; writel((u32)reg, 0x07000118); log_(0xbad00000 | ((u32)reg & 0xffff), readl(reg)); return; }
}

#define CTL ((struct sunxi_mctl_ctl_reg *)SUNXI_DRAM_CTL0_BASE)
static void dram_sleep(void)
{
	void *const ccm = (void *)SUNXI_CCM_BASE;

	setbits_le32(&CTL->pwrctl, BIT(5) | BIT(0));
	mctl_await_completion(&CTL->statr, 7, 3);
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
}

/* Linux stops its watchdog while suspended, so arm it here. n: 0x8 = 10 s, 0xb = 16 s. Linux takes over on resume. */
static void wdog(u32 n)
{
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

static u32 cpus(void) { return readl(0x09010080); }

int main(void)
{
	struct dram_config cfg = { .cols = 10, .rows = 15, .banks = 3, .bankgrps = 0, .ranks = 0, .bus_full_width = true };
	static const u32 watch[] = { 0x08100080, 0x07000440, 0x07000444, 0x07000450, 0x07000454, 0x07000458, 0x0700045c,
		0x07000470, 0x07000480, 0x09010080, 0x07010250, 0x07010000, 0x07010244, 0x07010254, 0x07010260, 0x03001010, 0x03001540 };
	u32 t0 = now(), last = 0, i, bad = 0, *r = (u32 *)SUNXI_DRAM_CTL0_BASE;

	for (i = 0; i < ARRAY_SIZE(watch); i++) log_(watch[i], readl(watch[i]));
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
	/* all cores in WFI or off for a whole second */
	for (last = now(); now() - last < 1000000u * TPUS; )
		if (cpus() != 0xf0000) {	/* all four off */
			last = now();
			if (now() - t0 > 14000000u * TPUS) { log_(0xdead, cpus()); return 0; }
		}
	log_(2, cpus());
	for (i = 0; i < 0x5b0 / 4; i++) REGS[i] = readl(&r[i]);
	for (i = 0; i < 32; i++) sums[i] = dram_sum(i);
	for (i = 0; i < 32; i++) if (sums[i] != dram_sum(i)) log_(0x5a000000 | i, sums[i]);
	log_(3, 0);
	wdog(0x8);
	writel(0, 0x07000118);
	dram_sleep();
	log_(0x30, readl(0x03001010));
	udelay(PARAM[1] / TPUS);
	log_(0x40, 0);
	mctl_clk_init(para.clk);
	log_(0x41, 0);	/* the controller is still locked, reading it hangs the bus */
	mctl_com_init(&para, &cfg);
	log_(0x42, readl(&CTL->statr));
	mctl_phy_init(&para, &cfg);
	log_(0x43, readl(&CTL->statr));
	mctl_dfi_init(&para);
	log_(0x44, readl(&CTL->statr));
	log_(0x45, mctl_calibrate_phy(&para, &cfg));
	writel(REGS[0x30 / 4], &CTL->pwrctl);
	for (i = 0; i < 0x5b0 / 4; i++)
		if (REGS[i] != readl(&r[i]) && bad++ < 20) { log_(0xd1ff0000 | i * 4, REGS[i]); log_(0xd2ff0000 | i * 4, readl(&r[i])); }
	log_(0x50, bad); log_(0x51, timeouts);
	for (i = 0, bad = 0; i < 32; i++) {
		u32 a = dram_sum(i), b = dram_sum(i);
		if (a != sums[i]) { bad++; log_(0x5b000000 | i, a); log_(0x5c000000 | i, b); }
	}
	log_(0x52, bad);
	writel(bad, 0x0700011c);
	wdog(0xb);
	dump_log();
	PARAM[2] = 0x600d600d;
	return 0;
}
