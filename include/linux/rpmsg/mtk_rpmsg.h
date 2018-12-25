/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright 2018 Google LLC.
 */

#ifndef __LINUX_RPMSG_MTK_RPMSG_H
#define __LINUX_RPMSG_MTK_RPMSG_H

#include <linux/device.h>
#include <linux/platform_data/mtk_scp.h>
#include <linux/remoteproc.h>

/* TODO: Document */
struct mtk_rpmsg_operations {
	int (*register_ipi)(struct platform_device *pdev, enum scp_ipi_id id,
			    scp_ipi_handler_t handler, void *priv);
	void (*unregister_ipi)(struct platform_device *pdev,
			       enum scp_ipi_id id);
	int (*send_ipi)(struct platform_device *pdev, enum scp_ipi_id id,
			void *buf, unsigned int len, unsigned int wait);
};

struct rproc_subdev *
mtk_rpmsg_create_rproc_subdev(struct platform_device *pdev,
			      struct mtk_rpmsg_operations *ops);

void mtk_rpmsg_destroy_rproc_subdev(struct rproc_subdev *subdev);

#endif
