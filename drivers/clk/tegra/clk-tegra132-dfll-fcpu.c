/*
 * Tegra132 DFLL FCPU clock source driver
 *
 * Copyright (C) 2012-2014 NVIDIA Corporation.  All rights reserved.
 *
 * Aleksandr Frid <afrid@nvidia.com>
 * Paul Walmsley <pwalmsley@nvidia.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * Based on drivers/clk/tegra/clk-tegra124-dfll-fcpu.c
 *
 */
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/cpu.h>
#include <linux/err.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <soc/tegra/fuse.h>

#include "clk.h"
#include "clk-dfll.h"
#include "cvb.h"

/* Maximum CPU frequency, indexed by CPU speedo id */
static const unsigned long cpu_max_freq_table[] = {
	/* We don't support A01 (speedo id == 1) */
	[1] = 2499000000UL,
};

static const struct cvb_table tegra132_cpu_cvb_tables[] = {
	{
		.speedo_id = 1,
		.process_id = -1,
		.min_millivolts = 730,
		.max_millivolts = 1260,
		.alignment = {
			.step_uv = 10000, /* 10mV */
		},
		.speedo_scale = 100,
		.voltage_scale = 1000,
		.cvb_table = {
			{204000000UL,	{1225091, -39915,  743} },
			{306000000UL,	{1263591, -41215,  743} },
			{408000000UL,	{1303202, -42515,  743} },
			{510000000UL,	{1343922, -43815,  743} },
			{612000000UL,	{1385753, -45115,  743} },
			{714000000UL,	{1428693, -46415,  743} },
			{816000000UL,	{1472743, -47715,  743} },
			{918000000UL,	{1517903, -49015,  743} },
			{1020000000UL,	{1564174, -50315,  743} },
			{1122000000UL,	{1611553, -51615,  743} },
			{1224000000UL,	{1660043, -52915,  743} },
			{1326000000UL,	{1709643, -54215,  743} },
			{1428000000UL,	{1760353, -55515,  743} },
			{1530000000UL,	{1812172, -56815,  743} },
			{1632000000UL,	{1865102, -58115,  743} },
			{1734000000UL,	{1919141, -59425,  743} },
			{1836000000UL,	{1974291, -60725,  743} },
			{1938000000UL,	{2030550, -62025,  743} },
			{2014500000UL,	{2073190, -62985,  743} },
			{2091000000UL,	{2117020, -63975,  743} },
			{2193000000UL,	{2176054, -65275,  743} },
			{2295000000UL,	{2236198, -66575,  743} },
			{2397000000UL,	{2297452, -67875,  743} },
			{2499000000UL,	{2359816, -69175,  743} },
			{0,		{      0,      0,   0} },
		},
		.cpu_dfll_data = {
			.tune0_low = 0x008a15ff,
			.tune0_high = 0x008a40ff,
			.tune1 = 0x00000095,
		}
	},
};

static struct tegra_dfll_soc_data soc;

static int tegra132_dfll_fcpu_probe(struct platform_device *pdev)
{
	return tegra_dfll_register(pdev, &soc);
}

static struct of_device_id tegra132_dfll_fcpu_of_match[] = {
	{ .compatible = "nvidia,tegra132-dfll", },
	{ },
};
MODULE_DEVICE_TABLE(of, tegra132_dfll_fcpu_of_match);

static const struct dev_pm_ops tegra132_dfll_pm_ops = {
	SET_RUNTIME_PM_OPS(tegra_dfll_runtime_suspend,
			   tegra_dfll_runtime_resume, NULL)
};

static struct platform_driver tegra132_dfll_fcpu_driver = {
	.probe		= tegra132_dfll_fcpu_probe,
	.remove		= tegra_dfll_unregister,
	.driver		= {
		.name		= "tegra132-dfll",
		.owner		= THIS_MODULE,
		.of_match_table = tegra132_dfll_fcpu_of_match,
		.pm		= &tegra132_dfll_pm_ops,
	},
};

static int __init tegra132_dfll_fcpu_init(void)
{
	int process_id, speedo_id, speedo_value;
	const struct cvb_table *cvb;

	process_id = tegra_sku_info.cpu_process_id;
	speedo_id = tegra_sku_info.cpu_speedo_id;
	speedo_value = tegra_sku_info.cpu_speedo_value;

	if (speedo_id >= ARRAY_SIZE(cpu_max_freq_table)) {
		pr_err("unknown max CPU freq for speedo_id=%d\n", speedo_id);
		return -ENODEV;
	}

	soc.opp_dev = get_cpu_device(0);
	if (!soc.opp_dev) {
		pr_err("no CPU0 device\n");
		return -ENODEV;
	}

	cvb = tegra_cvb_build_opp_table(tegra132_cpu_cvb_tables,
					ARRAY_SIZE(tegra132_cpu_cvb_tables),
					process_id, speedo_id, speedo_value,
					cpu_max_freq_table[speedo_id],
					soc.opp_dev);
	if (IS_ERR(cvb)) {
		pr_err("couldn't build OPP table: %ld\n", PTR_ERR(cvb));
		return PTR_ERR(cvb);
	}

	soc.assert_dvco_reset = tegra132_clock_assert_dfll_dvco_reset;
	soc.deassert_dvco_reset = tegra132_clock_deassert_dfll_dvco_reset;
	soc.min_millivolts = cvb->min_millivolts;
	soc.tune0_low = cvb->cpu_dfll_data.tune0_low;
	soc.tune0_high = cvb->cpu_dfll_data.tune0_high;
	soc.tune1 = cvb->cpu_dfll_data.tune1;
	/* XXX */
	if (speedo_value <= 2180) {
		;
	} else if (speedo_value < 2336) {
		soc.tune0_low = 0x008715ff;
		soc.min_millivolts = 900;
	} else {
		soc.tune0_low = 0x008315ff;
		soc.min_millivolts = 900;
	}

	return platform_driver_register(&tegra132_dfll_fcpu_driver);
}
module_init(tegra132_dfll_fcpu_init);

static void __exit tegra132_dfll_fcpu_exit(void)
{
	platform_driver_unregister(&tegra132_dfll_fcpu_driver);
}
module_exit(tegra132_dfll_fcpu_exit);

MODULE_DESCRIPTION("tegra132 DFLL clock source driver");
MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Aleksandr Frid <afrid@nvidia.com>");
MODULE_AUTHOR("Paul Walmsley <pwalmsley@nvidia.com>");
