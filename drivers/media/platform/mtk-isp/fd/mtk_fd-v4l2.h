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

#ifndef __MTK_FD_V4L2__
#define __MTK_FD_V4L2__

#include <linux/types.h>
#include "mtk_fd-ctx.h"

#define MTK_FD_DEV_NAME     "MTK-FD-V4L2"

/* Input: YUV image */
#define MTK_FD_CTX_FD_YUV_IN		0
/* Input: FD Configuration */
#define MTK_FD_CTX_FD_CONFIG_IN		1
#define MTK_FD_CTX_FD_TOTAL_OUTPUT	2

/* OUT: FD output devices*/
#define MTK_FD_CTX_FD_OUT		2
#define MTK_FD_CTX_FD_TOTAL_CAPTURE	1

int mtk_fd_ctx_fd_init(struct mtk_fd_ctx *ctx);

#endif /*__MTK_FD_V4L2__*/
