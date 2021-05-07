// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":mhccif:%s: " fmt, __func__
#define dev_fmt(fmt) "mhccif: " fmt

#include "../mtk_pci.h"
#include "../mtk_isr.h"
#include "../m8x75/mtk_ireg.h"
#include "mhccif_reg.h"
#include "mhccif.h"

int mhccif_read_sw_int_sts(struct mtk_pci_dev *mtk_dev, u32 *reg)
{
	if (!mtk_dev) {
		pr_err("input NULL pointer mtk_dev\n");
		return -1;
	}

	*reg = ioread32(mtk_dev->base_addr.mhccif_rc_base + REG_EP2RC_SW_INT_STS);

	if ((mtk_dev->pdev->current_state == PCI_D3hot ||
	     mtk_dev->pdev->current_state == PCI_D3cold) && (*reg == 0xFFFFFFFF)) {
		dev_err(&mtk_dev->pdev->dev, "Invalid SW_INT_STS\n");
		return -1;
	}

	return 0;
}

void mhccif_mask_set(struct mtk_pci_dev *mtk_dev, u32 val)
{
	if (!mtk_dev) {
		pr_err("input NULL pointer mtk_dev\n");
		return;
	}

	dev_dbg(&mtk_dev->pdev->dev, "MHCCIF D2H mask set 0x%x\n", val);
	iowrite32(val, mtk_dev->base_addr.mhccif_rc_base + REG_EP2RC_SW_INT_EAP_MASK_SET);
}

void mhccif_mask_clr(struct mtk_pci_dev *mtk_dev, u32 val)
{
	if (!mtk_dev) {
		pr_err("input NULL pointer mtk_dev\n");
		return;
	}

	dev_dbg(&mtk_dev->pdev->dev, "MHCCIF D2H mask clear 0x%x\n", val);
	iowrite32(val, mtk_dev->base_addr.mhccif_rc_base + REG_EP2RC_SW_INT_EAP_MASK_CLR);
}

u32 mhccif_mask_get(struct mtk_pci_dev *mtk_dev)
{
	/* mtk_dev is validated in calling function */

	return ioread32(mtk_dev->base_addr.mhccif_rc_base + REG_EP2RC_SW_INT_EAP_MASK);
}

static void mhccif_update_reg_trsl_addr(struct mtk_pci_dev *mtk_dev)
{
	if (!mtk_dev) {
		pr_err("Fatal error:input NULL pointer mtk_dev\n");
		return;
	}

	mtk_dev->base_addr.mhccif_rc_base =
		mtk_dev->base_addr.pcie_ext_reg_base +
		MHCCIF_RC_DEV_BASE - mtk_dev->base_addr.pcie_dev_reg_trsl_addr;
	mtk_dev->base_addr.mhccif_ep_base =
		mtk_dev->base_addr.pcie_ext_reg_base +
		MHCCIF_EP_DEV_BASE - mtk_dev->base_addr.pcie_dev_reg_trsl_addr;

	dev_dbg(&mtk_dev->pdev->dev, "MHCCIF_RC_BASE 0x%p(0x%p + 0x%x -0x%x)\n",
		mtk_dev->base_addr.mhccif_rc_base,
		mtk_dev->base_addr.pcie_ext_reg_base,
		MHCCIF_RC_DEV_BASE,
		mtk_dev->base_addr.pcie_dev_reg_trsl_addr);
}

static int mhccif_int_callback(void *param)
{
	struct mtk_pci_dev *mtk_dev = param;

	dev_dbg(&mtk_dev->pdev->dev, "MHCCIF AT interrupt callback\n");

	set_bit(PCIE_EP2RC_SW_INT, mtk_dev->state);

	pcie_schedule_isr_service_task(mtk_dev);

	return 0;
}

void mhccif_init(void *param)
{
	struct mtk_pci_dev *mtk_dev;

	mtk_dev = (struct mtk_pci_dev *)param;
	dev_dbg(&mtk_dev->pdev->dev, "MHCCIF init\n");

	mhccif_update_reg_trsl_addr(mtk_dev);

	/* Register MHCCHIF int handler to handle */
	mtk_dev->intr_callback[MHCCIF_INT] = mhccif_int_callback;
	mtk_dev->callback_param[MHCCIF_INT] = mtk_dev;
}

void mhccif_deinit(void *param)
{
	pr_debug("MHCCIF deinit callback\n");
}

void mtk_pcie_clear_mhccif_int(struct mtk_pci_dev *mtk_dev, u32 reg)
{
	void __iomem *mhccif_pbase;
	u32 temp_reg = 0;
	void __iomem *pbase;

	if (!mtk_dev) {
		pr_err("Input NULL pointer mtk_dev\n");
		return;
	}

	pbase = IREG_BASE(mtk_dev);
	mhccif_pbase = mtk_dev->base_addr.mhccif_rc_base;

	dev_dbg(&mtk_dev->pdev->dev, "MHCCIF ack for %x\n", reg);

	/* Clear level 2 interrupt */
	iowrite32(reg, mhccif_pbase + REG_EP2RC_SW_INT_ACK);

	/* Read back to ensure write is done */
	if (mhccif_read_sw_int_sts(mtk_dev, &temp_reg))
		dev_err(&mtk_dev->pdev->dev, "ERROR: mhccif cannot read register!\n");
	else if (temp_reg)
		dev_dbg(&mtk_dev->pdev->dev,
			"MHCCIF reg=0x%x, possible new MHCCIF interrupt\n",
			temp_reg);
	else
		dev_dbg(&mtk_dev->pdev->dev, "MHCCIF Successfully ack for 0x%x\n", reg);

	/* Clear level 1 interrupt */
	if (mtk_dev->pdev->msix_enabled) {
		PCIE_EXT_INT_MSIX_CLR_SET(pbase, MHCCIF_INT);
	} else {
		union int_hst istat = (union int_hst)(ioread32(pbase + ISTAT_HST));

		istat.bits.MHCCIF_INT = 1;
		iowrite32(istat.raw, pbase + ISTAT_HST);
	}
}

void mhccif_rc2ep_swint_trigger(struct mtk_pci_dev *mtk_dev, u32 channel)
{
	void __iomem *mhccif_pbase;

	if (!mtk_dev) {
		pr_err("Fatal error:input NULL pointer mtk_dev\n");
		return;
	}

	mhccif_pbase = mtk_dev->base_addr.mhccif_rc_base;

	iowrite32(BIT(channel), mhccif_pbase + REG_RC2EP_SW_BSY);
	iowrite32(channel, mhccif_pbase + REG_RC2EP_SW_TCHNUM);
}
