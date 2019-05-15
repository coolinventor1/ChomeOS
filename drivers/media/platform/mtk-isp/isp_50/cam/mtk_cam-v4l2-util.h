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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#ifndef __MTK_CAM_DEV_V4L2_H__
#define __MTK_CAM_DEV_V4L2_H__

#include <media/v4l2-device.h>
#include <media/videobuf2-v4l2.h>

int mtk_cam_videoc_querycap(struct file *file, void *fh,
			    struct v4l2_capability *cap);
int mtk_cam_enum_framesizes(struct file *filp, void *priv,
			    struct v4l2_frmsizeenum *sizes);
int mtk_cam_videoc_enum_fmt(struct file *file, void *fh,
			    struct v4l2_fmtdesc *f);
int mtk_cam_videoc_g_fmt(struct file *file, void *fh, struct v4l2_format *f);
int mtk_cam_videoc_s_fmt(struct file *file, void *fh, struct v4l2_format *f);
int mtk_cam_videoc_try_fmt(struct file *file,
			   void *fh, struct v4l2_format *in_fmt);
int mtk_cam_vidioc_enum_input(struct file *file, void *fh,
			      struct v4l2_input *input);
int mtk_cam_vidioc_g_input(struct file *file, void *fh, unsigned int *input);
int mtk_cam_vidioc_s_input(struct file *file, void *fh, unsigned int input);
int mtk_cam_meta_enum_format(struct file *file, void *fh,
			     struct v4l2_fmtdesc *f);
int mtk_cam_videoc_g_meta_fmt(struct file *file, void *fh,
			      struct v4l2_format *f);
int mtk_cam_vidioc_subscribe_event(struct v4l2_fh *fh,
				   const struct v4l2_event_subscription *sub);

#endif /* __MTK_CAM_DEV_V4L2_H__ */
