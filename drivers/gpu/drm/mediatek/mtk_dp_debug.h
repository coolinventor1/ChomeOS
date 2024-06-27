/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef __MTK_DP_DEBUG_H__
#define __MTK_DP_DEBUG_H__
#include <linux/types.h>

#define VDO0_DP_INTF0_BASE	0x324c0000
#define DP_PHY_ADDRESS		0x130a0000
#define DP_MAC_ADDRESS		0x3ec43000
#define VDO0_DP_INTF0_SIZE	0x1000
#define DP_PHY_SIZE		0x5000
#define DP_MAC_SIZE		0x1000
#define PHY_OFFSET			0x1400

#define MTK_DP_TRANS_P0_3400				0x400
#define MTK_DP_TRANS_P0_3440				0x440
#define MTK_DP_TRANS_P0_3478				0x478
#define MTK_DP_TRANS_4P_3580				0x580

#define MTK_DP_PHY_DIG_PLL_CTL_1		(PHY_OFFSET + 0x014)
#define TPLL_SSC_EN				BIT(8)

#define MTK_DP_PHY_DIG_CTRL_00			(PHY_OFFSET + 0x030)

#define MTK_DP_PHY_DIG_BIT_RATE			(PHY_OFFSET + 0x03C)
#define BIT_RATE_RBR			0x1
#define BIT_RATE_HBR			0x4
#define BIT_RATE_HBR2			0x7
#define BIT_RATE_HBR3			0x9

#define MTK_DP_PHY_DIG_SW_RST			(PHY_OFFSET + 0x038)
#define DP_GLB_SW_RST_PHYD			BIT(0)

#define MTK_DRIVING_FORCE			0x30

#define MTK_DP_PHY_DIG_TX_CTL_0		(PHY_OFFSET + 0x74)
//#define TX_LN_EN_FLDMASK				0xf

int mtk_dp_debugfs_init(void);
void mtk_dp_debugfs_deinit(void);

#define DPTXFUNC(fmt, arg...)		\
	pr_info("[DPTX][%s line:%d]"pr_fmt(fmt), __func__, __LINE__, ##arg)

#define DPTXDBG(fmt, arg...)              \
		pr_info("[DPTX]"pr_fmt(fmt), ##arg)     \

#define DPTXMSG(fmt, arg...)                                  \
		pr_info("[DPTX]"pr_fmt(fmt), ##arg)

#define DPTXERR(fmt, arg...)                                   \
		pr_info("[DPTX][ERROR]"pr_fmt(fmt), ##arg)

#endif

