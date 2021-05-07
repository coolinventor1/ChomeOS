/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __CCCI_FSM_H__
#define __CCCI_FSM_H__

#include <linux/types.h>

#include "../ccci_core/ccci_common.h"
#include "../ccci_core/modem_sys.h"

enum md_irq_type {
	MD_IRQ_WDT,
	MD_IRQ_CCIF_EX,
	MD_IRQ_PORT_ENUM,
};

struct fsm_notifier_block {
	struct list_head entry;
	int (*notifier_fn)(enum MD_STATE state, void *data);
	void *data;
};

int ccci_fsm_init(struct ccci_modem *md);
int ccci_fsm_reset(void);
void ccci_fsm_uninit(void);
int ccci_fsm_recv_control_packet(unsigned int ctrl_msg_id, struct sk_buff *skb);
int ccci_fsm_recv_status_packet(struct sk_buff *skb);
int ccci_fsm_recv_md_interrupt(enum md_irq_type type);
enum MD_STATE ccci_fsm_get_md_state(void);
unsigned int ccci_fsm_get_current_state(void);
int fsm_notifier_register(struct fsm_notifier_block *notifier);
int fsm_notifier_unregister(struct fsm_notifier_block *notifier);
bool get_da_down_stage_flag(void);

#endif /* __CCCI_FSM_H__ */
