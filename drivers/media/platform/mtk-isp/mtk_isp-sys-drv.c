/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */


#include <linux/module.h>
#include <linux/device.h>
#include <linux/pm_runtime.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include "mtk_isp-sys-drv.h"
#include "mtk_isp-dev-ctx-dip.h"
#include "mtk_isp-dev-ctx-p1.h"

#define MTK_ISP_DEV_NAME			"MTK-ISP-SYS"

/* The supported device context configuration list */
static struct mtk_isp_ctx_desc
	mtk_isp_ctx_desc_tbl[MTK_ISP_CTX_DESC_MAX] = {
#ifdef CONFIG_VIDEO_MEDIATEK_ISP_DIP_SUPPORT
	{"proc_device_dip", mtk_isp_ctx_dip_init,},
#endif
#ifdef CONFIG_MEDIATEK_ISP_PASS1_SUPPORT
	/* P1 is not supported now and this is sample code for */
	/* further implementation*/
	{"proc_device_camsys", mtk_isp_ctx_p1_init,},
#endif /* VIDEO_MEDIATEK_ISP_PASS1_SUPPORT */
	{NULL, NULL,},
};

static struct mtk_isp_ctx_init_table init_ctx_desc_tbl = {
	.total_dev_ctx = 0,
	.ctx_desc_tbl = mtk_isp_ctx_desc_tbl,
};

static struct platform_device *mtk_isp_sys_of_find_proc_dev(
	struct mtk_isp_sys_drv *isp_sys, int dev_ctx_id);
static struct platform_device *mtk_isp_sys_of_find_smem_dev(
	struct mtk_isp_sys_drv *pdev);


static int mtk_isp_sys_init(struct mtk_isp_sys_drv **sys_drv_out,
	struct platform_device *pdev,
	struct mtk_isp_ctx_init_table *init_tbl)
{
	struct mtk_isp_sys_drv *isp_sys = NULL;
	struct mtk_isp_ctx_desc *ctx_desc = NULL;
	struct platform_device *smem_dev = NULL;
	struct device *dev = &pdev->dev;
	int num_dev_ctx = 0;
	int i = 0;
	int r = 0;

	isp_sys = devm_kzalloc(dev,
		sizeof(*isp_sys), GFP_KERNEL);

	isp_sys->pdev = pdev;
	isp_sys->init_tbl = init_tbl;

	/* Total device number is the same as the total number */
	/* of background device conext */
	for (num_dev_ctx = 0;
		num_dev_ctx < MTK_ISP_CTX_DESC_MAX; num_dev_ctx++) {
		ctx_desc = isp_sys->init_tbl->ctx_desc_tbl + num_dev_ctx;

		if (ctx_desc->proc_dev_phandle == NULL)
			break;
	}

	init_tbl->total_dev_ctx = num_dev_ctx;
	isp_sys->total_mtk_isp_devs = init_tbl->total_dev_ctx;


	isp_sys->mtk_isp_devs = devm_kzalloc(dev,
		sizeof(*isp_sys->mtk_isp_devs)
		* isp_sys->total_mtk_isp_devs
		, GFP_KERNEL);

	smem_dev = mtk_isp_sys_of_find_smem_dev(isp_sys);

	if (!smem_dev)
		dev_err(dev, "failed to find smem_dev\n");

	/* Initialize the individual isp device instance */
	for (i = 0; i < isp_sys->total_mtk_isp_devs; i++) {
		struct mtk_isp_dev *isp_dev =
			isp_sys->mtk_isp_devs + i;
		struct platform_device *proc_dev =
			mtk_isp_sys_of_find_proc_dev(isp_sys, i);

		if (!proc_dev) {
			dev_err(dev, "failed to find proc_dev for context(%d)\n",
			i);
			break;
		}

		dev_dbg(dev, "Found proc_dev for ctx(%d): %s\n",
			i, proc_dev->name);

		ctx_desc = isp_sys->init_tbl->ctx_desc_tbl + i;

		/* Device context must be initialized before device instance */
		r = mtk_isp_ctx_core_init(&isp_dev->ctx, pdev,
			i, ctx_desc, proc_dev, smem_dev);

		if (r) {
			dev_err(dev, "failed to initialize ctx(%d): %d\n",
				i, r);
			break;
		}

		mtk_isp_dev_init(isp_dev, pdev);
	}

	*sys_drv_out = isp_sys;

	return 0;
}

struct mtk_isp_dev *mtk_isp_sys_get_dev(struct mtk_isp_sys_drv
	*isp_sys,	int dev_ctx_id)
{
	return isp_sys->mtk_isp_devs + dev_ctx_id;
}


