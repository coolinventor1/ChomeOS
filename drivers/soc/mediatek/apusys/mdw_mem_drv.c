// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/module.h>
#include <linux/slab.h>
#include <linux/cdev.h>
#include <linux/of_device.h>
#include <linux/types.h>
#include <linux/dma-direct.h>

#include "mdw_mem_rsc.h"
#include "apu-core.h"
#include "mdw_cmn.h"
#include "mdw_mem.h"


static int apumem_probe(struct platform_device *pdev)
{
	int ret = 0;
	struct device *dev = &pdev->dev;

	ret = dma_set_mask_and_coherent(dev, APU_MEM_DMA_MASK);
	if (ret) {
		dev_info(&pdev->dev, "unable to set DMA mask coherent: %d\n", ret);
		return ret;
	}

	ret = dma_set_mask(dev, APU_MEM_DMA_MASK);
	if (ret) {
		dev_info(&pdev->dev, "unable to set DMA mask: %d\n", ret);
		return ret;
	}

	mdw_mem_rsc_register(&pdev->dev);

	return ret;
}

static int apumem_remove(struct platform_device *pdev)
{
	mdw_mem_rsc_unregister();

	return 0;
}

static const struct of_device_id mem_of_match[] = {
	{.compatible = "mediatek, apu_mem"},
	{},
};

static struct platform_driver apumem_driver = {
	.driver = {
		.name = "apumem_driver",
		.owner = THIS_MODULE,
		.of_match_table = mem_of_match,
	},
	.probe = apumem_probe,
	.remove = apumem_remove,
};

int apumem_init(struct apusys_core_info *info)
{
	int ret = 0;

	ret =  platform_driver_register(&apumem_driver);
	if (ret)
		pr_info("failed to register apu mdw driver\n");

	return ret;
}

void apumem_exit(void)
{
	platform_driver_unregister(&apumem_driver);
}
