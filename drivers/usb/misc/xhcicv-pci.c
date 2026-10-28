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

#include "xhcicv.h"

#define XHCICV_BAR 0

static const char drv_name[] = "xhci-cv";

static int xhcicv_pci_init_irq(struct xhcicv *xhcicv, struct pci_dev *pdev)
{
	struct xhcicv_interrupter *ir;
	int irq = 0;
	int ret = 0;

	ret = pci_alloc_irq_vectors(pdev, 1, 1, PCI_IRQ_INTX | PCI_IRQ_MSI);
	if (ret < 0)
		return ret;

	irq = pci_irq_vector(pdev, 0);
	if (irq < 0)
		return irq;

	ir = devm_kzalloc(xhcicv->dev, sizeof(struct xhcicv_interrupter), GFP_KERNEL);
	if (!ir)
		return -ENOMEM;

	ir->irq = irq;
	ir->xhcicv = xhcicv;
	ir->ir_set = xhcicv->runtime_regs + XHCI_INTR_REG_OFFSET + (XHCI_INTR_REG_SIZE * 0);
	xhcicv->ir[0] = ir;

	dev_info(xhcicv->dev, "INTR[%d]: IRQ:%d, IR_REG:%llx", 0, irq, (uint64_t)ir->ir_set);
	ret = devm_request_irq(xhcicv->dev, irq, xhcicv_handle_irq, IRQF_SHARED, drv_name, ir);
	if (ret) {
		dev_err(xhcicv->dev, "Failed to request IRQ handler for %u", irq);
		return ret;
	}

printk("__%s %d\n", __func__, irq);
	return 0;
} 

static int asdfs_id = 0;
static int xhcicv_pci_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
	struct xhcicv *xhcicv;
	struct device *dev = &pdev->dev;
	int ret = 0;

	xhcicv = devm_kzalloc(dev, sizeof(struct xhcicv), GFP_KERNEL);
	if (!xhcicv)
		return -ENOMEM;

	xhcicv->id = asdfs_id++;
	dev_info(dev, "Device id = %d", xhcicv->id);

	xhcicv->dev = dev;
	
	xhcicv->xhc_base = pcim_iomap_region(pdev, XHCICV_BAR, drv_name);
	if (IS_ERR(xhcicv->xhc_base))
		return PTR_ERR(xhcicv->xhc_base);

/*	ret = pcim_iomap_regions(pdev, 1 << 0, drv_name);
	if (ret)
		return ret;
	xhcicv->xhc_base = pcim_iomap_table(pdev)[XHCICV_BAR];
	if (IS_ERR(xhcicv->xhc_base))
		return PTR_ERR(xhcicv->xhc_base);*/

	ret = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(64));
	if (ret)
		return ret;

	ret = xhcicv_init(xhcicv, xhcicv->id);
	if (ret)
		return ret;

	ret = xhcicv_pci_init_irq(xhcicv, pdev);
	if (ret) {
		dev_err(dev, "Failed to Initialize IRQs");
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
	devm_free_irq(&pdev->dev, xhcicv->ir[0]->irq, xhcicv->ir[0]);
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
