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

#ifndef __MTK_CAM_CTRL_H__
#define __MTK_CAM_CTRL_H__

#include <media/v4l2-ctrls.h>

#define v4l2_ctrl_to_cam_ctx(__ctrl_handler) \
	container_of(__ctrl_handler, \
	struct mtk_cam_ctx, ctrl_handler)

#define V4L2_CID_MTK_CAM_PRIVATE_CAM  V4L2_CID_USER_MTK_CAM_BASE
#define V4L2_CID_PRIVATE_GET_BIN_INFO \
	(V4L2_CID_MTK_CAM_PRIVATE_CAM + 1)
#define V4L2_CID_PRIVATE_GET_PURE_RAW_INFO \
	(V4L2_CID_MTK_CAM_PRIVATE_CAM + 2)
#define V4L2_CID_PRIVATE_GET_PROCESS_RAW_INFO \
	(V4L2_CID_MTK_CAM_PRIVATE_CAM + 3)
#define V4L2_CID_PRIVATE_RAW_PATH \
	(V4L2_CID_MTK_CAM_PRIVATE_CAM + 4)

#define V4L2_CID_MTK_CAM_MAX 16

int mtk_cam_ctrl_init(struct mtk_cam_ctx *ctx);

#endif /* __MTK_CAM_CTRL_H__ */