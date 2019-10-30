/*
 * Support for Intel Camera Imaging ISP subsystem.
 * Copyright (c) 2010 - 2018, Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 */

#ifndef __FRAME_SUPPORT_H
#define __FRAME_SUPPORT_H

#define INTERLEAVED_FRAME_TYPE_NUM_PLANES	1
#define YUV_SEMI_PLANAR_FRAME_TYPE_NUM_PLANES	2
#define YUV_PLANAR_FRAME_TYPE_NUM_PLANES	3
#define BAYER_PLANAR_FRAME_TYPE_NUM_PLANES	4

/* genpipe doesn't support B = A in enum definition */
#ifndef PIPE_GENERATION

enum image_iterator_planes {
	IMG_ITER_PLANE_0 = 0,
	IMG_ITER_PLANE_1,
	IMG_ITER_PLANE_2,
	IMG_ITER_PLANE_3,
	IMG_ITER_MAX_NUM_PLANES
};

enum interleaved_frames_types_planes {
	INTERLEAVED_FRAME_MAIN_PLANE = 0,
	INTERLEAVED_FRAME_NUM_PLANES
};

enum yuv_semi_planar_frame_types_planes {
	YUV_SEMI_PLANAR_FRAME_Y_PLANE = 0,
	YUV_SEMI_PLANAR_FRAME_UV_PLANE,
	YUV_SEMI_PLANAR_FRAME_NUM_PLANES
};

enum yuv_planar_frame_types_planes {
	YUV_PLANAR_FRAME_Y_PLANE = 0,
	YUV_PLANAR_FRAME_U_PLANE,
	YUV_PLANAR_FRAME_V_PLANE,
	YUV_PLANAR_FRAME_NUM_PLANES
};

enum bayer_planar_frame_types_planes {
	BAYER_PLANAR_FRAME_GR_PLANE = 0,
	BAYER_PLANAR_FRAME_R_PLANE,
	BAYER_PLANAR_FRAME_B_PLANE,
	BAYER_PLANAR_FRAME_GB_PLANE,
	BAYER_PLANAR_FRAME_NUM_PLANES
};

#endif /* PIPE_GENERATION */

#endif	/* __FRAME_SUPPORT_H */


