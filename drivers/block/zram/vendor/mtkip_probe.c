/*
 * Copyright (C) 2016 MediaTek Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See http://www.gnu.org/licenses/gpl-2.0.html for more details.
 *
 * Note:
 * It copies the template of hwzram_impl_probe.c with the following
 * disclaimer,
 *
 * * Hardware Compressed RAM block device
 * * Copyright (C) 2015 Google Inc.
 * *
 * * Sonny Rao <sonnyrao@chromium.org>
 */

#include <linux/device.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/of.h>
#include <linux/pci.h>
#include <linux/platform_device.h>
#include <linux/spinlock.h>
#include <linux/timer.h>
#include <asm/atomic.h>
#include <asm/irqflags.h>

/* hwzram impl header file */
#include "../hwzram_impl.h"

/* MTKIP private header file */
#include "mtkip_private.h"

static unsigned int mtkip_default_fifo_size = 256;

static void MTKIP_HwInit(struct hwzram_impl *hwz)
{
	pr_info("%s start ...\n", __func__);
	/* TODO */
	pr_info("%s finish ...\n", __func__);
}

static void mtkip_platform_init(struct hwzram_impl *hwz,
				 unsigned int vendor, unsigned int device)
{
	if (vendor == ZRAM_VENDOR_ID_MEDIATEK) {
		MTKIP_HwInit(hwz);
		pr_info("%s: done\n", __func__);
	} else {
		pr_warn("%s: mismatched vendor %u, should be %u\n",
				__func__, vendor, ZRAM_VENDOR_ID_MEDIATEK);
	}
}

#ifdef CONFIG_OF

static int mtkip_of_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct hwzram_impl *hwz;
	struct resource *mem = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	int irq = platform_get_irq(pdev, 0);

	pr_devel("%s starting: got irq %d\n", __func__, irq);

	/*
	 * Set dma_mask -
	 * MTKIP supports 34-bit address of DRAM access.
	 * Only higher 32bits(bit 33-2) can be configured and
	 * the lower 2bits(bit 1-0) are fixed zero.
	 * Thus, the addresses are 4-Byte's aligned.
	 */
	if (dma_set_mask(dev, DMA_BIT_MASK(34))) {
		pr_warn("%s: no dma_mask\n", __func__);
		return -EINVAL;
	}

	/* Initialization of hwzram_impl */
	hwz = hwzram_impl_init(&pdev->dev, mtkip_default_fifo_size,
			       mem->start, irq, mtkip_platform_init,
			       0x1000);

	platform_set_drvdata(pdev, hwz);

	if (IS_ERR(hwz)) {
		pr_warn("%s: failed to initialize hwzram_impl\n", __func__);
		return -EINVAL;
	}

	return 0;
}

static int mtkip_of_remove(struct platform_device *pdev)
{
	struct hwzram_impl *hwz = platform_get_drvdata(pdev);

	hwzram_impl_destroy(hwz);

	return 0;
}

static const struct of_device_id mtkip_of_match[] = {
	{ .compatible = "mediatek,zram", },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, mtkip_of_match);


static struct platform_driver mtkip_of_driver = {
	.probe		= mtkip_of_probe,
	.remove		= mtkip_of_remove,
	.driver		= {
		.name	= "mtkip",
		.of_match_table = of_match_ptr(mtkip_of_match),
	},
};

module_platform_driver(mtkip_of_driver);
#endif

module_param(mtkip_default_fifo_size, uint, 0644);
MODULE_AUTHOR("Mediatek");
MODULE_DESCRIPTION("Hardware Memory compression accelerator MTKIP");
