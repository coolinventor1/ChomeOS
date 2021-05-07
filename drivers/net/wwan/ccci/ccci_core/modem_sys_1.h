/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MODEM_SYS1_H__
#define __MODEM_SYS1_H__

enum core_id {
	CORE_ID_MD = 0,
	CORE_ID_SAP = 1,
	CORE_ID_MAX
};

struct md_sys1_info {
	unsigned int	exp_id;
	spinlock_t	exp_spinlock; /* Protect exp_id containing EX events */
};

int ccci_modem_reset(struct mtk_pci_dev *mtk_dev);
int ccci_modem_init(struct mtk_pci_dev *mtk_dev);
int ccci_modem_exit(struct mtk_pci_dev *mtk_dev);

void mtk_clear_rgu_irq(struct mtk_pci_dev *mtk_dev);
int mtk_acpi_fldr_func(struct mtk_pci_dev *mtk_dev);
int mtk_acpi_pldr_func(struct mtk_pci_dev *mtk_dev);

#endif	/* __CCCI_MODEM_H__ */
