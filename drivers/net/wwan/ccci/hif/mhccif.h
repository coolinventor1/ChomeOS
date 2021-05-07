/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MHCCIF_H__
#define __MHCCIF_H__

#include "mhccif_reg.h"

#define MHCCIF_INT_CH_NUMBER	32

/* MHCCIF Channel number, host to device */
#define MHCCIF_H2D_INT_EXCEPT_ACK		1
#define MHCCIF_H2D_INT_EXCEPT_CLEARQ_ACK	2
#define MHCCIF_H2D_INT_PCIE_DS_LOCK		3 /* PCIE PM */
#define MHCCIF_H2D_RESERVED_FOR_CLDMA0		4
#define MHCCIF_H2D_RESERVED_FOR_CLDMA1		5
#define MHCCIF_H2D_RESERVED_FOR_CLDMA3		6
#define MHCCIF_H2D_RESERVED_FOR_CLDMA2		7
#define MHCCIF_H2D_RESERVED_FOR_DPMAIF		8
#define MHCCIF_H2D_INT_PCIE_PM_SUSPEND_REQ	9
#define MHCCIF_H2D_INT_PCIE_PM_RESUME_REQ	10
#define MHCCIF_H2D_INT_PCIE_PM_SUSPEND_REQ_AP	11
#define MHCCIF_H2D_INT_PCIE_PM_RESUME_REQ_AP	12
#define MHCCIF_H2D_INT_DEVICE_RESET		13
#define MHCCIF_H2D_INT_DRM_DISABLE_AP		14

/* MHCCIF Channel bit, device to host */
#define MHCCIF_D2H_INT_PCIE_DS_LOCK_ACK		BIT(0)
#define MHCCIF_D2H_INT_EXCEPT_INIT		BIT(1)
#define MHCCIF_D2H_INT_EXCEPT_INIT_DONE		BIT(2)
#define MHCCIF_D2H_INT_EXCEPT_CLEARQ_DONE	BIT(3)
#define MHCCIF_D2H_INT_EXCEPT_ALLQ_RESET	BIT(4)
#define MHCCIF_BOOT_FLOW_SYNC			BIT(5)
/* PCIE/PM */
#define MHCCIF_D2H_RESERVED_FOR_CLDMA0		BIT(6)
#define MHCCIF_D2H_RESERVED_FOR_CLDMA1		BIT(7)
#define MHCCIF_D2H_RESERVED_FOR_CLDMA3		BIT(8)
#define MHCCIF_D2H_RESERVED_FOR_CLDMA0_2	BIT(9)
#define MHCCIF_D2H_RESERVED_FOR_DPMAIF		BIT(10)
#define MHCCIF_D2H_INT_PCIE_PM_SUSPEND_ACK	BIT(11)
#define MHCCIF_D2H_INT_PCIE_PM_RESUME_ACK	BIT(12)
#define MHCCIF_D2H_INT_PCIE_PM_SUSPEND_ACK_AP	BIT(13)
#define MHCCIF_D2H_INT_PCIE_PM_RESUME_ACK_AP	BIT(14)
#define MHCCIF_D2H_INT_ASYNC_HS_NOTIFY_SAP	BIT(15)
#define MHCCIF_D2H_INT_ASYNC_HS_NOTIFY_MD	BIT(16)

void mhccif_mask_set(struct mtk_pci_dev *mtk_dev, u32 val);
void mhccif_mask_clr(struct mtk_pci_dev *mtk_dev, u32 val);
u32 mhccif_mask_get(struct mtk_pci_dev *mtk_dev);
void mhccif_init(void *param);
void mhccif_deinit(void *param);
void mtk_pcie_clear_mhccif_int(struct mtk_pci_dev *mtk_dev, u32 reg);
int mhccif_read_sw_int_sts(struct mtk_pci_dev *mtk_dev, u32 *reg);
void mhccif_rc2ep_swint_trigger(struct mtk_pci_dev *mtk_dev, u32 channel);

#endif /*__MHCCIF_H__*/
