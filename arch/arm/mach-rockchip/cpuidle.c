/*
 * Copyright (C) 2015 Rockchip Electronics Co., Ltd.
 *      Huang Tao <huang.tao@rock-chips.com>
 *
 * Copyright (C) 2015 Rockchip Electronics Co., Ltd.
 *      Jeffy Chen <jeffy.chen@chromium.org>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 */

#include <linux/cpuidle.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>

#include <asm/cpuidle.h>
#include <asm/cputype.h>
#include <asm/proc-fns.h>

#include "pm.h"

static struct regmap *cru;

static struct cpuidle_driver rk3288_cpuidle_driver = {
	.name = "rk3288_cpuidle",
	.owner = THIS_MODULE,
	.states[0] = ARM_CPUIDLE_WFI_STATE,
	.state_count = 1,
};

static int rk3288_cpuidle_enter(struct cpuidle_device *dev,
		struct cpuidle_driver *drv, int index)
{
	u32 con;
	u32 cpu = MPIDR_AFFINITY_LEVEL(read_cpuid_mpidr(), 0);

	regmap_read(cru, RK3288_CRU_SEL36_CON, &con);
	regmap_write(cru, RK3288_CRU_SEL36_CON, 0x70007 << (cpu << 2));
	cpu_do_idle();
	regmap_write(cru, RK3288_CRU_SEL36_CON, (0x70000 << (cpu << 2)) | con);

	dsb();

	return index;
}

static int rockchip_cpuidle_probe(struct platform_device *pdev)
{
	int ret;
	struct device_node *np = pdev->dev.of_node;

	cru = syscon_regmap_lookup_by_phandle(np, "rockchip,cru");
	if (IS_ERR(cru)) {
		ret = PTR_ERR(cru);
		goto end;
	}

	/* remove this to enable jtag */
	rk3288_cpuidle_driver.states[0].enter = rk3288_cpuidle_enter;

	ret = cpuidle_register(&rk3288_cpuidle_driver, NULL);

end:
	if (ret)
		pr_err("failed to register cpuidle driver: %d\n", ret);
	return ret;
}

static const struct of_device_id rockchip_cpuidle_match[] = {
	{ .compatible = "rockchip,rk3288-cpuidle", },
	{ /* sentinel */},
};
MODULE_DEVICE_TABLE(of, rockchip_cpuidle_match);

static struct platform_driver rockchip_cpuidle_driver = {
	.probe = rockchip_cpuidle_probe,
	.driver = {
		.name = "rk3288-cpuidle",
		.owner = THIS_MODULE,
		.of_match_table = rockchip_cpuidle_match,
	},
};

static int __init rockchip_init_cpuidle(void)
{
	return platform_driver_register(&rockchip_cpuidle_driver);
}

late_initcall(rockchip_init_cpuidle);
