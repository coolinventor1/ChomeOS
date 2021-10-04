// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/delay.h>
#include <linux/device.h>
#include <linux/iopoll.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/spinlock.h>

#include "t7xx_mhccif.h"
#include "t7xx_modem_ops.h"
#include "t7xx_pci.h"
#include "t7xx_pcie_mac.h"
#include "t7xx_skb_util.h"

#define RT_IDLE_DELAY 20
#define PM_ACK_TIMEOUT 1500
#define PM_RESOURCE_POLL_TIMEOUT 10000
#define PM_RESOURCE_POLL_STEP 100

#define MTK_IRQ_COUNT 8

static int mtk_pcie_bar_init(struct mtk_pci_dev *mtk_dev)
{
	struct device *dev = &mtk_dev->pdev->dev;
	unsigned long res_0_start, res_0_len;
	unsigned long res_2_start, res_2_len;

	res_0_start = pci_resource_start(mtk_dev->pdev, 0);
	res_0_len = pci_resource_len(mtk_dev->pdev, 0);
	res_2_start = pci_resource_start(mtk_dev->pdev, 2);
	res_2_len = pci_resource_len(mtk_dev->pdev, 2);

	if (!devm_request_mem_region(dev, res_0_start, res_0_len, dev->driver->name)) {
		dev_err(dev, "BAR0 already in use\n");
		return -EBUSY;
	}

	IREG_BASE(mtk_dev) = devm_ioremap(dev, res_0_start, res_0_len);
	if (!IREG_BASE(mtk_dev)) {
		dev_err(dev, "error mapping memory for BAR0\n");
		return -ENOMEM;
	}

	if (!devm_request_mem_region(dev, res_2_start, res_2_len, dev->driver->name)) {
		dev_err(dev, "BAR2 already in use\n");
		return -EBUSY;
	}

	mtk_dev->base_addr.pcie_ext_reg_base = devm_ioremap(dev, res_2_start, res_2_len);
	if (!mtk_dev->base_addr.pcie_ext_reg_base) {
		dev_err(dev, "error mapping memory for BAR2\n");
		return -ENOMEM;
	}

	return 0;
}

static int mtk_request_irq(struct pci_dev *pdev)
{
	struct mtk_pci_dev *mtk_dev = pci_get_drvdata(pdev);
	int ret, i;

	for (i = 0; i < MTK_IRQ_COUNT; i++) {
		const char *irq_descr;

		if (!mtk_dev->intr_handler[i])
			continue;
		irq_descr = devm_kasprintf(&pdev->dev, GFP_KERNEL, "%s_%d", pdev->driver->name, i);
		if (!irq_descr)
			return -ENOMEM;

		ret = request_threaded_irq(pci_irq_vector(pdev, i), mtk_dev->intr_handler[i],
					   mtk_dev->intr_thread[i], IRQF_SHARED, irq_descr,
					   mtk_dev->callback_param[i]);
		if (ret) {
			dev_err(&pdev->dev, "failed to request_irq %d: int num %d: %d\n",
				pci_irq_vector(pdev, i), i, ret);
			while (i--) {
				if (!mtk_dev->intr_handler[i])
					continue;
				free_irq(pci_irq_vector(pdev, i), mtk_dev->callback_param[i]);
			}
			return ret;
		}
	}

	return 0;
}

static int mtk_setup_msix(struct mtk_pci_dev *mtk_dev)
{
	int ret;

	ret = pci_alloc_irq_vectors(mtk_dev->pdev, MTK_IRQ_COUNT, MTK_IRQ_COUNT, PCI_IRQ_MSIX);
	if (ret < 0) {
		dev_err(&mtk_dev->pdev->dev, "failed to allocate MSI-X entry, errno %d\n", ret);
		return ret;
	}

	ret = mtk_request_irq(mtk_dev->pdev);
	if (ret) {
		pci_free_irq_vectors(mtk_dev->pdev);
		return ret;
	}

	/* Set MSIX merge config */
	mtk_pcie_mac_msix_cfg(mtk_dev, MTK_IRQ_COUNT);
	return 0;
}

static int mtk_interrupt_init(struct mtk_pci_dev *mtk_dev)
{
	int ret, i;

	if (!mtk_dev->pdev->msix_cap)
		return -EINVAL;

	ret = mtk_setup_msix(mtk_dev);
	if (ret)
		return ret;

	/* let the IPs enable interrupts when they are ready */
	for (i = EXT_INT_START; i < EXT_INT_START + TOTAL_EXT_INT; i++)
		PCIE_MAC_MSIX_MSK_SET(mtk_dev, i);

	return 0;
}

static inline void mtk_pci_infracfg_ao_calc(struct mtk_pci_dev *mtk_dev)
{
	mtk_dev->base_addr.infracfg_ao_base = mtk_dev->base_addr.pcie_ext_reg_base +
					      INFRACFG_AO_DEV_CHIP -
					      mtk_dev->base_addr.pcie_dev_reg_trsl_addr;
}

static void mtk_pci_bridge_configure(struct mtk_pci_dev *mtk_dev, struct pci_dev *pdev)
{
	struct pci_dev *bridge;
	int dpc_cap;
	u16 ctl;

	/* check hotplug capability */
	bridge = pci_upstream_bridge(pdev);
	if (!bridge) {
		dev_err(&pdev->dev, "Bridge is not found\n");
		return;
	}

	/* disable dpc capability */
	dpc_cap = pci_find_ext_capability(bridge, PCI_EXT_CAP_ID_DPC);
	if (dpc_cap) {
		pci_read_config_word(bridge, dpc_cap + PCI_EXP_DPC_CTL, &ctl);
		ctl &= ~(PCI_EXP_DPC_CTL_INT_EN | PCI_EXP_DPC_CTL_EN_FATAL |
			 PCI_EXP_DPC_CTL_EN_NONFATAL);
		pci_write_config_word(bridge, dpc_cap + PCI_EXP_DPC_CTL, ctl);
	}
}

