// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":pcie:%s: " fmt, __func__
#define dev_fmt(fmt) "pcie: " fmt

#include "mtk_pci.h"
#include "m8x75/mtk_pcie_mac.h"
#include "m8x75/mtk_ireg.h"

int mtk_pcie_register_ext_int_callback(struct mtk_pci_dev *mtk_dev,
				       enum pcie_int ext_int,
				       mtk_pci_intr_callback intr_callback,
				       void *param)
{
	if (!mtk_dev) {
		pr_err("Ext interrupt ID %d mtk_dev is NULL\n", ext_int);
		return -1;
	}

	if (ext_int > END_EXT_INT) {
		dev_err(&mtk_dev->pdev->dev,
			"Ext interrupt ID %d does not exist\n", ext_int);
		return -1;
	}
	if (!intr_callback) {
		dev_err(&mtk_dev->pdev->dev,
			"Ext interrupt ID %d callback is NULL\n", ext_int);
		return -1;
	}
	dev_dbg(&mtk_dev->pdev->dev, "Register ext interrupt ID %d callback 0x%p\n",
		ext_int, intr_callback);

	mtk_dev->intr_callback[ext_int] = intr_callback;
	mtk_dev->callback_param[ext_int] = param;

	return 0;
}

int mtk_pcie_register_mhccif_ext_int_callback(struct mtk_pci_dev *mtk_dev,
					      enum pcie_int ext_int, u32 bitmask,
					      mtk_pci_sw_intr_callback intr_callback,
					      void *param)
{
	int i;

	if (!mtk_dev) {
		pr_err("Ext interrupt ID %d mtk_dev is NULL\n", ext_int);
		return -1;
	}

	/* mhccif can't register to itself */
	if (ext_int == MHCCIF_INT) {
		dev_err(&mtk_dev->pdev->dev,
			"Ext interrupt shouldn't be MHCCIF_INT\n");
		return -1;
	}

	if (ext_int > END_EXT_INT) {
		dev_err(&mtk_dev->pdev->dev,
			"Ext interrupt ID %d does not exist\n", ext_int);
		return -1;
	}
	if (bitmask == 0) {
		dev_err(&mtk_dev->pdev->dev,
			"Ext interrupt ID %d register a bitmask 0\n",
			ext_int);
		return -1;
	}
	if (!intr_callback) {
		dev_err(&mtk_dev->pdev->dev,
			"Ext interrupt ID %d callback is NULL\n", ext_int);
		return -1;
	}
	for (i = 0; i <= END_EXT_INT; i++) {
		if (mtk_dev->mhccif_bitmask[i] & bitmask) {
			dev_err(&mtk_dev->pdev->dev,
				"Ext interrupt %d:%d overlaps with ext num %d:%d\n",
				ext_int, bitmask, i,
				mtk_dev->mhccif_bitmask[i]);
			return -1;
		}
	}
	dev_dbg(&mtk_dev->pdev->dev, "ID %d, bitmask %d\n", ext_int, bitmask);
	mtk_dev->mhccif_callback[ext_int] = intr_callback;
	mtk_dev->mhccif_bitmask[ext_int] = bitmask;
	mtk_dev->mhccif_callback_param[ext_int] = param;

	return 0;
}

int mtk_pcie_register_event_callback(struct mtk_pci_dev *mtk_dev,
				     mtk_pci_event_callback event_callback,
				     void *param)
{
	if (!event_callback) {
		dev_err(&mtk_dev->pdev->dev, "invalid input\n");
		return -1;
	}
	mtk_dev->event_callback = event_callback;
	mtk_dev->event_callback_param = param;

	return 0;
}

int pcie_clear_set_ext_int(struct mtk_pci_dev *mtk_dev, enum pcie_int ext_int, bool clear)
{
	if (!mtk_dev) {
		pr_err("Ext interrupt ID %d mtk_dev is NULL\n", ext_int);
		return -1;
	}

	if (unlikely(ext_int > END_EXT_INT)) {
		dev_err(&mtk_dev->pdev->dev,
			"Ext interrupt ID %d does not exist\n", ext_int);
		return -1;
	}

	mtk_clear_set_int_type(mtk_dev, ext_int, clear);

	return 0;
}

int mtk_pcie_clr_ext_int_sts(struct mtk_pci_dev *mtk_dev, enum pcie_int ext_int)
{
	if (!mtk_dev) {
		pr_err("Ext interrupt ID %d mtk_dev is NULL\n", ext_int);
		return -1;
	}

	if (unlikely(ext_int > END_EXT_INT)) {
		dev_err(&mtk_dev->pdev->dev,
			"Ext interrupt ID %d does not exist\n", ext_int);
		return -1;
	}

	if (mtk_dev->pdev->msix_enabled)
		PCIE_EXT_INT_MSIX_CLR_SET(IREG_BASE(mtk_dev), ext_int);
	else
		PCIE_EXT_INT_CLR_SET(IREG_BASE(mtk_dev), ext_int);

	/* make sure the interrupt status clear is done before upper layer carry on other process */
	mb();

	return 0;
}
