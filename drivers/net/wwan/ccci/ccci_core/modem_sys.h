/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MODEM_SYS_H__
#define __MODEM_SYS_H__

#include "ccci_core.h"
#include "ccci_modem.h"

#define MD_SETTING_ENABLE	BIT(0)
#define MD_SETTING_RELOAD	BIT(1)
#define MD_SETTING_FIRST_BOOT	BIT(2)

enum md_event_id {
	FSM_PRE_START = 0,
	FSM_START = 1,
	FSM_READY = 2,
};

struct core_sys_info {
	u8 index;
	atomic_t ready;
	atomic_t handshake_ongoing;
	struct ccci_feature_support feature_set[FEATURE_COUNT];
	struct ccci_feature_support support_feature_set[FEATURE_COUNT];
	struct workqueue_struct *worker;
	struct work_struct core_work;
	struct port_t *ctl_port;
	struct core_ops *ops;
};

struct ccci_modem {
	struct md_sys1_info *md_info;
	struct ccci_modem_ops *ops;
	struct mtk_pci_dev *mtk_dev;
	atomic_t wdt_enabled;
	atomic_t reset_on_going;
	struct core_sys_info core_md;
	struct core_sys_info core_sap;
	unsigned int capability;
	int md_init_finish;
	atomic_t rgu_irq_asserted;
	atomic_t rgu_irq_asserted_in_suspend;

	struct workqueue_struct *rgu_workqueue;
	struct delayed_work rgu_irq_work;
};

struct ccci_modem_ops {
	int (*init)(struct ccci_modem *md);
	int (*uninit)(struct ccci_modem *md);
	int (*start)(struct ccci_modem *md);
	int (*ee_handshake)(struct ccci_modem *md, int timeout);
	int (*md_event_notify)(struct ccci_modem *md,
			       enum md_event_id evt_id);
};

struct core_ops {
	void (*prepare_requry)(struct core_sys_info *core);
	int (*parse_host_rtdata)(struct core_sys_info *core, void *data,
				 int data_length);
	int (*prepare_rt_data)(struct core_sys_info *core, void *data,
			       int data_length);
};

int ccci_md_start(struct ccci_modem *md);
void ccci_md_reset(struct ccci_modem *md);
struct ccci_modem *ccci_md_alloc(struct mtk_pci_dev *mtk_dev);
int ccci_md_register(struct device *dev, struct ccci_modem *modem);
void ccci_md_unregister(struct ccci_modem *md);
void ccci_md_exception_handshake(struct ccci_modem *md, int timeout);

#endif	/* __CCCI_MODEM_H__ */
