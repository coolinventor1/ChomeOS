/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __T7XX_MODEM_OPS_H__
#define __T7XX_MODEM_OPS_H__

#include <linux/bits.h>
#include <linux/pci.h>
#include <linux/spinlock.h>

#include "t7xx_dev.h"
#include "t7xx_modem_ops.h"

#define RT_ID_MD_PORT_ENUM 0
#define FEATURE_COUNT 64
#define MD_FEATURE_QUERY_PATTERN 0x49434343

enum ccci_feature_support_type {
	CCCI_FEATURE_NOT_EXIST,
	CCCI_FEATURE_NOT_SUPPORT,
	CCCI_FEATURE_MUST_SUPPORT,
	CCCI_FEATURE_OPTIONAL_SUPPORT,
	CCCI_FEATURE_SUPPORT_BACKWARD_COMPAT,
};

#define FEATURE_VER GENMASK(7, 4)
#define FEATURE_MSK GENMASK(3, 0)

enum hif_ex_stage {
	HIF_EX_INIT = 0,	/* interrupt */
	HIF_EX_ACK,		/* AP->MD */
	HIF_EX_INIT_DONE,	/* polling */
	HIF_EX_CLEARQ_DONE,	/* interrupt */
	HIF_EX_CLEARQ_ACK,	/* AP->MD */
	HIF_EX_ALLQ_RESET,	/* polling */
};

struct ccci_runtime_feature {
	u8 feature_id;	/* for debug only */
	u8 support_info;
	u8 reserved[2];
	u32 data_len;
	u8 data[];
};

enum md_event_id {
	FSM_PRE_START,
	FSM_START,
	FSM_READY,
};

struct core_sys_info {
	atomic_t ready;
	atomic_t handshake_ongoing;
	u8 feature_set[FEATURE_COUNT];
	u8 support_feature_set[FEATURE_COUNT];
	struct t7xx_port *ctl_port;
};

struct ccci_modem {
	struct md_sys_info *md_info;
	struct mtk_pci_dev *mtk_dev;
	struct core_sys_info core_md;
	int md_init_finish;
	atomic_t rgu_irq_asserted;
	struct workqueue_struct *handshake_wq;
	struct work_struct handshake_work;
};

struct md_sys_info {
	unsigned int	exp_id;
	spinlock_t	exp_spinlock; /* Protect exp_id containing EX events */
};

struct ccci_modem *ccci_md_alloc(struct mtk_pci_dev *mtk_dev);
void ccci_md_exception_handshake(struct ccci_modem *md, int timeout);
int ccci_md_evt_notify(struct ccci_modem *md, enum md_event_id evt_id);
int ccci_modem_reset(struct mtk_pci_dev *mtk_dev);
int ccci_modem_init(struct mtk_pci_dev *mtk_dev);
int ccci_modem_exit(struct mtk_pci_dev *mtk_dev);
void mtk_clear_rgu_irq(struct mtk_pci_dev *mtk_dev);
int mtk_acpi_fldr_func(struct mtk_pci_dev *mtk_dev);
int mtk_pci_mhccif_isr(struct mtk_pci_dev *mtk_dev);

#endif	/* __T7XX_MODEM_OPS_H__ */
