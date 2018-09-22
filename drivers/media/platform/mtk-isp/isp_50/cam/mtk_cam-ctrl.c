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
#include "mtk_cam-dev.h"
#include "mtk_cam-ctrl.h"
#include "mtk_cam.h"
#include "mtk_cam-regs.h"

static int mtk_cam_ctx_g_ctrl(struct v4l2_ctrl *ctrl);
static int mtk_cam_ctx_s_ctrl(struct v4l2_ctrl *ctrl);

static const struct v4l2_ctrl_ops mtk_cam_ctx_ctrl_ops = {
	.g_volatile_ctrl = mtk_cam_ctx_g_ctrl,
	.s_ctrl = mtk_cam_ctx_s_ctrl,
};

struct v4l2_ctrl_config mtk_cam_controls[] = {
	{
	.ops = &mtk_cam_ctx_ctrl_ops,
	.id = V4L2_CID_PRIVATE_GET_BIN_INFO,
	.type = V4L2_CTRL_TYPE_INTEGER,
	.name = "MTK CAM GET BIN INFO",
	.min = CAM_MIN_WIDTH,
	.max = CAM_B_MAX_WIDTH,
	.step = 0x01,
	.def = CAM_MIN_WIDTH,
	.flags = V4L2_CTRL_FLAG_VOLATILE,
	.menu_skip_mask = 0,
	},
	{
	.ops = &mtk_cam_ctx_ctrl_ops,
	.id = V4L2_CID_PRIVATE_GET_PURE_RAW_INFO,
	.type = V4L2_CTRL_TYPE_INTEGER,
	.name = "MTK CAM GET PURE RAW INFO",
	.min = CAM_MIN_WIDTH,
	.max = CAM_B_MAX_WIDTH,
	.step = 0x01,
	.def = CAM_MIN_WIDTH,
	.flags = V4L2_CTRL_FLAG_VOLATILE,
	.menu_skip_mask = 0,
	},
	{
	.ops = &mtk_cam_ctx_ctrl_ops,
	.id = V4L2_CID_PRIVATE_GET_PROCESS_RAW_INFO,
	.type = V4L2_CTRL_TYPE_INTEGER,
	.name = "MTK CAM GET PROCESS RAW INFO",
	.min = CAM_MIN_WIDTH,
	.max = CAM_B_MAX_WIDTH,
	.step = 0x01,
	.def = CAM_MIN_WIDTH,
	.flags = V4L2_CTRL_FLAG_VOLATILE,
	.menu_skip_mask = 0,
	},
	{
	.ops = &mtk_cam_ctx_ctrl_ops,
	.id = V4L2_CID_PRIVATE_RAW_PATH,
	.type = V4L2_CTRL_TYPE_BOOLEAN,
	.name = "MTK CAM RAW PATH",
	.min = 0,
	.max = 1,
	.step = 1,
	.def = 1,
	.flags = V4L2_CTRL_FLAG_SLIDER,
	.menu_skip_mask = 0,
	},
};

