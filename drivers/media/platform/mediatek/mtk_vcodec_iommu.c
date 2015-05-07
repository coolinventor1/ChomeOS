/*
* Copyright (c) 2014 MediaTek Inc.
* Author: PC Chen <pc.chen@mediatek.com>
*         Tiffany Lin <tiffany.lin@mediatek.com>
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

#include <linux/iommu.h>
#include <linux/of_address.h>
#include <linux/of_platform.h>
#include <linux/mtk-smi.h>

#include "mtk_vcodec_iommu.h"
#include "mtk_vcodec_pm.h"

int mtk_vcodec_iommu_init(struct mtk_vcodec_dev *mtk_dev,
			  struct device *dev)
{
	struct device_node *np;
	struct platform_device *pdev;
	int err;

	pr_info("%s()->\n", __func__);

	np = of_parse_phandle(dev->of_node, "iommus", 0);
	if (!np) {
		pr_debug("can't find iommus node\n");
		return 0;
	}

	pdev = of_find_device_by_node(np);
	if (WARN_ON(!pdev)) {
		of_node_put(np);
		pr_debug("can't find iommu device by node\n");
		return -EINVAL;
	}

	mtk_vcodec_enc_clock_on();
	mtk_vcodec_dec_clock_on();
	err = iommu_dma_attach_device(dev,
				      arch_get_dma_domain(&pdev->dev));
	if (err)
		pr_debug("iommu_dma_attach_device fail %d\n", err);

	mtk_vcodec_enc_clock_off();
	mtk_vcodec_dec_clock_off();
	return 0;
}

void mtk_vcodec_iommu_deinit(struct device *dev)
{
	iommu_dma_detach_device(dev);
}

