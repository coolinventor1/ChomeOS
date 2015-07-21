/*
 * Hardware Compressed RAM block device
 * GOOGLE INC CONFIDENTIAL PROPRIETARY
 * Copyright 2015 Google Inc. All Rights Reserved.
 *
 * This file contains information which is the proprietary property
 * of Google Inc.  This file is confidential and its contents may not
 * be disclosed without the expressed written consent of Google Inc.
 *
 * Sonny Rao <sonnyrao@chromium.org>
 *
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
#include "hwzram_impl.h"

static unsigned int hwzram_default_fifo_size = 64;

#if defined(CONFIG_X86) && defined(CONFIG_PCI)
static void hwzram_pci_driver_remove(struct pci_dev *dev)
{
	struct hwzram_impl *hwz = pci_get_drvdata(dev);

	hwzram_impl_destroy(hwz);
	pci_disable_device(dev);
}

static int hwzram_pci_driver_probe(struct pci_dev *dev,
			     const struct pci_device_id *id)
{
	struct hwzram_impl *hwz;

	pr_devel("%s starting\n", __func__);

	if (pci_enable_device(dev) < 0)
		return -ENODEV;

	pci_set_master(dev);
	pci_set_drvdata(dev, hwz);

	hwz = hwzram_impl_init(&dev->dev, hwzram_default_fifo_size,
			       dev->resource[0].start,
			       &dev->irq, 1);
	if (IS_ERR(hwz))
		return -EINVAL;

	return 0;
}

static const struct pci_device_id hwzram_pci_ids[] = {
	{
		PCI_DEVICE(PCI_VENDOR_ID_INTEL, 0x0154),
	},
	{ /* end: all zeroes */ }
};
MODULE_DEVICE_TABLE(pci, hwzram_pci_ids);

static struct pci_driver hwzram_pci_driver = {
	.name = "hwzram",
	.id_table = hwzram_pci_ids,
	.probe = hwzram_pci_driver_probe,
	.remove = hwzram_pci_driver_remove,
};

module_pci_driver(hwzram_pci_driver);
#endif

#ifdef CONFIG_OF

static int hwzram_impl_of_probe(struct platform_device *pdev)
{
	struct hwzram_impl *hwz;
	struct resource *mem = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	int irqs[HWZRAM_IMPL_MAX_IRQS];
	int i, irq_count = 0;
	
	pr_devel("%s starting\n", __func__);
	memset(irqs, 0, sizeof(irqs));

	for (i = 0; i < ARRAY_SIZE(irqs); i++) {
		int tmp = platform_get_irq(pdev, i);

		if (tmp < 0)
			break;

		pr_info("%s: got irq %d\n", __func__, tmp);
		irqs[irq_count] = tmp;
		irq_count++;
	}


	hwz = hwzram_impl_init(&pdev->dev, hwzram_default_fifo_size,
			       mem->start, irqs, irq_count);

	platform_set_drvdata(pdev, hwz);

	if (IS_ERR(hwz))
		  return -EINVAL;

	return 0;
}

static int hwzram_impl_of_remove(struct platform_device *pdev)
{
  	struct hwzram_impl *hwz = platform_get_drvdata(pdev);

	hwzram_impl_destroy(hwz);

	return 0;
}

static const struct of_device_id hwzram_impl_of_match[] = {
	{ .compatible = "google,zram", },
	{ .compatible = "mediatek,zram", },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, hwzram_impl_of_match);


static struct platform_driver hwzram_impl_of_driver = {
	.probe		= hwzram_impl_of_probe,
	.remove		= hwzram_impl_of_remove,
	.driver		= {
		.name	= "hwzram_impl",
		.of_match_table = of_match_ptr(hwzram_impl_of_match),
	},
};

module_platform_driver(hwzram_impl_of_driver);
#endif

module_param(hwzram_default_fifo_size, uint, 0644);
MODULE_AUTHOR("Sonny Rao");
MODULE_DESCRIPTION("Google Hardware Memory compression accelerator");
MODULE_LICENSE("GPL");
