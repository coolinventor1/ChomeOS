// SPDX-License-Identifier: GPL-2.0
//
// Copyright (c) 2022 MediaTek Inc.

#include <linux/err.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>

#include "mtk_common.h"

#define SCP_MAIN_CORE 0
#define SCP_DTS_CORE_ID 0
#define SCP_DTS_CORE_REF 1

static struct mtk_scp *scp_dual_get(struct mtk_scp *scp)
{
	struct device *dev = scp->dev;
	struct device_node *np;
	struct platform_device *dual_pdev;
	struct mtk_scp *scp_dual;

	np = of_parse_phandle(dev->of_node, "mediatek,scp-core", SCP_DTS_CORE_REF);
	dual_pdev = of_find_device_by_node(np);
	of_node_put(np);

	if (!dual_pdev) {
		dev_err(dev, "No scp-dual pdev\n");
		return NULL;
	}

	scp_dual = platform_get_drvdata(dual_pdev);
	if (!scp_dual)
		put_device(&dual_pdev->dev);

	return scp_dual;
}

static void scp_dual_put(struct mtk_scp *scp)
{
	put_device(scp->dev);
}

static int scp_dual_rproc_prepare(struct rproc_subdev *subdev)
{
	struct scp_subdev_core *subdev_core = to_subdev_core(subdev);
	struct mtk_scp *scp = subdev_core->main_scp;
	unsigned long timeout;

	timeout = jiffies + msecs_to_jiffies(100);
	while (1) {
		struct mtk_scp *scp_dual = scp_dual_get(scp);

		if (scp_dual && scp_dual->dual_probe_done) {
			scp_dual_put(scp_dual);
			break;
		}

		if (scp_dual && !scp_dual->dual_probe_done)
			scp_dual_put(scp_dual);

		if (time_after(jiffies, timeout)) {
			dev_err(scp->dev, "scp-dual probe timeout\n", __func__);
			return -ETIMEDOUT;
		}
	}

	return 0;
}

static int scp_dual_rproc_start(struct rproc_subdev *subdev)
{
	struct scp_subdev_core *subdev_core = to_subdev_core(subdev);
	struct mtk_scp *scp_dual;

	scp_dual = scp_dual_get(subdev_core->main_scp);
	if (!scp_dual)
		return -ENODEV;

	rproc_boot(scp_dual->rproc);
	scp_dual_put(scp_dual);

	return 0;
}

static void scp_dual_rproc_stop(struct rproc_subdev *subdev, bool crashed)
{
	struct scp_subdev_core *subdev_core = to_subdev_core(subdev);
	struct mtk_scp *scp_dual;

	scp_dual = scp_dual_get(subdev_core->main_scp);
	if (!scp_dual)
		return;

	rproc_shutdown(scp_dual->rproc);
	scp_dual_put(scp_dual);
}

static void scp_dual_wdt_handler(struct mtk_scp *scp, u32 scp_to_host)
{
	struct mtk_scp *scp_dual;

	scp_dual = scp_dual_get(scp);
	if (!scp_dual)
		return;

	dev_err(scp_dual->dev, "SCP watchdog timeout! 0x%x", scp_to_host);
	rproc_report_crash(scp_dual->rproc, RPROC_WATCHDOG);
	scp_dual_put(scp_dual);
}

struct rproc_subdev * scp_dual_create_subdev(struct mtk_scp *scp)
{
	struct device *dev = scp->dev;
	struct scp_subdev_core *subdev_core;
	struct device_node *np;
	int ret, core_id;

	ret = of_property_read_u32_index(dev->of_node, "mediatek,scp-core", SCP_DTS_CORE_ID,
					 &core_id);
	if (ret < 0) {
		dev_warn(dev, "No SCP core id\n");
		return NULL;
	}

	if (core_id != SCP_MAIN_CORE) {
		dev_dbg(dev, "SCP core id %d\n", core_id);
		return NULL;
	}

	np = of_parse_phandle(dev->of_node, "mediatek,scp-core", SCP_DTS_CORE_REF);
	if (!np) {
		dev_err(dev, "Invalid mediatek,scp-core phandle\n");
		return NULL;
	}
	of_node_put(np);

	subdev_core = devm_kzalloc(dev, sizeof(*subdev_core), GFP_KERNEL);
	if (!subdev_core) {
		dev_err(dev, "Unable to allocate SCP dual subdev\n");
		return NULL;
	}

	subdev_core->main_scp = scp;
	subdev_core->scp_dual_wdt_timeout = scp_dual_wdt_handler;
	subdev_core->subdev.prepare = scp_dual_rproc_prepare;
	subdev_core->subdev.start = scp_dual_rproc_start;
	subdev_core->subdev.stop = scp_dual_rproc_stop;

	return &subdev_core->subdev;
}
EXPORT_SYMBOL_GPL(scp_dual_create_subdev);

void scp_dual_destroy_subdev(struct rproc_subdev *subdev)
{
	struct scp_subdev_core *subdev_core = to_subdev_core(subdev);

	devm_kfree(subdev_core->main_scp->dev, subdev_core);
}
EXPORT_SYMBOL_GPL(scp_dual_destroy_subdev);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("MediaTek scp dual subdev interface");
