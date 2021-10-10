/* SPDX-License-Identifier: GPL-2.0-only */
/* Copyright (c) 2017-2018, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef CAM_JENC_V4L2_HAL_H_
#define CAM_JENC_V4L2_HAL_H_

#include <linux/types.h>
#include <linux/videodev2.h>
#include <media/videobuf2-v4l2.h>
#include <media/v4l2-fh.h>

#include <media/v4l2-ctrls.h>
#include <media/cam_jpeg.h>

#include "cam_hw.h"
#include "cam_hw_intf.h"
#include "cam_context.h"
#include "cam_context_utils.h"
#include "cam_packet_util.h"

#include "cam_jenc_v4l2.h"
#include "cam_jenc_v4l2_defs.h"
#include "cam_jenc_v4l2_common.h"

#define JENC_PAYLOAD_DIV 3 // Chrome: Maximum payload of jpeg buffer

/* JPEG header */
static const u8 jpeg_header[] = {
	0xff, 0xd8,	/* SOI: Start of Image */
	0xff, 0xc0,	/* SOF0: Start of Frame (Baseline DCT) */
	0x00, 0x11,	/* length = 17 bytes (including this length field) */
	0x08,		/* Precision: 8 */
	0x02, 0x80,	/* height = 640 (image rotated) */
	0x01, 0xe0,	/* width = 480 */
	0x03,		/* Number of image components: 3 */
	0x01, 0x21, 0x00, /* ID=1, Subsampling 1x1, Quantization table: 0 */
	0x02, 0x11, 0x01, /* ID=2, Subsampling 2x1, Quantization table: 1 */
	0x03, 0x11, 0x01, /* ID=3, Subsampling 2x1, Quantization table: 1 */
	0xff, 0xda,	/* SOS: Start Of Scan */
	0x00, 0x0c,	/* length = 12 bytes (including this length field) */
	0x03,		/* number of components: 3 */
	0x01, 0x00,	/* selector 1, table 0x00 */
	0x02, 0x11,	/* selector 2, table 0x11 */
	0x03, 0x11,	/* selector 3, table 0x11 */
	0x00, 0x3f,	/* Spectral selection: 0 .. 63 */
	0x00		/* Successive approximation: 0 */
};

struct jenc_bufq {
	struct v4l2_format vf;
	u32 sequence;
	struct {
		dma_addr_t iova;
		size_t length;
		u8 reg_id;
	} mapped[CAM_PACKET_MAX_PLANES];
};

struct jenc_context {
	struct device *dev;
	struct jpeg_encoder *jenc;
	struct v4l2_fh fh;
	struct mutex vb_mutex;
	spinlock_t irqlock;
	struct jenc_bufq bufq[JENC_MAX_ID];
	struct v4l2_ctrl_handler ctrl_hdl;
	struct v4l2_ctrl *quality_ctl;
	u32 quality;
	struct v4l2_selection sel;
	struct cam_hw_intf *hw_priv;
	u32 rmap[JENC_PLN2_RD_VINIT_INT_REG];
	struct device *smmu;
	s32 iommu_hdl;
	size_t result_size;
};

void jenc_hal_setup_fe_engine(struct jenc_context *jctx, struct jenc_bufq *bq);

void jenc_hal_setup_we_engine(struct jenc_context *jctx, struct jenc_bufq *bq);

struct jenc_bufq *jenc_hal_get_bufq(struct jenc_context *jctx,
				    enum jenc_vid_id id);

int jenc_hal_process_exec(struct jenc_context *jctx,
			  struct vb2_v4l2_buffer *src_vb,
			  struct vb2_v4l2_buffer *dst_vb);

void jenc_hal_process_done(struct jenc_context *jctx, bool status);

int jenc_hal_prepare(struct jenc_context *jctx, bool hw_reset);

void jenc_hal_release(struct jenc_context *jctx);

#endif /* CAM_JENC_V4L2_HAL_H_*/
