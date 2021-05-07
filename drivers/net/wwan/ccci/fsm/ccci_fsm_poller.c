// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":ccci_fsm:%s: " fmt, __func__

#include "ccci_fsm_internal.h"

int ccci_fsm_recv_status_packet(struct sk_buff *skb)
{
	struct ccci_fsm_ctl *ctl = fsm_get_entry();
	struct ccci_fsm_poller *poller_ctl;

	if (!ctl)
		return -EINVAL;

	poller_ctl = &ctl->poller_ctl;

	poller_ctl->poller_state = FSM_POLLER_RECEIVED_RESPONSE;
	wake_up(&poller_ctl->status_rx_wq);
	ccci_free_skb(skb);

	return 0;
}
