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

static struct mtk_scp *scp_dual_get(struct mtk_scp *scp)
{
	struct device *dev = scp->dev;
	struct device_node *np;
	struct platform_device *dual_pdev;

	np = of_get_child_by_name(scp->dev->of_node, "scp-dual");
	if (!np) {
		dev_err(dev, "No scp-dual node\n");
		return NULL;
	}

	dual_pdev = of_find_device_by_node(np);
	of_node_put(np);

	if (!dual_pdev) {
		dev_err(dev, "No scp-dual pdev\n");
		return NULL;
	}

	dev_info(dev, "np %px dual_pdev %px\n", np, dual_pdev);

	return platform_get_drvdata(dual_pdev);
}

static void scp_dual_put(struct mtk_scp *scp)
{
	put_device(scp->dev);
}

static int scp_dual_rproc_start(struct rproc_subdev *subdev)
{
	struct scp_dual_as_subdev *as_subdev = to_as_subdev(subdev);
	struct mtk_scp *scp_dual;

	scp_dual = scp_dual_get(as_subdev->main_scp);
	if (!scp_dual)
		return -ENODEV;

	rproc_boot(scp_dual->rproc);
	scp_dual_put(scp_dual);

	return 0;
}

static void scp_dual_rproc_stop(struct rproc_subdev *subdev, bool crashed)
{
	struct scp_dual_as_subdev *as_subdev = to_as_subdev(subdev);
	struct mtk_scp *scp_dual;

	scp_dual = scp_dual_get(as_subdev->main_scp);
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
	struct scp_dual_as_subdev *as_subdev;

	as_subdev = devm_kzalloc(dev, sizeof(*as_subdev), GFP_KERNEL);
	if (!as_subdev) {
		dev_err(dev, "unable to allocate scp-dual subdev\n");
		return NULL;
	}

	as_subdev->main_scp = scp;
	as_subdev->scp_dual_wdt_timeout = scp_dual_wdt_handler;
	as_subdev->subdev.start = scp_dual_rproc_start;
	as_subdev->subdev.stop = scp_dual_rproc_stop;

	return &as_subdev->subdev;
}
EXPORT_SYMBOL_GPL(scp_dual_create_subdev);

void scp_dual_destroy_subdev(struct rproc_subdev *subdev)
{
	struct scp_dual_as_subdev *as_subdev = to_as_subdev(subdev);

	devm_kfree(as_subdev->main_scp->dev, as_subdev);
}
EXPORT_SYMBOL_GPL(scp_dual_destroy_subdev);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("MediaTek scp dual subdev interface");
