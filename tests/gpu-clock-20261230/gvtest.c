// SPDX-License-Identifier: GPL-2.0
/* Test only: sets the GPU clock (while the GPU is off) and its supply at runtime. Needs the test device tree. */
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/regulator/consumer.h>
#define VMIN 700000
#define VMAX 1000000
static struct regulator *reg;
static struct clk *clk, *mbus;
static struct device *gpu;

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
static int hz_set(const char *s, const struct kernel_param *kp)
{
	unsigned long f;
	int i, r = kstrtoul(s, 0, &f);

	if (r)
		return r;
	if (!clk || f < 100000000 || f > 1000000000)
		return -EINVAL;
	for (i = 0; i < 100; i++) {
		pm_runtime_disable(gpu);
		if (pm_runtime_status_suspended(gpu)) {
			r = clk_set_rate(clk, f);
			pm_runtime_enable(gpu);
			return r;
		}
		pm_runtime_enable(gpu);
		msleep(20);
	}
	return -EBUSY;
}
static int hz_get(char *b, const struct kernel_param *kp)
{
	return sysfs_emit(b, "%lu\n", clk ? clk_get_rate(clk) : 0);
}
/* the parent changes before the divider: leave 600 MHz (undivided) through 200 MHz, never above the target */
static int mbus_set(const char *s, const struct kernel_param *kp)
{
	int r, mhz;

	r = kstrtoint(s, 0, &mhz);
	if (r)
		return r;
	if (!mbus || (mhz != 396 && mhz != 528 && mhz != 600))
		return -EINVAL;
	if (clk_get_rate(mbus) == mhz * 1000000UL)
		return 0;
	if (clk_get_rate(mbus) == 600000000) {
		r = clk_set_rate(mbus, 200000000);
		if (r)
			return r;
		if (clk_get_rate(mbus) != 200000000)
			return -EIO;
	}
	return clk_set_rate(mbus, mhz * 1000000UL);
}
static int mbus_get(char *b, const struct kernel_param *kp)
{
	return sysfs_emit(b, "%lu\n", mbus ? clk_get_rate(mbus) : 0);
}
static const struct kernel_param_ops mbus_ops = { .set = mbus_set, .get = mbus_get };
static const struct kernel_param_ops uv_ops = { .set = uv_set, .get = uv_get };
static const struct kernel_param_ops hz_ops = { .set = hz_set, .get = hz_get };
module_param_cb(uv, &uv_ops, NULL, 0600);
module_param_cb(hz, &hz_ops, NULL, 0600);
module_param_cb(mbus, &mbus_ops, NULL, 0600);

static int gv_probe(struct platform_device *pdev)
{
	struct device_node *np = of_parse_phandle(pdev->dev.of_node, "gpu", 0);
	struct platform_device *g = np ? of_find_device_by_node(np) : NULL;
	struct regulator *r;
	struct clk *c;

	of_node_put(np);
	if (!g || !platform_get_drvdata(g))
		return -EPROBE_DEFER;
	r = devm_regulator_get(&pdev->dev, "gpu");
	if (IS_ERR(r))
		return PTR_ERR(r);
	c = devm_clk_get(&pdev->dev, "gpu");
	if (IS_ERR(c))
		return PTR_ERR(c);
	mbus = devm_clk_get(&pdev->dev, "mbus");
	if (IS_ERR(mbus)) {
		int e = PTR_ERR(mbus);

		mbus = NULL;
		return e;
	}
	gpu = &g->dev;
	reg = r;
	clk = c;
	dev_info(&pdev->dev, "ready, %lu Hz, %d uV\n", clk_get_rate(c), regulator_get_voltage(r));
	return 0;
}
static const struct of_device_id gv_match[] = { { .compatible = "test,gpu-volt" }, { } };
static struct platform_driver gv_driver = {
	.probe = gv_probe,
	.driver = { .name = "gvtest", .of_match_table = gv_match, .suppress_bind_attrs = true },
};
builtin_platform_driver(gv_driver);