int mtk_cam_ctrl_init(struct mtk_cam_ctx *ctx)
{
	int i = 0, j = 0;

	/* Initialized HW controls, allow V4L2_CID_MTK_CAM_MAX ctrls */
	v4l2_ctrl_handler_init(&ctx->ctrl_handler, V4L2_CID_MTK_CAM_MAX);
	if (ctx->ctrl_handler.error) {
		dev_err(&ctx->pdev->dev, "Failed in v4l2_ctrl_handler_init\n");
        v4l2_ctrl_handler_free(&ctx->ctrl_handler);
		return ctx->ctrl_handler.error;
	}

	/* Support ctrl handle for image video devices */
	for (i = 0; i < ctx->queues_attr.total_num; i++) {
		v4l2_ctrl_handler_init(&ctx->queue[i].ctrl_handler,
			V4L2_CID_MTK_CAM_MAX);
		if (ctx->queue[i].ctrl_handler.error) {
			dev_err(&ctx->pdev->dev,
				"Failed in v4l2_ctrl_handler_init with err:0x%x\n",
				ctx->queue[i].ctrl_handler.error);
			v4l2_ctrl_handler_free(&ctx->queue[i].ctrl_handler);
			continue;
		}

		if (ctx->queue[i].desc.image) {
			for (j = 0; j < ARRAY_SIZE(mtk_cam_controls); j++)
				v4l2_ctrl_new_custom(&ctx->queue[i].ctrl_handler,
					&mtk_cam_controls[j], ctx);

			if (ctx->queue[i].ctrl_handler.error) {
				dev_err(&ctx->pdev->dev,
					"Failed in v4l2_ctrl_new_custom with err:0x%x\n",
					ctx->queue[i].ctrl_handler.error);
				v4l2_ctrl_handler_free(&ctx->queue[i].ctrl_handler);
			}
		}
	}

	return 0;
}

static int handle_ctrl_get_bin_info(struct v4l2_ctrl *ctrl)
{
	struct mtk_cam_ctx *ctx = ctrl->priv;
	struct isp_p1_device *p1_dev = get_p1_device(&ctx->pdev->dev);
	unsigned int regValue, width, height, tgFmt, hbin, vbin, pixelMode;
	int module = p1_dev->isp_ctx.isp_hw_module;

	regValue = readl(REG_TG_SEN_GRAB_PIX(p1_dev->isp_devs, module));
	width =  ((regValue >> 16) & 0x0000EFFF) - (regValue & 0x0000EFFF);
	regValue = readl(REG_TG_SEN_GRAB_LIN(p1_dev->isp_devs, module));
	height = ((regValue >> 16) & 0x0000EFFF) - (regValue & 0x0000EFFF);
	regValue = readl(REG_CTL_FMT_SEL(p1_dev->isp_devs, module));
	tgFmt = (regValue >> 10) & 0x7;
	regValue = readl(REG_CTL_EN(p1_dev->isp_devs, module));
	hbin = (regValue >> 27 & 0x1) + (regValue >> 29 & 0x1);
	vbin = (regValue >> 27 & 0x1);
	regValue = readl(REG_CTL_EN2(p1_dev->isp_devs, module));
	vbin = vbin + (regValue >> 27 & 0x1);

	switch(tgFmt) {
		case TG_FMT_RAW8:
		case TG_FMT_RAW10:
		case TG_FMT_RAW12:
		case TG_FMT_RAW14:
			ctrl->val = ((width >> hbin) << 16) | (height >> vbin);
			break;
		case TG_FMT_YUV422:
			regValue = readl(REG_TG_SEN_MODE(p1_dev->isp_devs, module));
			pixelMode = ((regValue >> 1) & 0x1) + ((regValue >> 13) & 0x1) + 1;
			ctrl->val = ((width >> pixelMode) << 16) | (height >> vbin);
			break;
		default:
			break;
	}

	dev_dbg(&p1_dev->pdev->dev,
		"Get bin info w*h:(0x%x*0x%x) fmt:0x%x h-bin:%d v-bin:%d value:0x%x",
		width, height, tgFmt, hbin, vbin, ctrl->val);

	return 0;
}

static int handle_ctrl_get_pure_raw_info(struct v4l2_ctrl *ctrl)
{
	struct mtk_cam_ctx *ctx = ctrl->priv;
	struct isp_p1_device *p1_dev = get_p1_device(&ctx->pdev->dev);
	unsigned int regValue, width, height, bin, dbin;
	int module = p1_dev->isp_ctx.isp_hw_module;
	regValue = readl(REG_TG_SEN_GRAB_PIX(p1_dev->isp_devs, module));
	width =  ((regValue >> 16) & 0x0000EFFF) - (regValue & 0x0000EFFF);
	regValue = readl(REG_TG_SEN_GRAB_LIN(p1_dev->isp_devs, module));
	height = ((regValue >> 16) & 0x0000EFFF) - (regValue & 0x0000EFFF);

	regValue = readl(REG_CTL_EN(p1_dev->isp_devs, module));
	bin = (regValue >> 27 & 0x1);
	dbin = (regValue >> 29 & 0x1);

	ctrl->val = ((width >> dbin) << 16) | height;

	dev_dbg(&p1_dev->pdev->dev,
		"Get pure raw info w*h:(0x%x*0x%x) bin:%d d-bin:%d value:0x%x",
		width, height, bin, dbin, ctrl->val);

	return 0;
}

