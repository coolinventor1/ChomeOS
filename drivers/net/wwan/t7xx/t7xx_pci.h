/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __T7XX_PCI_H__
#define __T7XX_PCI_H__

#include <linux/pci.h>

#include "t7xx_reg.h"

#define MSIX_MSK_SET_ALL	GENMASK(31, 24)

struct mtk_addr_base {
	void __iomem *pcie_mac_ireg_base; /* PCIe MAC register base */
	void __iomem *pcie_ext_reg_base; /* ext reg base */
	u32 pcie_dev_reg_trsl_addr;
	void __iomem *infracfg_ao_base; /* host view infra ao base */
	void __iomem *mhccif_rc_base; /* host view of mhccif rc base addr */
	void __iomem *mhccif_ep_base; /* host view of mhccif ep base addr */
};

typedef irqreturn_t (*mtk_intr_callback)(int irq, void *param);

struct mtk_pci_dev {
	mtk_intr_callback	intr_handler[TOTAL_EXT_INT];
	mtk_intr_callback	intr_thread[TOTAL_EXT_INT];
	void			*callback_param[TOTAL_EXT_INT];
	u32			mhccif_bitmask;
	struct pci_dev		*pdev;
	struct mtk_addr_base	base_addr;
	struct ccci_modem	*md;

	struct ccmni_ctl_block	*ccmni_ctlb;
	atomic_t		rgu_pci_irq_en;
};

#endif /* __T7XX_PCI_H__ */
