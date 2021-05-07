/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef _MTK_ISR_H_
#define _MTK_ISR_H_

#define MTK_IRQ_COUNT		32
#define MTK_IRQ_MSIX_MIN_COUNT	2

struct mtk_pci_isr_res {
	struct mtk_pci_dev *mtk_dev;
	int isr_vector;
	int irq;
	irqreturn_t	(*isr)(int irq, void *res);
	char	irq_descr[64];
};

struct mtk_pci_isr_res *pci_isr_alloc_table(int msi_count);
irqreturn_t mtk_pcie_irq(int irq, void *res);
void pcie_isr_service_task(struct work_struct *work);
void pcie_schedule_isr_service_task(struct mtk_pci_dev *mtk_dev);

#endif /*_MTK_ISR_H_*/
