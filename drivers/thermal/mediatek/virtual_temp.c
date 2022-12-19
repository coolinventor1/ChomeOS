// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */
#include <linux/bits.h>
#include <linux/device.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/regmap.h>
#include <linux/slab.h>
#include <linux/thermal.h>

static int vtemp_get_temp(void *data, int *temp)
{
	struct thermal_zone_device *tzd;
	int tz_temp0=0;
	int tz_temp_max=0;

	tzd = thermal_zone_get_zone_by_name("cpu_little1");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("cpu_little2");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("cpu_little3");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("cpu_little4");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("cpu_big0");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("cpu_big1");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("apu");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("gpu1");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("gpu2");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("soc1");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("soc2");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("soc3");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("cam1");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	tzd = thermal_zone_get_zone_by_name("cam2");
	thermal_zone_get_temp(tzd, &tz_temp0);
	if(tz_temp0 > tz_temp_max)
		tz_temp_max = tz_temp0;

	*temp = tz_temp_max;

	printk("[thermal_zone_get_temp] *temp:%d\n", *temp);

	return 0;
}

static const struct thermal_zone_of_device_ops vtemp_ops = {
	.get_temp = vtemp_get_temp,
};

static int vtemp_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct thermal_zone_device *tzdev;

	tzdev = devm_thermal_zone_of_sensor_register(dev, 0,
			NULL, &vtemp_ops);

	return 0;
}

static const struct of_device_id vtemp_of_match[] = {
	{
		.compatible = "mediatek,virtual-temp",
	},
	{},
};
MODULE_DEVICE_TABLE(of, vtemp_of_match);

static struct platform_driver vtemp_driver = {
	.probe = vtemp_probe,
	.driver = {
		.name = "mtk-virtual-temp",
		.of_match_table = vtemp_of_match,
	},
};

module_platform_driver(vtemp_driver);

MODULE_AUTHOR("Example");
MODULE_DESCRIPTION("Example on virtual temp driver");
MODULE_LICENSE("GPL v2");
