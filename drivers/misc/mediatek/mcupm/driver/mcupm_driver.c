/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#include <linux/module.h>
#include <linux/rpmsg.h>
#include <linux/remoteproc.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/of_platform.h>
#include <linux/rpmsg/mtk_rpmsg.h>

#include "driver/mcupm_driver.h"

enum mcupm_ipi_id {
	MCUPM_IPI_PLATFORM = 0,
	MCUPM_IPI_CPU_DVFS,
	MCUPM_IPI_FHCTL,
	MCUPM_IPI_MCDI,
	MCUPM_IPI_SUSPEND,
	MCUPM_IPI_IPIR_MET,
	MCUPM_IPI_IPIS_MET,
	MCUPM_IPI_EEMSN,
	MCUPM_IPI_NUM,
	MCUPM_IPI_INIT_SERVICE = 0xFF,
	MCUPM_IPI_MAX = 0x100,
};

struct mcupm_ipi_desc {
	/* For protecting handler. */
	struct mutex lock;
	ipi_handler_t handler;
	void *priv;
};

struct mtk_mcupm {
	struct rproc_subdev *rpmsg_subdev;
	struct device *dev;
	struct rproc *rproc;

	struct mtk_mcupm_mbox_info *info_table;
	
	/* To prevent multiple ipi_send run concurrently. */
	struct mutex send_lock;
	struct mcupm_ipi_desc ipi_desc[MCUPM_IPI_NUM];
	bool ipi_id_ack[MCUPM_IPI_NUM];
	wait_queue_head_t ack_wq;

	struct mcupm_reserve_mblock *reserve_mblock;
};

struct mtk_rpmsg_rproc_subdev {
	struct platform_device *pdev;
	struct mtk_rpmsg_info *info;
	struct rpmsg_endpoint *ns_ept;
	struct rproc_subdev subdev;

	struct work_struct register_work;
	struct list_head channels;
	struct mutex channels_lock;
};
#define to_mtk_subdev(d) container_of(d, struct mtk_rpmsg_rproc_subdev, subdev)

int mtk_rpmsg_create_device(struct mtk_rpmsg_rproc_subdev *mtk_subdev,
				   char *name, u32 addr);


static int mcupm_platform_rpmsg_callback(struct rpmsg_device *rpdev, void *data,
				  int len, void *priv, u32 src)
{
	struct mcupm_plt_rpmsg_response *ipi_reply;
	
	pr_info("%s callback src=%d len=%d data=%pk\n", __func__, src, len, data);

	if (!len) {
		dev_warn(&rpdev->dev, "rpmsg received empty response");
		return -EINVAL;
	}
	ipi_reply = (struct mcupm_plt_rpmsg_response *)data;

	pr_info("%s callback reply=%x\n", __func__, ipi_reply->reply);

	if (ipi_reply->reply != 0x01) {
		dev_warn(&rpdev->dev, "plt IPI init fail, ackdata=%d\n",
		       ipi_reply->reply);
		return -EINVAL;
	}
	
	return 0;
}


static struct rpmsg_endpoint *
mcupm_platform_rpmsg_create_ept(struct rpmsg_device *rpdev)
{
	struct rpmsg_channel_info chinfo = {};

	strscpy(chinfo.name, rpdev->id.name, RPMSG_NAME_SIZE);
	chinfo.src = rpdev->src;
	chinfo.dst = RPMSG_ADDR_ANY;
	pr_info("%s ept name(%s) (%d)\n", __func__, chinfo.name, rpdev->src);

	return rpmsg_create_ept(rpdev, mcupm_platform_rpmsg_callback, NULL, chinfo);
}
#define MCUPM_PLT_ALIVE			0xDEAD

