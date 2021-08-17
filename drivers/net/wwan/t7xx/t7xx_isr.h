/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __T7XX_ISR_H__
#define __T7XX_ISR_H__

#include "t7xx_pci.h"
#include "t7xx_reg.h"

#define D2H_SW_INT_MASK (D2H_INT_EXCEPTION_INIT |		\
			 D2H_INT_EXCEPTION_INIT_DONE |		\
			 D2H_INT_EXCEPTION_CLEARQ_DONE |	\
			 D2H_INT_EXCEPTION_ALLQ_RESET |		\
			 D2H_INT_PORT_ENUM |			\
			 D2H_INT_ASYNC_MD_HK)

#define IRQ_DEV_NAME_BUFF_LEN	64

/* struct mtk_pci_isr_res - stores MSIX entry’s to check which MSIX entry triggers the interrupt
 * @mtk_dev: main t7xx device structure
 * @isr_vector: used to identify callbacks for interrupts
 * @irq_descr: irq description
 */
struct mtk_pci_isr_res {
	struct mtk_pci_dev *mtk_dev;
	int isr_vector;
	char irq_descr[IRQ_DEV_NAME_BUFF_LEN];
};

int mtk_interrupt_init(struct mtk_pci_dev *mtk_dev);
void mhccif_mask_set(struct mtk_pci_dev *mtk_dev, u32 val);
void mhccif_mask_clr(struct mtk_pci_dev *mtk_dev, u32 val);
u32 mhccif_mask_get(struct mtk_pci_dev *mtk_dev);
void mhccif_init(struct mtk_pci_dev *mtk_dev);
u32 mhccif_read_sw_int_sts(struct mtk_pci_dev *mtk_dev);
void mhccif_h2d_swint_trigger(struct mtk_pci_dev *mtk_dev, u32 channel);

#endif /*__T7XX_ISR_H__ */
