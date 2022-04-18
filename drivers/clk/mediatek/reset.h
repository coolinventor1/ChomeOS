/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2022 MediaTek Inc.
 */

#ifndef __DRV_CLK_MTK_RESET_H
#define __DRV_CLK_MTK_RESET_H

#include <linux/types.h>

enum mtk_reset_version {
	MTK_RST_SIMPLE = 0,
	MTK_RST_SET_CLR,
	MTK_RST_MAX,
};

void mtk_clk_register_rst_ctrl(struct device_node *np,
			       u32 reg_num, u16 reg_ofs, u8 version);

#endif /* __DRV_CLK_MTK_RESET_H */
