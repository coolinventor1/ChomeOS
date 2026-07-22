// SPDX-License-Identifier: GPL-2.0+
/*
 * USB4 HI character device interface
 *
 * Copyright (C) 2026 USB-IF
 * Author: USB-IF <admin@usb.org>
 */

#include <linux/init.h>
#include <linux/module.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/pci.h>
#include <linux/types.h>
#include <linux/err.h>
#include <linux/bits.h>
#include <linux/io.h>
#include "usb4-hi.h"

#define USB4_IF_BAR 0

/* Matches any USB4 host controller with this PCI class */
#define USB4_HI_PCI_CLASS_SERIAL_USB_USB4	0x0c0340

static const char drv_name[] = "usb4_hi";

static irqreturn_t ring_irq(int irq, void *data)
{
	struct usb4_hi *usb4_dev = (struct usb4_hi *)data;

	return usb4_hi_ring_irq(usb4_dev);
}

static int usb4_hi_pci_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
	struct usb4_hi *usb4_dev;
	const char *dev_name;
	struct device *dev = &pdev->dev;
	int ret;

	usb4_dev = devm_kzalloc(dev, sizeof(*usb4_dev), GFP_KERNEL);
	if (!usb4_dev)
		return -ENOMEM;

	ret = pcim_enable_device(pdev);
	if (ret)
		return ret;

	usb4_dev->dev = dev;
	usb4_dev->iobase = pcim_iomap(pdev, USB4_IF_BAR, 0);
	if (!usb4_dev->iobase)
		return -ENOMEM;

	usb4_dev->num_rings = ioread32(usb4_dev->iobase + REG_HOP_COUNT) & TOTAL_PATHS_MASK;

	ret = pci_alloc_irq_vectors(pdev, 1, 1, PCI_IRQ_ALL_TYPES);
	if (ret < 0)
		return ret;

	usb4_dev->irq = pci_irq_vector(pdev, 0);
	if (usb4_dev->irq < 0) {
		ret = usb4_dev->irq;
		goto err_free_vectors;
	}

	ret = devm_request_irq(dev, usb4_dev->irq, ring_irq, IRQF_NO_AUTOEN, drv_name, usb4_dev);
	if (ret)
		goto err_free_vectors;

	ret = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(64));
	if (ret)
		goto err_free_irq;

	dev_name = devm_kasprintf(dev, GFP_KERNEL, "%s_%04x:%02x:%02x.%x",
				  drv_name, pci_domain_nr(pdev->bus), pdev->bus->number,
				  PCI_SLOT(pdev->devfn), PCI_FUNC(pdev->devfn));
	ret = usb4_hi_dev_register(usb4_dev, dev_name);
	if (ret)
		goto err_free_irq;

	pci_set_master(pdev);
	pci_set_drvdata(pdev, usb4_dev);

	return 0;

err_free_irq:
	devm_free_irq(dev, usb4_dev->irq, usb4_dev);
err_free_vectors:
	pci_free_irq_vectors(pdev);

	return ret;
}

static void usb4_hi_pci_remove(struct pci_dev *pdev)
{
	struct usb4_hi *usb4_dev = pci_get_drvdata(pdev);

	usb4_hi_dev_deregister(usb4_dev);
	devm_free_irq(&pdev->dev, usb4_dev->irq, usb4_dev);
	pci_free_irq_vectors(pdev);
	pci_clear_master(pdev);
}

static const struct pci_device_id usb4_hi_pci_ids[] = {
	{ PCI_DEVICE_CLASS(USB4_HI_PCI_CLASS_SERIAL_USB_USB4, ~0) },
	{}
};

static struct pci_driver usb4_hi_pci_driver = {
	.name = drv_name,
	.id_table = usb4_hi_pci_ids,
	.probe = usb4_hi_pci_probe,
	.remove = usb4_hi_pci_remove,
};
module_pci_driver(usb4_hi_pci_driver);

MODULE_DESCRIPTION("USB4 PCI-based Host Interface Command Verifier Driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("1.0");
MODULE_AUTHOR("USB-IF <admin@usb.org>");