static int mcupm_plt_rpmsg_probe(struct rpmsg_device *rpdev)
{
	struct device *dev = &rpdev->dev;
	struct mcupm_ipi_data_s ipi_data;
	struct mcupm_platform_rpmsg_ctrl *plt_rpmsg_ctrl;
	struct rpmsg_endpoint *plt_ept;
	int ret;

	pr_info("%s probe\n", __func__);

	plt_rpmsg_ctrl = devm_kzalloc(dev, sizeof(*plt_rpmsg_ctrl), GFP_KERNEL);
	if (!plt_rpmsg_ctrl)
		return -ENOMEM;

	plt_rpmsg_ctrl->dev = dev;
	
	plt_ept = mcupm_platform_rpmsg_create_ept(rpdev);
	if (!plt_ept) {
		return -ENOMEM;
	}
	plt_rpmsg_ctrl->ept = plt_ept;
	dev_set_drvdata(&rpdev->dev, plt_rpmsg_ctrl);
	
	ipi_data.cmd = MCUPM_PLT_ALIVE;
	ipi_data.u.ctrl.phys = 0xFA;
	ipi_data.u.ctrl.size = 0x01;

	ret = rpmsg_send(plt_rpmsg_ctrl->ept, &ipi_data, sizeof(struct mcupm_ipi_data_s));
	if(ret) {
		dev_err(&rpdev->dev, "rpmsg_send failed: %d\n", ret);
	}
	
	return 0;
}

static void mcupm_plt_rpmsg_remove(struct rpmsg_device *rpdev)
{
	pr_info("%s remove\n", __func__);
	return;
}

static const struct rpmsg_device_id mcupm_plt_rpmsg_match[] = {
	{ "mcupm-plt-rpmsg" },
	{}
};

static struct rpmsg_driver mcupm_plt_driver_rpmsg = {
	.drv = {
		.name   = "mcupm-plt-rpmsg",
	},
	.probe		= mcupm_plt_rpmsg_probe,
	.remove		= mcupm_plt_rpmsg_remove,
	.id_table   = mcupm_plt_rpmsg_match,
};

module_rpmsg_driver(mcupm_plt_driver_rpmsg);

static int mcupm_device_probe(struct platform_device *pdev)
{
	int ret;
	phandle phandle;
	struct mtk_mcupm *mcupm = NULL;
	struct mtk_rpmsg_rproc_subdev *mtk_subdev;
	struct rproc *rproc;
	struct device *dev = &pdev->dev;
	
	pr_info("MCUPM is mcupm platform device probe\n");

	ret = of_property_read_u32(dev->of_node, "mediatek,rproc", &phandle);
	if (ret) {
		dev_err(dev, "DT missing \"mediatek,rproc\" property\n");
		return -EINVAL;
	}
	rproc = rproc_get_by_phandle(phandle);
	if (!rproc) {
		dev_err(dev, "rproc is empty\n");
		//Consider build time error and makesure mtk_mcupm was create before this driver
		return -EINVAL;
	} else {
		dev_err(dev, "found rproc\n");
		mcupm = rproc->priv;
	}

	if(!mcupm) {
		pr_info("%s: mcupm is NULL pointer\n", __func__);
		return -EINVAL;
	}

	mtk_subdev = to_mtk_subdev(mcupm->rpmsg_subdev);
	ret = mtk_rpmsg_create_device((void *)mtk_subdev, "mcupm-plt-rpmsg", MCUPM_IPI_PLATFORM);
	if(ret) {
		pr_info("unable to create rpmsg deivce mcupm-plt-rpmsg ret=%d\n", ret);
	}

	return 0;
}


static const struct of_device_id mcupm_of_match[] = {
	{ .compatible = "mediatek,mcupm-platform", },
	{},
};

static struct platform_driver mtk_mcupm_driver = {
	.probe = mcupm_device_probe,
	.remove = NULL,
	.driver = {
		.name = "mcupm-platform",
		.owner = THIS_MODULE,
		.of_match_table = mcupm_of_match,
	},
};

/*
 * driver initialization entry point
 */
static int __init mcupm_module_init(void)
{
	return platform_driver_register(&mtk_mcupm_driver);
}
late_initcall(mcupm_module_init);


MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("MCUPM platform rpmsg driver(rpmsg)");


