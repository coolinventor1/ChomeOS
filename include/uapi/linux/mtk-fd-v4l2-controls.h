/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
//
// Copyright (c) 2018 MediaTek Inc.

#ifndef __UAPI_MTK_FD_V4L2_CONTROLS_H__
#define __UAPI_MTK_FD_V4L2_CONTROLS_H__

#include <linux/v4l2-controls.h>

/* Set the face angle and directions to be detected */
#define V4L2_CID_MTK_FD_DETECT_POSE		(V4L2_CID_USER_MTK_FD_BASE + 1)

/* Set image widths for an input image to be scaled down for face detection */
#define V4L2_CID_MTK_FD_SCALE_DOWN_IMG_WIDTH	(V4L2_CID_USER_MTK_FD_BASE + 2)

/* Set image heights for an input image to be scaled down for face detection */
#define V4L2_CID_MTK_FD_SCALE_DOWN_IMG_HEIGHT	(V4L2_CID_USER_MTK_FD_BASE + 3)

/* Set the length of scale down size array */
#define V4L2_CID_MTK_FD_SCALE_IMG_NUM           (V4L2_CID_USER_MTK_FD_BASE + 4)

/* Set the detection speed, usually reducing accuracy. */
#define V4L2_CID_MTK_FD_DETECT_SPEED		(V4L2_CID_USER_MTK_FD_BASE + 5)

/* Select the detection model or algorithm to be used. */
#define V4L2_CID_MTK_FD_DETECTION_MODEL		(V4L2_CID_USER_MTK_FD_BASE + 6)

/* We reserve 16 controls for this driver. */
#define V4L2_CID_MTK_FD_MAX			16

#endif /* __UAPI_MTK_FD_V4L2_CONTROLS_H__ */
