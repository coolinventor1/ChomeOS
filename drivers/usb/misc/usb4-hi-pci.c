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
#include <linux/of.h>
#include <linux/pci.h>
#include <linux/types.h>
#include <linux/err.h>
#include <linux/bits.h>
#include <linux/io.h>
#include <linux/dma-mapping.h>
#include "usb4-hi.h"

#define DRV_NAME "usb4_hi"

#define USB4_IF_BAR 0
/* PCI Register Offsets */
#define REG_RING_NOTIFY_BASE	0x37800
#define REG_RING_INTERRUPT_BASE	0x38200
#define REG_HOP_COUNT		0x39640
#define TOTAL_PATHS_MASK	0x7ff

/* Matches any USB4 host controller with this PCI class */
#define USB4_HI_PCI_CLASS_SERIAL_USB_USB4	0x0c0340

/**
 * struct usb4_hi - USB4_HI data structure for PCI-based host controller.
 * @dev: device interface object
 * @usb4_dev: pointer to the misc device
 * @irq: interrupt number
 * @num_irqs: number of tx/rx interrupts
 * @irq_cnts: array of interrupt counters
 * @interrupt_enabled: enable/disable interrupt counting
 * @iobase: base address for read/write operations to USB4 HI
 */
struct usb4_hi {
	struct device *dev;
	struct usb4_hi_dev *usb4_dev;
	int irq;
	int num_irqs;
	int *irq_cnts;
	bool interrupt_enabled;
	void __iomem *iobase;
};

static void usb4_pcie_interrupt_enable(struct usb4_hi *usb4_hi, const bool enable)
{
	if (enable)
		memset(usb4_hi->irq_cnts, 0, sizeof(*usb4_hi->irq_cnts) * usb4_hi->num_irqs);

	if (usb4_hi->interrupt_enabled == enable)
		return;
	usb4_hi->interrupt_enabled = enable;

	if (enable)
		enable_irq(usb4_hi->irq);
	else
		disable_irq_nosync(usb4_hi->irq);
}

static bool usb4_pcie_interrupt_state(struct usb4_hi *usb4_hi, const u32 num, u32 *count)
{
	if (count && num < usb4_hi->num_irqs)
		*count = usb4_hi->irq_cnts[num];

	return usb4_hi->interrupt_enabled;
}

static void usb4_pcie_get_resources(struct usb4_hi *usb4_hi,
				    resource_size_t *paddr, resource_size_t *size)
{
	struct pci_dev *pdev = to_pci_dev(usb4_hi->dev);

	if (paddr)
		*paddr = pci_resource_start(pdev, USB4_IF_BAR);
	if (size)
		*size = pci_resource_len(pdev, USB4_IF_BAR);
}

struct usb4_hi_operations usb4_pcie_ops = {
	.interrupt_enable = usb4_pcie_interrupt_enable,
	.interrupt_state = usb4_pcie_interrupt_state,
	.get_resources = usb4_pcie_get_resources,
};

static irqreturn_t ring_irq(int irq, void *data)
{
	struct usb4_hi *usb4_hi = (struct usb4_hi *)data;
	u32 isr = 0;
	u32 imr = 0;
	u32 i;

	for (i = 0; i < usb4_hi->num_irqs; i++) {
		const size_t bit_shift = i % BITS_PER_TYPE(u32);
		const size_t byte_shift = (i / BITS_PER_TYPE(u32)) * sizeof(u32);

		/* read new ISR value every 32-bit boundary */
		if (bit_shift == 0) {
			isr = ioread32(usb4_hi->iobase + REG_RING_NOTIFY_BASE + byte_shift);
			imr = ioread32(usb4_hi->iobase + REG_RING_INTERRUPT_BASE + byte_shift);
			isr &= imr;
		}

		if (isr & BIT(bit_shift))
			usb4_hi->irq_cnts[i]++;
	}

	return IRQ_HANDLED;
}

