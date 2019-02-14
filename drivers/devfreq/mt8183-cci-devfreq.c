// SPDX-License-Identifier: GPL-2.0
//
// Copyright (c) 2018 MediaTek Inc.
#include <linux/cpu.h>
#include <linux/cpufreq.h>
#include <linux/devfreq.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>

#include "governor.h"

#define VOLT_TOL		(1000000)

struct freq_map {
	unsigned int cci_bw;
	unsigned int target_freq;
};
struct freq_map *bw_map;

void __iomem *regs;
int prev_data0, prev_data1;

struct cci_devfreq_data {
	struct devfreq		*devfreq;
	struct regulator	*proc_reg;
	struct clk		*cci_clk;
	unsigned long		buck_volt;
	int			regulator_increasing;
};

static int mtk_cci_governor_get_target(struct devfreq *devfreq,
				       unsigned long *freq)
{
	struct cci_devfreq_data *cci_devdata;
	struct dev_pm_opp	*opp;
	unsigned long	opp_rate, opp_voltage = 0;
	int err;
	struct freq_map *map = NULL;
	int data0, data1, bw_sum = 0;

	cci_devdata = dev_get_drvdata(devfreq->dev.parent);

	/* setting frequency and voltage by cci_bw_counter */
	data0 = readl(regs + 0x820);
	printk(KERN_DEBUG "counter0 %d\n", data0 - prev_data0);
	bw_sum += data0 - prev_data0;
	prev_data0 = data0;

	data1 = readl(regs + 0x824);
	printk(KERN_DEBUG "counter1 %d\n", data1 - prev_data1);
	bw_sum += data1 - prev_data1;
	prev_data1 = data1;

	map = bw_map;
	if(!map) {
		printk(KERN_DEBUG "map error\n");
		return 0;
	}
	while(map->cci_bw && map->cci_bw < bw_sum)
		map++;
	if (!map->cci_bw)
		map--;
	printk(KERN_DEBUG "target freq %d\n", map->target_freq);
	opp_rate = map->target_freq;
	opp = dev_pm_opp_find_freq_floor(devfreq->dev.parent, &opp_rate);
	*freq = opp_rate;

	opp_voltage = dev_pm_opp_get_voltage(opp);
	err = regulator_set_voltage(cci_devdata->proc_reg, opp_voltage,
					    opp_voltage + VOLT_TOL);
	if (err)
		pr_err("Cannot set voltage %lu uV\n", opp_voltage);

	return 0;
}

static int mtk_cci_governor_event_handler(struct devfreq *devfreq,
					  unsigned int event, void *data)
{
	switch (event) {
	case DEVFREQ_GOV_START:
		devfreq_monitor_start(devfreq);
		break;

	case DEVFREQ_GOV_STOP:
		devfreq_monitor_stop(devfreq);
		break;

	case DEVFREQ_GOV_SUSPEND:
		devfreq_monitor_suspend(devfreq);
		break;

	case DEVFREQ_GOV_RESUME:
		devfreq_monitor_resume(devfreq);
		break;

	default:
		break;
	}

	return 0;
}

static struct devfreq_governor mtk_cci_devfreq_governor = {
	.name = "voltage_monitor",
	.get_target_freq = mtk_cci_governor_get_target,
	.event_handler = mtk_cci_governor_event_handler,
};

static int mtk_cci_devfreq_target(struct device *dev, unsigned long *freq,
			      u32 flags)
{
	struct cci_devfreq_data *cci_devdata;

	/* dev is cci device */
	cci_devdata = dev_get_drvdata(dev);

	clk_set_rate(cci_devdata->cci_clk, *freq);

	return 0;
}

/* dev is cci device */
/* save information into cci platform_device data */
static struct devfreq_dev_profile cci_devfreq_profile = {
	.polling_ms	= 500,
	.target		= mtk_cci_devfreq_target,
};

