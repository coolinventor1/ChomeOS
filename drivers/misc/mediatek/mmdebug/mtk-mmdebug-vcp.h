/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2025 MediaTek Inc.
 */

#ifndef _MTK_MMDEBUG_VCP_H_
#define _MTK_MMDEBUG_VCP_H_

#define MMDEBUG_DBG(dev, fmt, args...) \
	dev_dbg(dev, "[mmdebug][dbg]%s: " fmt "\n", __func__, ##args)
#define MMDEBUG_ERR(dev, fmt, args...) \
	dev_err(dev, "[mmdebug][err]%s: " fmt "\n", __func__, ##args)

enum MMDEBUG_FUNC {
	MMDEBUG_FUNC_SMI_DUMP,
	MMDEBUG_FUNC_KERNEL_WARN,
	MMDEBUG_FUNC_NUM
};

struct mmdebug_ipi_data {
	u8 func;
	u8 idx;
	u8 ack;
	u32 base;
};

#if IS_ENABLED(CONFIG_MTK_MMDEBUG)
bool mmdebug_is_init_done(void);
int mtk_mmdebug_status_dump_register_notifier(struct notifier_block *nb);
#else
static inline bool mmdebug_is_init_done(void) { return false; }
static inline int mtk_mmdebug_status_dump_register_notifier(struct notifier_block *nb) { return 0; }
#endif

#endif