static int usb4_hi_pci_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
	struct usb4_hi *usb4_hi;
	const char *dev_name;
	struct device *dev = &pdev->dev;
	int num_rings;
	int ret;

	usb4_hi = devm_kzalloc(dev, sizeof(*usb4_hi), GFP_KERNEL);
	if (!usb4_hi)
		return -ENOMEM;

	ret = pcim_enable_device(pdev);
	if (ret)
		return ret;

	usb4_hi->dev = dev;
	ret = pcim_iomap_regions(pdev, 1 << 0, "usb4_hi");
	if (ret)
		return ret;

	usb4_hi->iobase = pcim_iomap_table(pdev)[USB4_IF_BAR];
	if (IS_ERR(usb4_hi->iobase))
		return PTR_ERR(usb4_hi->iobase);

	num_rings = ioread32(usb4_hi->iobase + REG_HOP_COUNT) & TOTAL_PATHS_MASK;
	usb4_hi->num_irqs = 3 * num_rings;
	usb4_hi->irq_cnts = devm_kzalloc(dev, usb4_hi->num_irqs * sizeof(*usb4_hi->irq_cnts),
					 GFP_KERNEL);
	if (!usb4_hi->irq_cnts)
		return -ENOMEM;

	ret = pci_alloc_irq_vectors(pdev, 1, 1, PCI_IRQ_ALL_TYPES);
	if (ret < 0)
		return ret;

	usb4_hi->irq = pci_irq_vector(pdev, 0);
	if (usb4_hi->irq < 0) {
		ret = usb4_hi->irq;
		goto err_free_vectors;
	}

	ret = devm_request_irq(dev, usb4_hi->irq, ring_irq, IRQF_NO_AUTOEN, DRV_NAME, usb4_hi);
	if (ret)
		goto err_free_vectors;

	ret = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(64));
	if (ret)
		goto err_free_irq;

	dev_name = devm_kasprintf(dev, GFP_KERNEL, "%s_pci_%04x:%02x:%02x.%x",
				  DRV_NAME, pci_domain_nr(pdev->bus), pdev->bus->number,
				  PCI_SLOT(pdev->devfn), PCI_FUNC(pdev->devfn));
	usb4_hi->usb4_dev = usb4_hi_dev_register(dev, dev_name, &usb4_pcie_ops, num_rings);
	if (IS_ERR(usb4_hi->usb4_dev)) {
		ret = PTR_ERR(usb4_hi->usb4_dev);
		goto err_free_irq;
	}

	pci_set_master(pdev);
	pci_set_drvdata(pdev, usb4_hi);

	return 0;

err_free_irq:
	devm_free_irq(dev, usb4_hi->irq, usb4_hi);
err_free_vectors:
	pci_free_irq_vectors(pdev);

	return ret;
}

static void usb4_hi_pci_remove(struct pci_dev *pdev)
{
	struct usb4_hi *usb4_hi = pci_get_drvdata(pdev);

	usb4_hi_dev_deregister(usb4_hi->usb4_dev);
	devm_free_irq(&pdev->dev, usb4_hi->irq, usb4_hi);
	pci_free_irq_vectors(pdev);
	pci_clear_master(pdev);
}

static const struct pci_device_id usb4_hi_pci_ids[] = {
	{ PCI_DEVICE_CLASS(USB4_HI_PCI_CLASS_SERIAL_USB_USB4, ~0) },
	{}
};

static struct pci_driver usb4_hi_pci_driver = {
	.name = DRV_NAME,
	.id_table = usb4_hi_pci_ids,
	.probe = usb4_hi_pci_probe,
	.remove = usb4_hi_pci_remove,
};

static int __init usb4_hi_init(void)
{
	return pci_register_driver(&usb4_hi_pci_driver);
}
module_init(usb4_hi_init);

static void __exit usb4_hi_exit(void)
{
	pci_unregister_driver(&usb4_hi_pci_driver);
}
module_exit(usb4_hi_exit);

MODULE_DESCRIPTION("USB4 PCI-based Host Interface Command Verifier Driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("1.0");
MODULE_AUTHOR("USB-IF <admin@usb.org>");
