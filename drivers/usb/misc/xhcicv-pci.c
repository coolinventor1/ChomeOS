// SPDX-License-Identifier: (GPL-2.0+)
/*
 * XHCI Compliance Driver - Platform device handling
 *
 * Copyright (C) 2026 USB-IF
 * Author: USB-IF <admin@usb.org>
 */

#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/fs.h>
#include <linux/dma-mapping.h>
#include <linux/interrupt.h>
#include <linux/pci.h>
#include <linux/bitfield.h>

#include "xhcicv.h"

#define XHCICV_BAR 0

static const char drv_name[] = "xhcicv";

static int xhcicv_pci_init_irq(struct xhcicv *xhcicv, struct pci_dev *pdev)
{
	struct xhcicv_interrupter *ir;
	u32 max_intrs;
	int nvec;
	int ret;

	/* One vector per interrupter: the vector index is the interrupter number */
	max_intrs = FIELD_GET(HCS_MAX_INTRS, readl(xhcicv->cap_regs + HCSPARAMS1_REG_OFFSET));
	max_intrs = min_t(u32, max_intrs, XHCI_MAX_INTR);

	nvec = pci_alloc_irq_vectors(pdev, 1, max_intrs, PCI_IRQ_ALL_TYPES);
	if (nvec < 0) {
		return nvec;
	}

	for (int i = 0; i < nvec; i++) {
		ir = devm_kzalloc(xhcicv->dev, sizeof(*ir), GFP_KERNEL);

		if (!ir) {
			return -ENOMEM;
		}

		ir->irq = pci_irq_vector(pdev, i);
		ir->index = i;
		ir->xhcicv = xhcicv;
		ir->ir_set = xhcicv->runtime_regs + XHCI_INTR_REG_OFFSET + (XHCI_INTR_REG_SIZE * i);

		ret = devm_request_irq(xhcicv->dev, ir->irq, xhcicv_handle_irq, IRQF_SHARED, drv_name, ir);
		if (ret) {
				dev_err(xhcicv->dev, "Failed to request IRQ handler for %d", ir->irq);
				return ret;
		}

		xhcicv->ir[i] = ir;
	}

	return 0;
} 

static int xhcicv_pci_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
	struct xhcicv *xhcicv;
	const char *dev_name;
	struct device *dev = &pdev->dev;
	int ret = 0;

	xhcicv = devm_kzalloc(dev, sizeof(struct xhcicv), GFP_KERNEL);
	if (!xhcicv)
		return -ENOMEM;

	xhcicv->dev = dev;
	xhcicv->xhc_base = pcim_iomap_region(pdev, XHCICV_BAR, drv_name);
	if (IS_ERR(xhcicv->xhc_base))
		return PTR_ERR(xhcicv->xhc_base);

	ret = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(64));
	if (ret)
		return ret;

	dev_name = devm_kasprintf(dev, GFP_KERNEL, "%s_%04x:%02x:%02x.%x",
				  drv_name, pci_domain_nr(pdev->bus), pdev->bus->number,
				  PCI_SLOT(pdev->devfn), PCI_FUNC(pdev->devfn));

	ret = xhcicv_init(xhcicv, dev_name);
	if (ret)
		return ret;

	ret = xhcicv_pci_init_irq(xhcicv, pdev);
	if (ret) {
		dev_err(dev, "Failed to Initialize IRQs");
		xhcicv_exit(xhcicv);
		return ret;
	}

	pci_set_master(pdev);
	pci_set_drvdata(pdev, xhcicv);
	pci_set_power_state(pdev, PCI_D0);

	return 0;
}

static void xhcicv_pci_remove(struct pci_dev *pdev)
{
	struct xhcicv *xhcicv = pci_get_drvdata(pdev);

	xhcicv_exit(xhcicv);
	for (int i = 0; i < XHCI_MAX_INTR && xhcicv->ir[i]; i++) {
		devm_free_irq(&pdev->dev, xhcicv->ir[i]->irq, xhcicv->ir[i]);
	}
	pci_free_irq_vectors(pdev);
	pci_clear_master(pdev);
}

static const struct pci_device_id xhcicv_pci_ids[] = {
	{ PCI_DEVICE_CLASS(PCI_CLASS_SERIAL_USB_XHCI, ~0), },
	{ }
};

static struct pci_driver xhci_cv_pci_driver = {
	.name     = drv_name,
	.id_table = xhcicv_pci_ids,
	.probe    = xhcicv_pci_probe,
	.remove   = xhcicv_pci_remove,
};

module_pci_driver(xhci_cv_pci_driver);

MODULE_DESCRIPTION("xHCI Compliance Platform Host Controller Driver");
MODULE_LICENSE("GPL");
