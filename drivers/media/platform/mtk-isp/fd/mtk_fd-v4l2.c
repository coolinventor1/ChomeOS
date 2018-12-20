// SPDX-License-Identifier: GPL-2.0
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

#include <linux/device.h>
#include <linux/platform_device.h>
#include "mtk_fd.h"
#include "mtk_fd-ctx.h"
#include "mtk_fd-v4l2.h"

static struct mtk_fd_ctx_format fd_param_fmts[] = {
	{
		.fmt.meta = {
		.dataformat = V4L2_META_FMT_MTISP_PARAMS,
		.max_buffer_size = 1024 * 30,
		},
	},
};

static struct mtk_fd_ctx_format in_fmts[] = {
	{
		.fmt.img = {
			.pixelformat  = V4L2_PIX_FMT_VYUY,
			.depth    = { 16 },
			.row_depth  = { 16 },
			.num_planes = 1,
		},
	},
	{
		.fmt.img = {
			.pixelformat  = V4L2_PIX_FMT_YUYV,
			.depth    = { 16 },
			.row_depth  = { 16 },
			.num_planes = 1,
		},
	},
	{
		.fmt.img = {
			.pixelformat  = V4L2_PIX_FMT_YVYU,
			.depth	  = { 16 },
			.row_depth  = { 16 },
			.num_planes = 1,
		},
	},
	{
		.fmt.img = {
			.pixelformat  = V4L2_PIX_FMT_UYVY,
			.depth    = { 16 },
			.row_depth  = { 16 },
			.num_planes = 1,
		},
	},
};

static struct mtk_fd_ctx_queue_desc
output_queues[MTK_FD_CTX_FD_TOTAL_OUTPUT] = {
	{
		.id = MTK_FD_CTX_FD_YUV_IN,
		.name = "FDInput",
		.capture = 0,
		.image = 1,
		.fmts = in_fmts,
		.num_fmts = ARRAY_SIZE(in_fmts),
		.default_fmt_idx = 1,
	},
	{
		.id = MTK_FD_CTX_FD_CONFIG_IN,
		.name = "FDConfig",
		.capture = 0,
		.image = 0,
		.fmts = fd_param_fmts,
		.num_fmts = 1,
		.default_fmt_idx = 0,
	},
};

static struct mtk_fd_ctx_queue_desc
capture_queues[MTK_FD_CTX_FD_TOTAL_CAPTURE] = {
	{
		.id = MTK_FD_CTX_FD_OUT,
		.name = "FDOutput",
		.capture = 1,
		.image = 0,
		.fmts = fd_param_fmts,
		.num_fmts = 1,
		.default_fmt_idx = 0,
	},
};

static struct mtk_fd_ctx_queues_setting queues_setting = {
	.master = MTK_FD_CTX_FD_OUT,
	.output_queue_descs = output_queues,
	.total_output_queues = MTK_FD_CTX_FD_TOTAL_OUTPUT,
	.capture_queue_descs = capture_queues,
	.total_capture_queues = MTK_FD_CTX_FD_TOTAL_CAPTURE,
};

int mtk_fd_ctx_fd_init(struct mtk_fd_ctx *ctx)
{
	/* Initialize main data structure */
	return mtk_fd_ctx_core_queue_setup(ctx, &queues_setting);
}
EXPORT_SYMBOL_GPL(mtk_fd_ctx_fd_init);
