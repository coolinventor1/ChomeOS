// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *
 */

#include <linux/platform_device.h>
#include "mtk_dip-dev.h"

static int handle_buf_rotate_config(struct v4l2_ctrl *ctrl)
{
	struct mtk_dip_video_device *node =
		container_of(ctrl->handler, struct mtk_dip_video_device,
			     ctrl_handler);

	if (ctrl->val != 0 && ctrl->val != 90 &&
	    ctrl->val != 180 && ctrl->val != 270) {
		pr_err("%s: Invalid buffer rotation %d", node->desc->name,
		       ctrl->val);
		return -EINVAL;
	}

	node->dev_q.rotation = ctrl->val;

	return 0;
}

static int mtk_dip_video_device_s_ctrl(struct v4l2_ctrl *ctrl)
{
	int ret = 0;

	switch (ctrl->id) {
	case V4L2_CID_ROTATE:
		ret = handle_buf_rotate_config(ctrl);
		break;
	default:
		break;
	}

	return ret;
}

static const struct v4l2_ctrl_ops mtk_dip_video_device_ctrl_ops = {
	.s_ctrl = mtk_dip_video_device_s_ctrl,
};

int mtk_dip_pipe_ctrl_init(struct mtk_dip_pipe *dip_pipe)
{
	struct mtk_dip_video_device *node;
	int i;

	for (i = 0; i < MTK_DIP_VIDEO_NODE_ID_TOTAL_NUM; i++)
		v4l2_ctrl_handler_init(&dip_pipe->nodes[i].ctrl_handler,
				       V4L2_CID_MTK_DIP_MAX);

	/* Only MDP 0 support rotate in MT8183 */
	node = &dip_pipe->nodes[MTK_DIP_VIDEO_NODE_ID_MDP0_CAPTURE];
	if (v4l2_ctrl_new_std(&node->ctrl_handler,
			      &mtk_dip_video_device_ctrl_ops,
			      V4L2_CID_ROTATE, 0, 270, 90, 0) == NULL) {
		dev_err(&dip_pipe->dip_dev->pdev->dev,
			"%s create rotate ctrl failed:(%d)",
			node->desc->name, node->ctrl_handler.error);

		return -EPROBE_DEFER;
	}

	return 0;
}

void mtk_dip_pipe_ctrl_release(struct mtk_dip_pipe *dip_pipe)
{
	int i;

	for (i = 0; i < MTK_DIP_VIDEO_NODE_ID_TOTAL_NUM; i++)
		v4l2_ctrl_handler_free(&dip_pipe->nodes[i].ctrl_handler);
}