static int handle_ctrl_get_process_raw_info(struct v4l2_ctrl *ctrl)
{
	struct mtk_cam_ctx *ctx = ctrl->priv;
	struct isp_p1_device *p1_dev = get_p1_device(&ctx->pdev->dev);
	unsigned int regValue, width, height, bin, dbin;
	int module = p1_dev->isp_ctx.isp_hw_module;
	regValue = readl(REG_TG_SEN_GRAB_PIX(p1_dev->isp_devs, module));
	width =  ((regValue >> 16) & 0x0000EFFF) - (regValue & 0x0000EFFF);
	regValue = readl(REG_TG_SEN_GRAB_LIN(p1_dev->isp_devs, module));
	height = ((regValue >> 16) & 0x0000EFFF) - (regValue & 0x0000EFFF);

	regValue = readl(REG_CTL_EN(p1_dev->isp_devs, module));
	bin = (regValue >> 27 & 0x1);
	dbin = (regValue >> 29 & 0x1);

	if (bin) {
		ctrl->val = 0;
	} else {
		ctrl->val = ((width >> dbin) << 16) | height;
	}

	dev_dbg(&p1_dev->pdev->dev,
		"Get process raw info w*h:(0x%x*0x%x) bin:%d d-bin:%d value:0x%x",
		width, height, bin, dbin, ctrl->val);

	return 0;
}

static int handle_ctrl_get_raw_path(struct v4l2_ctrl *ctrl)
{
	struct mtk_cam_ctx *ctx = ctrl->priv;
	struct isp_p1_device *p1_dev = get_p1_device(&ctx->pdev->dev);

	ctrl->val = p1_dev->isp_ctx.isp_raw_path;

	dev_dbg(&p1_dev->pdev->dev, "Get raw path:%d", ctrl->val);

	return 0;
}

static void handle_ctrl_set_raw_path(struct v4l2_ctrl *ctrl)
{
	struct mtk_cam_ctx *ctx = ctrl->priv;
	struct isp_p1_device *p1_dev = get_p1_device(&ctx->pdev->dev);

	p1_dev->isp_ctx.isp_raw_path = ctrl->val;

	dev_dbg(&p1_dev->pdev->dev, "Set raw path:%d", ctrl->val);
}

static int mtk_cam_ctx_g_ctrl(struct v4l2_ctrl *ctrl)
{
	switch (ctrl->id) {
	case V4L2_CID_PRIVATE_GET_BIN_INFO:
		handle_ctrl_get_bin_info(ctrl);
		break;
	case V4L2_CID_PRIVATE_GET_PURE_RAW_INFO:
		handle_ctrl_get_pure_raw_info(ctrl);
		break;
	case V4L2_CID_PRIVATE_GET_PROCESS_RAW_INFO:
		handle_ctrl_get_process_raw_info(ctrl);
		break;
	case V4L2_CID_PRIVATE_RAW_PATH:
		handle_ctrl_get_raw_path(ctrl);
		break;
	default:
        break;
	}
	return 0;
}

static int mtk_cam_ctx_s_ctrl(struct v4l2_ctrl *ctrl)
{
	switch (ctrl->id) {
	case V4L2_CID_PRIVATE_RAW_PATH:
		handle_ctrl_set_raw_path(ctrl);
		break;
	default:
		break;
	}
	return 0;
}