static int mtk_cci_devfreq_probe(struct platform_device *pdev)
{
	struct device *cci_dev = &pdev->dev;
	struct cci_devfreq_data *cci_devdata;
	int ret;

	dev_pm_opp_of_add_table(&pdev->dev);

	cci_devdata = devm_kzalloc(cci_dev, sizeof(*cci_devdata), GFP_KERNEL);
	if (!cci_devdata)
		return -ENOMEM;
	cci_devdata->cci_clk = ERR_PTR(-ENODEV);
	cci_devdata->proc_reg = ERR_PTR(-ENODEV);

	cci_devdata->cci_clk = clk_get(cci_dev, "cci_clock");
	ret = PTR_ERR_OR_ZERO(cci_devdata->cci_clk);
	if (ret) {
		if (ret == -EPROBE_DEFER)
			pr_err("cci clock not ready, retry\n");
		else
			pr_err("no clock for cci: %d\n", ret);

		goto out_free_resources;
	}

	cci_devdata->proc_reg = regulator_get_optional(cci_dev, "proc");
	ret = PTR_ERR_OR_ZERO(cci_devdata->proc_reg);
	if (ret) {
		if (ret == -EPROBE_DEFER)
			pr_err("cci regulator not ready, retry\n");
		else
			pr_err("no regulator for cci: %d\n", ret);

		goto out_free_resources;
	}

	platform_set_drvdata(pdev, cci_devdata);

	/* create cci_devfreq and add to cci device.
	 * governor is voltage_monitor.
	 * governor will get platform_device data to make decision.
	 */
	cci_devdata->devfreq = devm_devfreq_add_device(cci_dev,
						       &cci_devfreq_profile,
						       "voltage_monitor",
						       NULL);
	return 0;

out_free_resources:
	if (!IS_ERR(cci_devdata->cci_clk))
		clk_put(cci_devdata->cci_clk);
	if (!IS_ERR(cci_devdata->proc_reg))
		regulator_put(cci_devdata->proc_reg);

	return ret;
}

static const struct of_device_id mediatek_cci_devfreq_of_match[] = {
	{ .compatible = "mediatek,mt8183-cci" },
	{ },
};
MODULE_DEVICE_TABLE(of, mediatek_cci_devfreq_of_match);

static struct platform_driver cci_devfreq_driver = {
	.probe	= mtk_cci_devfreq_probe,
	.driver = {
		.name = "mediatek-cci-devfreq",
		.of_match_table = mediatek_cci_devfreq_of_match,
	},
};

#define NUM_COLS 2
#define PROP_TABLE "cci-bw-to-dev-map"
void read_table(void) {
	int len, nf, i, j;
	u32 data;
	struct device_node *of_node;

	of_node = of_find_node_by_name(NULL, "cci");
	if (!of_find_property(of_node, PROP_TABLE, &len))
		return;
	len /= sizeof(data);

	if (len % NUM_COLS || len == 0)
		return;
	nf = len / NUM_COLS;

	bw_map = kzalloc((nf + 1) * sizeof(*bw_map), GFP_KERNEL);
	if (!bw_map)
		return;

	for (i = 0, j = 0; i < nf; i++, j += NUM_COLS) {
		of_property_read_u32_index(of_node, PROP_TABLE, j, &data);
		bw_map[i].cci_bw = data;

		of_property_read_u32_index(of_node, PROP_TABLE, j + 1, &data);
		bw_map[i].target_freq = data;
	}
	bw_map[i].cci_bw = 0;
}

static int __init mtk_cci_devfreq_init(void)
{
	int ret = 0;

	ret = devfreq_add_governor(&mtk_cci_devfreq_governor);
	if (ret) {
		pr_err("%s: failed to add governor: %d\n", __func__, ret);
		return ret;
	}

	ret = platform_driver_register(&cci_devfreq_driver);
	if (ret)
		devfreq_remove_governor(&mtk_cci_devfreq_governor);

	read_table();

	regs = ioremap(0x0C530000, 0x1000);
	writel(0b10101110100000001000111000000000, regs + 0x804); //(2,7,1) (0,7,0)
	writel(0b0111111101111111, regs + 0x814);
	writel(0b00001101, regs + 0x800);

	prev_data0 = readl(regs + 0x820);
	prev_data1 = readl(regs + 0x824);

	return ret;
}
module_init(mtk_cci_devfreq_init)

static void __exit mtk_cci_devfreq_exit(void)
{
	int ret = 0;

	platform_driver_unregister(&cci_devfreq_driver);

	ret = devfreq_remove_governor(&mtk_cci_devfreq_governor);
	if (ret)
		pr_err("%s: failed to remove governor: %d\n", __func__, ret);

	iounmap(regs);
}
module_exit(mtk_cci_devfreq_exit)

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Mediatek CCI devfreq driver");
MODULE_AUTHOR("andrew-sh.cheng");

