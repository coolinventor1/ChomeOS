/* SPDX-License-Identifier: GPL-2.0 */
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

#ifndef __MTK_CAM_CTX_P1_H__
#define __MTK_CAM_CTX_P1_H__

#include <linux/types.h>
#include "mtk_cam-ctx.h"

/* Input: */
#define MTK_CAM_CTX_P1_META_IN_0		(0)
#define MTK_CAM_CTX_P1_TOTAL_OUTPUT (1)

/* Output: */
#define MTK_CAM_CTX_P1_META_OUT_0		(1)
#define MTK_CAM_CTX_P1_META_OUT_1		(2)
#define MTK_CAM_CTX_P1_MAIN_STREAM_OUT (3)
#define MTK_CAM_CTX_P1_PACKED_BIN_OUT		(4)
#define MTK_CAM_CTX_P1_TOTAL_CAPTURE (4)


struct mtk_cam_ctx_p1_finish_param {
	struct mtk_cam_ctx_finish_param base;
	/* P1 private params */
};
extern int mtk_cam_ctx_p1_init(struct mtk_cam_ctx *ctx);

#endif /*__MTK_CAM_CTX_P1_H__*/
