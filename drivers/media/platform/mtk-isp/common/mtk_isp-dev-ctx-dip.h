/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef __MTK_ISP_CTX_DIP_H__
#define __MTK_ISP_CTX_DIP_H__

#include <linux/types.h>

/* Input: RAW image */
#define MTK_ISP_CTX_P2_RAW_QUEUE_IN		(0)
/* Input: binary parameters */
#define MTK_ISP_CTX_P2_TUNING_QUEUE_IN		(1)
#define MTK_ISP_CTX_P2_TOTAL_OUTPUT (2)

/* OUT: Main output for still or video */
#define MTK_ISP_CTX_P2_MDP0_QUEUE_OUT		(2)
/* OUT: Preview */
#define MTK_ISP_CTX_P2_MDP1_QUEUE_OUT		(3)
#define MTK_ISP_CTX_P2_TOTAL_CAPTURE (2)

extern int mtk_isp_ctx_dip_init(struct mtk_isp_ctx *ctx);

#endif /*__MTK_ISP_CTX_DIP_H__*/
