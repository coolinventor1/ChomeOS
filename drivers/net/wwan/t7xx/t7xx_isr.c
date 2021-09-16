// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/completion.h>
#include <linux/pci.h>

#include "t7xx_isr.h"
#include "t7xx_modem_ops.h"
#include "t7xx_pci.h"
#include "t7xx_pci_ats.h"

static int mtk_request_irq(struct pci_dev *pdev)
{
	struct mtk_pci_dev *mtk_dev = pci_get_drvdata(pdev);
	int ret, i;

	for (i = 0; i < MTK_IRQ_COUNT; i++) {
		const char *irq_descr;

		if (!mtk_dev->intr_handler[i])
			continue;
		irq_descr = devm_kasprintf(&pdev->dev, GFP_KERNEL, "%s_%d", pdev->driver->name, i);
		ret = devm_request_threaded_irq(&pdev->dev, pci_irq_vector(pdev, i),
						mtk_dev->intr_handler[i],
						mtk_dev->intr_thread[i],
						IRQF_SHARED, irq_descr,
						mtk_dev->callback_param[i]);
		if (ret) {
			dev_err(&pdev->dev, "failed to request_irq %d: int num %d: %d\n",
				pci_irq_vector(pdev, i), i, ret);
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
		dev_err(&mtk_dev->pdev->dev,
			"failed to allocate MSI-X entry, errno %d\n", ret);
		return ret;
	}

	ret = mtk_request_irq(mtk_dev->pdev);
	if (ret) {
		pci_free_irq_vectors(mtk_dev->pdev);
		return ret;
	}

	/* Set MSIX merge config */
	mtk_msix_ctrl_cfg(mtk_dev);
	return 0;
}

static void mtk_pcie_clear_mhccif_int(struct mtk_pci_dev *mtk_dev, u32 reg)
{
	void __iomem *mhccif_pbase = mtk_dev->base_addr.mhccif_rc_base;

	/* Clear level 2 interrupt */
	iowrite32(reg, mhccif_pbase + REG_EP2RC_SW_INT_ACK);

	/* Read back to ensure write is done */
	mhccif_read_sw_int_sts(mtk_dev);

	/* Clear level 1 interrupt */
	mtk_clear_int_status(mtk_dev, MHCCIF_INT);
}

static irqreturn_t mhccif_isr_thread(int irq, void *data)
{
	struct mtk_pci_dev *mtk_dev = data;
	u32 int_sts;

	/* Use 1*4 bits to avoid low power bits*/
	iowrite32(L1_1_DISABLE_BIT(1) | L1_2_DISABLE_BIT(1),
		  IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_SET_0);

	int_sts = mhccif_read_sw_int_sts(mtk_dev);
	if (int_sts & mtk_dev->mhccif_bitmask)
		mtk_pci_mhccif_isr(mtk_dev);

	/* Clear 2 & 1 level interrupts */
	mtk_pcie_clear_mhccif_int(mtk_dev, int_sts);

	if (int_sts & D2H_INT_DS_LOCK_ACK)
		complete_all(&mtk_dev->l_res_acquire);
	if (int_sts & D2H_INT_SUSPEND_ACK)
		complete(&mtk_dev->pm_suspend_ack);
	if (int_sts & D2H_INT_RESUME_ACK)
		complete(&mtk_dev->pm_resume_ack);
	if (int_sts & D2H_INT_SUSPEND_ACK_AP)
		complete(&mtk_dev->pm_suspend_ack_sap);
	if (int_sts & D2H_INT_RESUME_ACK_AP)
		complete(&mtk_dev->pm_resume_ack_sap);

	/* Use the 1 bits to avoid low power bits */
	iowrite32(L1_DISABLE_BIT(1), IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_CLR_0);

	int_sts = mhccif_read_sw_int_sts(mtk_dev);
	if (!int_sts)
		iowrite32(L1_1_DISABLE_BIT(1) | L1_2_DISABLE_BIT(1),
			  IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_CLR_0);

	/* Enable corresponding interrupt */
	mtk_clear_set_int_type(mtk_dev, MHCCIF_INT, false);
	return IRQ_HANDLED;
}

int mtk_interrupt_init(struct mtk_pci_dev *mtk_dev)
{
	int ret, i;

	if (!mtk_dev->pdev->msix_cap)
		return -EINVAL;

	ret = mtk_setup_msix(mtk_dev);
	if (ret)
		return ret;

	/* let the IPs enable interrupts when they are ready */
	for (i = EXT_INT_START; i < EXT_INT_START + TOTAL_EXT_INT; i++)
		PCIE_MSIX_MSK_SET(mtk_dev, i);

	return 0;
}

u32 mhccif_read_sw_int_sts(struct mtk_pci_dev *mtk_dev)
{
	return ioread32(mtk_dev->base_addr.mhccif_rc_base + REG_EP2RC_SW_INT_STS);
}

void mhccif_mask_set(struct mtk_pci_dev *mtk_dev, u32 val)
{
	iowrite32(val, mtk_dev->base_addr.mhccif_rc_base + REG_EP2RC_SW_INT_EAP_MASK_SET);
}

void mhccif_mask_clr(struct mtk_pci_dev *mtk_dev, u32 val)
{
	iowrite32(val, mtk_dev->base_addr.mhccif_rc_base + REG_EP2RC_SW_INT_EAP_MASK_CLR);
}

u32 mhccif_mask_get(struct mtk_pci_dev *mtk_dev)
{
	/* mtk_dev is validated in calling function */

	return ioread32(mtk_dev->base_addr.mhccif_rc_base + REG_EP2RC_SW_INT_EAP_MASK);
}

static void mhccif_update_reg_trsl_addr(struct mtk_pci_dev *mtk_dev)
{
	mtk_dev->base_addr.mhccif_rc_base =
		mtk_dev->base_addr.pcie_ext_reg_base +
		MHCCIF_RC_DEV_BASE - mtk_dev->base_addr.pcie_dev_reg_trsl_addr;
	mtk_dev->base_addr.mhccif_ep_base =
		mtk_dev->base_addr.pcie_ext_reg_base +
		MHCCIF_EP_DEV_BASE - mtk_dev->base_addr.pcie_dev_reg_trsl_addr;
}

static irqreturn_t mhccif_isr_handler(int irq, void *data)
{
	return IRQ_WAKE_THREAD;
}

void mhccif_init(struct mtk_pci_dev *mtk_dev)
{
	mhccif_update_reg_trsl_addr(mtk_dev);

	/* Register MHCCHIF int handler to handle */
	mtk_dev->intr_handler[MHCCIF_INT] = mhccif_isr_handler;
	mtk_dev->intr_thread[MHCCIF_INT] = mhccif_isr_thread;
	mtk_dev->callback_param[MHCCIF_INT] = mtk_dev;
}

void mhccif_h2d_swint_trigger(struct mtk_pci_dev *mtk_dev, u32 channel)
{
	void __iomem *mhccif_pbase = mtk_dev->base_addr.mhccif_rc_base;

	iowrite32(BIT(channel), mhccif_pbase + REG_RC2EP_SW_BSY);
	iowrite32(channel, mhccif_pbase + REG_RC2EP_SW_TCHNUM);
}
