// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2025 MediaTek Inc.
 */

#include <linux/device.h>
#include <linux/err.h>
#include <linux/module.h>

#include "mtk-mmdebug-vcp.h"

bool mmdebug_is_init_done(void)
{
	return true;
}
EXPORT_SYMBOL_GPL(mmdebug_is_init_done);

int mtk_mmdebug_status_dump_register_notifier(struct notifier_block *nb)
{
	return 0;
}
EXPORT_SYMBOL_GPL(mtk_mmdebug_status_dump_register_notifier);

MODULE_DESCRIPTION("MMDEBUG vcp Driver");
MODULE_LICENSE("GPL");