static int mtk_isp_sys_plat_probe(struct platform_device *pdev)
{
	struct mtk_isp_sys_drv *isp_sys;
	int r;
	struct device *dev = &pdev->dev;

	dev_dbg(dev, "probe mtk_isp_sys\n");
	/* Allocate the memory of the devcie instance including the */
	/* node(mtk_isp_dev_video_device), device conext(mtk_isp_ctx) */
	/* and proc hub device (mtk_isp_mem2mem2_device) */
	r = mtk_isp_sys_init(&isp_sys, pdev, &init_ctx_desc_tbl);

	if (!isp_sys)
		return -ENOMEM;

	/* Put the instance of the ISP system to the driver data */
	dev_set_drvdata(dev, isp_sys);

	return 0;

}

static int mtk_isp_sys_plat_remove
(struct platform_device *pdev)
{
	int i = 0;
	struct mtk_isp_sys_drv *isp_sys = platform_get_drvdata(pdev);

	for (i = 0; i < isp_sys->total_mtk_isp_devs; i++) {
		struct mtk_isp_dev *isp_dev = mtk_isp_sys_get_dev(isp_sys, i);

		mtk_isp_dev_mem2mem2_exit(isp_dev);
		v4l2_ctrl_handler_free(&isp_dev->ctx.ctrl_handler);
		mtk_isp_ctx_core_exit(&isp_dev->ctx);
		mutex_destroy(&isp_dev->lock);
	}
	return 0;
}

static int __maybe_unused mtk_isp_sys_suspend(struct device *dev)
{
	return 0;
}

static int __maybe_unused mtk_isp_sys_resume(struct device *dev)
{
	return 0;
}

static int mtk_isp_sys_rpm_dummy_cb(struct device *dev)
{
	return 0;
}

static struct platform_device *mtk_isp_sys_of_find_smem_dev(
	struct mtk_isp_sys_drv *mtk_isp_sys_drv)
{
	struct device_node *smem_dev_node = NULL;

	if (!mtk_isp_sys_drv || !mtk_isp_sys_drv->pdev) {
		pr_err("Find_smem_dev failed;sys_drv(%llx),pdev is NULL\n",
			(long long)mtk_isp_sys_drv);
		return NULL;
	}

	smem_dev_node = of_parse_phandle(mtk_isp_sys_drv->pdev->dev.of_node,
		"smem_device", 0);

	if (smem_dev_node == NULL) {
		dev_err(&mtk_isp_sys_drv->pdev->dev,
			"failed to find isp smem device for (%s)\n",
			mtk_isp_sys_drv->pdev->name);
		return NULL;
	}
	pr_warn("smem of node found, try to discovery device\n");
	return of_find_device_by_node(smem_dev_node);
}


static struct platform_device *mtk_isp_sys_of_find_proc_dev(
	struct mtk_isp_sys_drv *isp_sys, int dev_ctx_id)
{
	struct device_node *proc_dev_node = NULL;
	struct device_node *isp_sys_dev_node = NULL;
	struct mtk_isp_ctx_desc *ctx_desc = NULL;

	if (isp_sys == NULL || isp_sys->pdev == NULL ||
			dev_ctx_id > isp_sys->init_tbl->total_dev_ctx)
		return NULL;

	isp_sys_dev_node = isp_sys->pdev->dev.of_node;
	ctx_desc = isp_sys->init_tbl->ctx_desc_tbl + dev_ctx_id;

	if (ctx_desc == NULL || ctx_desc->proc_dev_phandle == NULL)
		return NULL;

	/* Read the phandle represets the proc device */
	proc_dev_node = of_parse_phandle(isp_sys_dev_node,
		ctx_desc->proc_dev_phandle, 0);

	if (proc_dev_node == NULL)
		return NULL;
	else
		return of_find_device_by_node(proc_dev_node);
}

static const struct dev_pm_ops mtk_isp_sys_pm_ops = {
	SET_RUNTIME_PM_OPS(&mtk_isp_sys_rpm_dummy_cb,
		&mtk_isp_sys_rpm_dummy_cb, NULL)
	SET_SYSTEM_SLEEP_PM_OPS(&mtk_isp_sys_suspend, &mtk_isp_sys_resume)
};

static const struct of_device_id mtk_isp_sys_plat_of_match[] = {
	{
	 .compatible = "mediatek,camera_v4l2_common",
	 },
	{},
};

static struct platform_driver mtk_isp_sys_plat_driver = {
	.probe = mtk_isp_sys_plat_probe,
	.remove = mtk_isp_sys_plat_remove,
	.driver = {
			 .name = MTK_ISP_DEV_NAME,
			 .of_match_table =
				 of_match_ptr(mtk_isp_sys_plat_of_match),
			 .pm = &mtk_isp_sys_pm_ops,
			 },
};

int __init mtk_isp_sys_drv_init(void)
{
	int ret = 0;

	pr_info("platform_driver_register: mtk_isp_sys_plat_driver\n");
	ret = platform_driver_register(&mtk_isp_sys_plat_driver);

	if (ret)
		pr_warn("mtk_isp_sys_plat_driver failed, isp didn't probe\n");

	return ret;
}


module_init(mtk_isp_sys_drv_init);


MODULE_AUTHOR("Frederic Chen <frederic.chen@mediatek.com>");
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Mediatek ISP V4L2 driver common framework");
