// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Ryan Yu <ryan.yu@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <linux/device.h>
#include <linux/platform_device.h>
#include "mtk_cam-dev.h"
#include "mtk_cam-ctrl.h"
#include "mtk_cam.h"

static int handle_ctrl_get_bin_info(struct v4l2_ctrl *ctrl)
{
	struct mtk_cam_ctx *cam_ctx = ctrl->priv;
	struct mtk_cam_dev *cam_dev = mtk_cam_ctx_to_dev(cam_ctx);
	const unsigned int idx = MTK_CAM_P1_MAIN_STREAM_OUT;
	struct v4l2_format *imgo_fmt = &cam_dev->mem2mem2_nodes[idx].vdev_fmt;
	unsigned int width, height;

	width = imgo_fmt->fmt.pix_mp.width;
	height = imgo_fmt->fmt.pix_mp.height;

	dev_dbg(&cam_ctx->pdev->dev, "Get bin info w*h:(%d*%d)",
		width, height);

	ctrl->val = (width << 16) | height;

	return 0;
}

static int handle_ctrl_get_raw_path(struct v4l2_ctrl *ctrl)
{
	struct mtk_cam_ctx *cam_ctx = ctrl->priv;
	struct isp_p1_device *p1_dev = get_p1_device(&cam_ctx->pdev->dev);

	ctrl->val = p1_dev->isp_ctx.isp_raw_path;

	dev_dbg(&cam_ctx->pdev->dev, "Get raw path:%d", ctrl->val);

	return 0;
}

static int handle_ctrl_set_raw_path(struct v4l2_ctrl *ctrl)
{
	struct mtk_cam_ctx *cam_ctx = ctrl->priv;
	struct isp_p1_device *p1_dev = get_p1_device(&cam_ctx->pdev->dev);

	p1_dev->isp_ctx.isp_raw_path = ctrl->val;
	dev_dbg(&cam_ctx->pdev->dev, "Set raw path:%d", ctrl->val);
	return 0;
}

static int mtk_cam_ctx_g_ctrl(struct v4l2_ctrl *ctrl)
{
	switch (ctrl->id) {
	case V4L2_CID_PRIVATE_GET_BIN_INFO:
		handle_ctrl_get_bin_info(ctrl);
		break;
	case V4L2_CID_PRIVATE_RAW_PATH:
		handle_ctrl_get_raw_path(ctrl);
		break;
	default:
		return -EINVAL;
	}
	return 0;
}

static int mtk_cam_ctx_s_ctrl(struct v4l2_ctrl *ctrl)
{
	switch (ctrl->id) {
	case V4L2_CID_PRIVATE_RAW_PATH:
		return handle_ctrl_set_raw_path(ctrl);
	default:
		return -EINVAL;
	}
}

static const struct v4l2_ctrl_ops mtk_cam_ctx_ctrl_ops = {
	.g_volatile_ctrl = mtk_cam_ctx_g_ctrl,
	.s_ctrl = mtk_cam_ctx_s_ctrl,
};

struct v4l2_ctrl_config mtk_cam_controls[] = {
	{
	.ops = &mtk_cam_ctx_ctrl_ops,
	.id = V4L2_CID_PRIVATE_GET_BIN_INFO,
	.name = "MTK CAM GET BIN INFO",
	.type = V4L2_CTRL_TYPE_INTEGER,
	.min = (IMG_MIN_WIDTH << 16) | IMG_MIN_HEIGHT,
	.max = (IMG_MAX_WIDTH << 16) | IMG_MAX_HEIGHT,
	.step = 1,
	.def = (IMG_MAX_WIDTH << 16) | IMG_MAX_HEIGHT,
	.flags = V4L2_CTRL_FLAG_READ_ONLY | V4L2_CTRL_FLAG_VOLATILE,
	},
	{
	.ops = &mtk_cam_ctx_ctrl_ops,
	.id = V4L2_CID_PRIVATE_RAW_PATH,
	.name = "MTK CAM RAW PATH",
	.type = V4L2_CTRL_TYPE_BOOLEAN,
	.min = 0,
	.max = 1,
	.step = 1,
	.def = 1,
	},
};

int mtk_cam_ctrl_init(struct mtk_cam_ctx *ctx,
		      struct v4l2_ctrl_handler *hdl)
{
	int i;

	/* Initialized HW controls, allow V4L2_CID_MTK_CAM_MAX ctrls */
	v4l2_ctrl_handler_init(hdl, V4L2_CID_MTK_CAM_MAX);
	if (hdl->error) {
		v4l2_ctrl_handler_free(hdl);
		return hdl->error;
	}

	for (i = 0; i < ARRAY_SIZE(mtk_cam_controls); i++)
		v4l2_ctrl_new_custom(hdl, &mtk_cam_controls[i], ctx);

	dev_info(&ctx->pdev->dev, "%s done", __func__);
	return 0;
}
