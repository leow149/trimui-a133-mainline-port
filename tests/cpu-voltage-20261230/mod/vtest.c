// SPDX-License-Identifier: GPL-2.0
/* Test only: holds the CPU supply at one exact voltage, whatever the clock. Needs the test device tree. */
#include <linux/module.h>
#include <linux/cpu.h>
#include <linux/err.h>
#include <linux/pm_opp.h>
#include <linux/regulator/consumer.h>
#define VMIN 712500
#define VMAX 1250000
#define VSAFE 1187500
static struct regulator *reg;
static int uv_set(const char *s, const struct kernel_param *kp)
{
	int v, r = kstrtoint(s, 0, &v);

	if (r)
		return r;
	if (!reg || v < VMIN || v > VMAX)
		return -EINVAL;
	return regulator_set_voltage(reg, v, v);
}
static int uv_get(char *b, const struct kernel_param *kp)
{
	return sysfs_emit(b, "%d\n", reg ? regulator_get_voltage(reg) : 0);
}
static const struct kernel_param_ops ops = { .set = uv_set, .get = uv_get };
module_param_cb(uv, &ops, NULL, 0600);
static int __init vt_init(void)
{
	struct device *cpu = get_cpu_device(0);
	unsigned long f = 0;
	int r;

	reg = regulator_get(cpu, "cpu");
	if (IS_ERR(reg)) {
		r = PTR_ERR(reg);
		reg = NULL;
		return r;
	}
	r = regulator_set_voltage(reg, VSAFE, VSAFE);
	if (r) {
		regulator_put(reg);
		return r;
	}
	/* from now on the voltage is ours, let every operating point accept the whole range */
	for (;;) {
		struct dev_pm_opp *o = dev_pm_opp_find_freq_ceil(cpu, &f);

		if (IS_ERR(o))
			break;
		dev_pm_opp_put(o);
		r = dev_pm_opp_adjust_voltage(cpu, f, VMIN, VMIN, VMAX);
		pr_info("vtest: %lu Hz free, %d\n", f, r);
		f++;
	}
	return 0;
}
module_init(vt_init);
MODULE_DESCRIPTION("CPU voltage test");
MODULE_LICENSE("GPL");
