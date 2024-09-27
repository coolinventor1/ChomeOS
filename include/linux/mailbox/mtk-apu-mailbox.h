/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2024 MediaTek Inc.
 *
 */

#ifndef __MTK_APU_MAILBOX_H__
#define __MTK_APU_MAILBOX_H__

#define MSG_MBOX_SLOTS	(8)

struct mtk_apu_mailbox_msg {
	int send_cnt;
	u32 data[MSG_MBOX_SLOTS];
};

#endif /* __MTK_APU_MAILBOX_H__ */