static void mtk_pci_configure_ltr(struct pci_dev *pdev)
{
#ifdef CONFIG_PCIEASPM
	struct pci_dev *bridge;
	u32 cap, ctl;

	if (!pci_is_pcie(pdev))
		return;

	pcie_capability_read_dword(pdev, PCI_EXP_DEVCAP2, &cap);
	if (!(cap & PCI_EXP_DEVCAP2_LTR))
		return;

	bridge = pci_upstream_bridge(pdev);
	if (!bridge) {
		dev_err(&pdev->dev, "Bridge is not found\n");
		return;
	}
	/* re-configure bridge ltr to satisfy remove-rescan case */
	if (bridge->ltr_path == 1) {
		pcie_capability_read_dword(bridge, PCI_EXP_DEVCTL2, &ctl);
		if (!(ctl & PCI_EXP_DEVCTL2_LTR_EN))
			pcie_capability_set_word(bridge, PCI_EXP_DEVCTL2,
						 PCI_EXP_DEVCTL2_LTR_EN);
	}

	/* re-configure device ltr to satisfy remove-rescan case */
	if (pdev->ltr_path == 1) {
		pcie_capability_clear_word(pdev, PCI_EXP_DEVCTL2,
					   PCI_EXP_DEVCTL2_LTR_EN);
		pcie_capability_set_word(pdev, PCI_EXP_DEVCTL2,
					 PCI_EXP_DEVCTL2_LTR_EN);
	}
#endif
}

static int mtk_pci_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
	struct mtk_pci_dev *mtk_dev;
	int ret;

	mtk_dev = devm_kzalloc(&pdev->dev, sizeof(*mtk_dev), GFP_KERNEL);
	if (!mtk_dev)
		return -ENOMEM;

	dev_set_drvdata(&pdev->dev, mtk_dev);
	mtk_pci_bridge_configure(mtk_dev, pdev);
	ret = pcim_enable_device(pdev);
	if (ret)
		return ret;

	if (!pdev->irq) {
		dev_err(&pdev->dev, "No irq\n");
		return -EINVAL;
	}

	ret = pci_set_dma_mask(pdev, DMA_BIT_MASK(64));
	if (ret) {
		ret = pci_set_dma_mask(pdev, DMA_BIT_MASK(32));
		if (ret) {
			dev_err(&pdev->dev, "couldn't set PCI DMA mask %d\n", ret);
			return ret;
		}
	}
	ret = pci_set_consistent_dma_mask(pdev, DMA_BIT_MASK(64));
	if (ret) {
		ret = pci_set_consistent_dma_mask(pdev, DMA_BIT_MASK(32));
		if (ret) {
			dev_err(&pdev->dev, "couldn't set consistent PCI DMA mask %d\n", ret);
			return ret;
		}
	}
	mtk_dev->pdev = pdev;

	ret = mtk_pcie_bar_init(mtk_dev);
	if (ret)
		return ret;

	mtk_pcie_mac_atr_init(mtk_dev);
	mtk_pci_infracfg_ao_calc(mtk_dev);
	mhccif_init(mtk_dev);

	ret = ccci_modem_init(mtk_dev);
	if (ret)
		return ret;

	mtk_pcie_mac_interrupts_dis(mtk_dev);
	ret = mtk_interrupt_init(mtk_dev);
	if (ret)
		return ret;

	mtk_pcie_mac_set_int(mtk_dev, MHCCIF_INT);
	mtk_pcie_mac_interrupts_en(mtk_dev);
	pci_set_master(pdev);

	mtk_pci_configure_ltr(pdev);
	return 0;
}

static void mtk_pci_remove(struct pci_dev *pdev)
{
	struct mtk_pci_dev *mtk_dev = pci_get_drvdata(pdev);
	int i;

	ccci_modem_exit(mtk_dev);

	for (i = 0; i < MTK_IRQ_COUNT; i++) {
		if (!mtk_dev->intr_handler[i])
			continue;
		free_irq(pci_irq_vector(pdev, i), mtk_dev->callback_param[i]);
	}

	pci_free_irq_vectors(mtk_dev->pdev);
}

static const struct pci_device_id t7xx_pci_table[] = {
	{ PCI_DEVICE(PCI_VENDOR_ID_MEDIATEK, 0x4d75) },
	{ }
};
MODULE_DEVICE_TABLE(pci, t7xx_pci_table);

static struct pci_driver mtk_pci_driver = {
	.name = "mtk_t7xx",
	.id_table = t7xx_pci_table,
	.probe = mtk_pci_probe,
	.remove = mtk_pci_remove,
};

static int __init mtk_pci_init(void)
{
	int ret;

	ret = ccci_skb_pool_alloc();
	if (ret)
		return ret;

	ret = pci_register_driver(&mtk_pci_driver);
	if (ret)
		ccci_skb_pool_free();

	return ret;
}
module_init(mtk_pci_init);

static void __exit mtk_pci_cleanup(void)
{
	pci_unregister_driver(&mtk_pci_driver);
	ccci_skb_pool_free();
}
module_exit(mtk_pci_cleanup);

MODULE_AUTHOR("MediaTek Inc");
MODULE_DESCRIPTION("MediaTek PCIe 5G WWAN modem T7XX driver");
MODULE_LICENSE("GPL");
