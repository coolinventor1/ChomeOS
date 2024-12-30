/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2024 MediaTek Inc.
 *
 */

#ifndef __MTK_APU_MAILBOX_H__
#define __MTK_APU_MAILBOX_H__

/**
 * struct mtk_apu_mailbox_msg - APU mailbox message structure
 * @data_cnt: Number of data slots to send/receive (1-8)
 * @data: Pointer to array of u32 data slots
 *
 * This structure is used for communication with APU via mailbox.
 * The data array must be allocated by caller with at least
 * data_cnt elements.
 */
struct mtk_apu_mailbox_msg {
	u8 data_cnt;
	u32 *data;
};

#endif /* __MTK_APU_MAILBOX_H__ */
