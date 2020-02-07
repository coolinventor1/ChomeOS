/* SPDX-License-Identifier: GPL-2.0 */
//
// Copyright (c) 2020 MediaTek Inc.

#ifndef _UAPI__LINUX_MTK_FD_H
#define _UAPI__LINUX_MTK_FD_H

#include <media/v4l2-ioctl.h>
#include <linux/bitops.h>

/**
 * Set the face angle and directions to be detected,
 * the data of this ioctl should be array of face_directions in all angles,
 * such as struct face_directions[MTK_FD_FACE_ANGLE_NUM].
 */
#define V4L2_CID_MTK_FD_DETECT_POSE		(V4L2_CID_USER_MTK_FD_BASE + 1)

/* Set image widths for an input image to be scaled down for face detection */
#define V4L2_CID_MTK_FD_SCALE_DOWN_IMG_WIDTH	(V4L2_CID_USER_MTK_FD_BASE + 2)

/* Set image heights for an input image to be scaled down for face detection */
#define V4L2_CID_MTK_FD_SCALE_DOWN_IMG_HEIGHT	(V4L2_CID_USER_MTK_FD_BASE + 3)

/* Set the length of scale down size array */
#define V4L2_CID_MTK_FD_SCALE_IMG_NUM		(V4L2_CID_USER_MTK_FD_BASE + 4)

/* Set the detection speed, usually reducing accuracy. */
#define V4L2_CID_MTK_FD_DETECT_SPEED		(V4L2_CID_USER_MTK_FD_BASE + 5)

/* Select the detection model or algorithm to be used. */
#define V4L2_CID_MTK_FD_DETECTION_MODEL		(V4L2_CID_USER_MTK_FD_BASE + 6)

/* We reserve 16 controls for this driver. */
#define V4L2_CID_MTK_FD_MAX			16

/* Maximum and Minimum in V4L2_CID_MTK_FD_SCALE_DOWN_IMG_HEIGHT/WIDTH */
#define MTK_FD_OUTPUT_MIN_WIDTH			26U
#define MTK_FD_OUTPUT_MIN_HEIGHT		26U
#define MTK_FD_OUTPUT_MAX_WIDTH			640U
#define MTK_FD_OUTPUT_MAX_HEIGHT		480U

#define MTK_FD_MAX_NUM_RESULT			1026

/**
 * User can select combinations of face angles and positions to be detected.
 * For example: preparing the data of V4L2_CID_MTK_FD_DETECT_POSE
 *
 *	struct face_directions[MTK_FD_FACE_ANGLE_NUM] = {0};
 *
 *	// Detect direction of 0, 30 and 60 degree faces with angle 0.
 *	face_directions[MTK_FD_FACE_FRONT].face_dir_bits = 0x7;
 *
 *	// Detect direction of 30 degree faces with angle 50.
 *	face_directions[MTK_FD_FACE_RIGHT_50].face_dir_bits = 0x2;
 **/

enum face_angle {
	MTK_FD_FACE_FRONT,
	MTK_FD_FACE_RIGHT_50,
	MTK_FD_FACE_LEFT_50,
	MTK_FD_FACE_RIGHT_90,
	MTK_FD_FACE_LEFT_90,
	MTK_FD_FACE_ANGLE_NUM,
};

struct face_directions {
	__u16 face_dir_bits;
};

/* Below shows the layout of of struct face_directions */
#define MTK_FD_FACE_DIR_0_WIDTH			1
#define MTK_FD_FACE_DIR_30_WIDTH		1
#define MTK_FD_FACE_DIR_60_WIDTH		1
#define MTK_FD_FACE_DIR_90_WIDTH		1
#define MTK_FD_FACE_DIR_120_WIDTH		1
#define MTK_FD_FACE_DIR_150_WIDTH		1
#define MTK_FD_FACE_DIR_180_WIDTH		1
#define MTK_FD_FACE_DIR_210_WIDTH		1
#define MTK_FD_FACE_DIR_240_WIDTH		1
#define MTK_FD_FACE_DIR_270_WIDTH		1
#define MTK_FD_FACE_DIR_300_WIDTH		1
#define MTK_FD_FACE_DIR_330_WIDTH		1

