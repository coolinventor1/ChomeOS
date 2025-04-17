/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 *
 */

#ifndef _HEADER_DESC_
#define _HEADER_DESC_

#include <linux/videodev2.h>

#define IMGBUF_MAX_PLANES	3 /* Maximum number of planes in an image buffer */
#define IMG_MAX_HW_DMAS		72 /* Maximum number of hardware DMAs */

/**
 * struct v4l2_ext_plane - Extended plane information
 * @offset: Offset within the DMA buffer
 * @phyaddr: Physical address of the DMA buffer
 * @isp_addr: ISP (Image Signal Processor) address
 * @size: Size of the plane
 */
struct v4l2_ext_plane {
	union {
		struct {
			__u32 offset;    /* Offset within the DMA buffer */
			__u64 phyaddr;   /* Physical address of the DMA buffer */
		} dma_buf;
	} m;
	__u64 isp_addr;           /* ISP (Image Signal Processor) address */
	__u64 size;               /* Size of the plane */
};

/**
 * struct v4l2_ext_buffer - Extended V4L2 buffer
 * @planes: Array of extended plane information
 * @num_planes: Number of planes
 * @reserved: Reserved for future use
 */
struct v4l2_ext_buffer {
	struct v4l2_ext_plane	planes[IMGBUF_MAX_PLANES];
	__u32			num_planes;
	__u64			reserved[2];
};

/**
 * struct mtk_imgsys_crop - Crop parameters for MediaTek Image System
 * @c: Rectangle defining the crop area
 * @left_subpix: Sub-pixel adjustment for the left edge
 * @top_subpix: Sub-pixel adjustment for the top edge
 * @width_subpix: Sub-pixel adjustment for the width
 * @height_subpix: Sub-pixel adjustment for the height
 */
struct mtk_imgsys_crop {
	struct v4l2_rect    c;             /* Rectangle defining the crop area */
	struct v4l2_fract   left_subpix;   /* Sub-pixel adjustment for the left edge */
	struct v4l2_fract   top_subpix;    /* Sub-pixel adjustment for the top edge */
	struct v4l2_fract   width_subpix;  /* Sub-pixel adjustment for the width */
	struct v4l2_fract   height_subpix; /* Sub-pixel adjustment for the height */
};

/**
 * struct plane_pix_format - Pixel format for a single plane
 * @sizeimage: Size of the image in bytes
 * @bytesperline: Number of bytes per line
 */
struct plane_pix_format {
	__u32 sizeimage;
	__u32 bytesperline;
} __packed;

/**
 * struct pix_format_mplane - Multi-plane pixel format
 * @width: Width of the image
 * @height: Height of the image
 * @pixelformat: Pixel format identifier
 * @plane_fmt: Array of pixel formats for each plane
 */
struct pix_format_mplane {
	__u32 width;
	__u32 height;
	__u32 pixelformat;
	struct plane_pix_format plane_fmt[IMGBUF_MAX_PLANES];
} __packed;

/**
 * struct frameparams - Frame parameters for MediaTek Image System
 * @buf: Extended buffer information
 * @fmt: Multi-plane pixel format
 * @crop: Crop parameters
 * @rotation: Rotation angle
 * @hflip: Horizontal flip flag
 * @vflip: Vertical flip flag
 * @resizeratio: Resize ratio
 */
struct frameparams {
	struct v4l2_ext_buffer buf;          /* Extended buffer information */
	struct pix_format_mplane fmt;        /* Multi-plane pixel format */
	struct mtk_imgsys_crop crop;         /* Crop parameters */
	__u32 rotation;                      /* Rotation angle */
	__u32 hflip;                         /* Horizontal flip flag */
	__u32 vflip;                         /* Vertical flip flag */
	__u8  resizeratio;                   /* Resize ratio */
};

/**
 * struct header_desc_norm - Header description for normal camera case
 * @fparams_num: Number of frame parameters
 * @fparams: Frame parameters
 */
struct header_desc_norm {
	__u32 fparams_num;
	struct frameparams fparams;
};

/**
 * struct singlenode_desc_norm - Single node description for normal camera case
 * @dmas_enable: Array indicating enabled DMA channels
 * @dmas: Array of DMA header descriptions
 * @tuning_meta: Tuning metadata header description
 * @ctrl_meta: Control metadata header description
 */
struct singlenode_desc_norm {
	__u8 dmas_enable[IMG_MAX_HW_DMAS];
	struct header_desc_norm dmas[IMG_MAX_HW_DMAS];
	struct header_desc_norm tuning_meta;
	struct header_desc_norm ctrl_meta;
};

#endif