#define MTK_FD_FACE_DIR_0_OFFSET		0
#define MTK_FD_FACE_DIR_30_OFFSET		1
#define MTK_FD_FACE_DIR_60_OFFSET		2
#define MTK_FD_FACE_DIR_90_OFFSET		3
#define MTK_FD_FACE_DIR_120_OFFSET		4
#define MTK_FD_FACE_DIR_150_OFFSET		5
#define MTK_FD_FACE_DIR_180_OFFSET		6
#define MTK_FD_FACE_DIR_210_OFFSET		7
#define MTK_FD_FACE_DIR_240_OFFSET		8
#define MTK_FD_FACE_DIR_270_OFFSET		9
#define MTK_FD_FACE_DIR_300_OFFSET		10
#define MTK_FD_FACE_DIR_330_OFFSET		11

/**
 * FD driver result consist of array of struct fd_face_result, to access the
 * information, you need some bit operations, you may also define MACRO.
 *
 * For example:
 *
 *	...
 *
 *	define GET_FD_FACE_RESULT(data, name) \
 *	(data & GENMASK((MTK_FD_RESULT_ ## name ## _OFFSET) + \
 *				(MTK_FD_RESULT_ ## name ## _WIDTH - 1) ,\
 *				(MTK_FD_RESULT_ ## name ## _OFFSET)))\
 *					>> (MTK_FD_RESULT_ ## name ## _OFFSET))
 *
 *	...
 *
 *	struct mtk_fd_hw_result *res = get_fd_dequeued_meta_capture_buf(...);
 *	struct fd_face_result *face;
 *	int num_result;
 *	int face_x0, face_x1, face_y0, face_y1;
 *	int face_confidence_value;
 *
 *	num_result = res->num_result;
 *	face = &res->results[0];
 *	face_x0 = GET_FD_RESULT(face->data[0], X0);
 *	face_y0 = GET_FD_RESULT(face->data[0], Y0);
 *	face_x1 = GET_FD_RESULT(face->data[0], X1);
 *	face_y1 = GET_FD_RESULT(face->data[0], Y1);
 *	face_confidence_value = GET_FD_RESULT(face->data[0], FCV1) |
 *				(GET_FD_RESULT(face->data[1], FCV2) <<
 *						MTK_FD_RESULT_FCV1_WIDTH);
 *
 *	...
 **/

struct fd_face_result {
	__u64 data[2];
};

struct mtk_fd_hw_result {
	struct fd_face_result results[MTK_FD_MAX_NUM_RESULT];
	__u16 num_result;
};

/* Below Shows the layout of struct fd_face_result */
#define MTK_FD_RESULT_FACE_ID_WIDTH		12
#define MTK_FD_RESULT_TYPE_WIDTH		1
#define MTK_FD_RESULT_X0_WIDTH			10
#define MTK_FD_RESULT_Y0_WIDTH			10
#define MTK_FD_RESULT_X1_WIDTH			10
#define MTK_FD_RESULT_Y1_WIDTH			10
#define MTK_FD_RESULT_FCV1_WIDTH		11
#define MTK_FD_RESULT_FCV2_WIDTH		7
#define MTK_FD_RESULT_RIP_WIDTH			4
#define MTK_FD_RESULT_ROP_WIDTH			3
#define MTK_FD_RESULT_DET_WIDTH			5

#define MTK_FD_RESULT_FACE_ID_OFFSET		0
#define MTK_FD_RESULT_TYPE_OFFSET		12
#define MTK_FD_RESULT_X0_OFFSET			13
#define MTK_FD_RESULT_Y0_OFFSET			23
#define MTK_FD_RESULT_X1_OFFSET			33
#define MTK_FD_RESULT_Y1_OFFSET			43
#define MTK_FD_RESULT_FCV1_OFFSET		53
#define MTK_FD_RESULT_FCV2_OFFSET		0
#define MTK_FD_RESULT_RIP_OFFSET		7
#define MTK_FD_RESULT_ROP_OFFSET		11
#define MTK_FD_RESULT_DET_OFFSET		14

#endif/*_UAPI__LINUX_MTK_FD_H*/
