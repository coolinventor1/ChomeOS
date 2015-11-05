/*
 * Copyright (c) 2015 MediaTek Inc.
 * Author: Jungchang Tsao <jungchang.tsao@mediatek.com>
 *         Daniel Hsiao <daniel.hsiao@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef _VENC_H264_IF_H_
#define _VENC_H264_IF_H_

#include "venc_drv_base.h"
#include "mtk_vpu_venc_h264.h"

/*
 * struct venc_h264_vpu_inst - h264 encoder VPU driver instance
 * @wq_hd: wait queue used for vpu cmd trigger then wait vpu interrupt done
 * @signaled: flag used for checking vpu interrupt done
 * @failure: flag to show vpu cmd succeeds or not
 * @state: enum venc_ipi_msg_enc_state
 * @bs_size: bitstream size for skip frame case usage
 * @wait_int: flag to wait interrupt done (0: for skip frame case, 1: normal
 *	      case)
 * @id: VPU instance id
 * @drv: driver structure allocated by VPU side and shared to AP side for
 *	 control and info share
 */
struct venc_h264_vpu_inst {
	wait_queue_head_t wq_hd;
	int signaled;
	int failure;
	int state;
	int bs_size;
	int wait_int;
	unsigned int id;
	struct venc_h264_vpu_drv *drv;
};

/*
 * struct venc_h264_handle - h264 encoder AP driver handle
 * @hw_base: h264 encoder hardware register base
 * @work_bufs: working buffer
 * @pps_buf: buffer to store the pps bitstream
 * @work_buf_allocated: working buffer allocated flag
 * @frm_cnt: encoded frame count
 * @prepend_hdr: when the v4l2 layer send VENC_SET_PARAM_PREPEND_HEADER cmd
 *  through h264_enc_set_param interface, it will set this flag and prepend the
 *  sps/pps in h264_enc_encode function.
 * @is_key_frm: key frame flag
 * @vpu_inst: VPU instance to exchange information between AP and VPU
 * @ctx: context for v4l2 layer integration
 * @dev: device for v4l2 layer integration
 */
struct venc_h264_handle {
	void __iomem *hw_base;
	struct mtk_vcodec_mem work_bufs[VENC_H264_VPU_WORK_BUF_MAX];
	struct mtk_vcodec_mem pps_buf;
	bool work_buf_allocated;
	unsigned int frm_cnt;
	unsigned int prepend_hdr;
	unsigned int is_key_frm;
	struct venc_h264_vpu_inst vpu_inst;
	void *ctx;
	struct platform_device *dev;
};

struct venc_common_if *get_h264_enc_comm_if(void);

int h264_enc_vpu_init(struct venc_h264_handle *handle);
int h264_enc_vpu_set_param(struct venc_h264_handle *handle, unsigned int id, void *param);
int h264_enc_vpu_encode(struct venc_h264_handle *handle, unsigned int bs_mode,
			struct venc_frm_buf *frm_buf,
			struct mtk_vcodec_mem *bs_buf,
			unsigned int *bs_size);
int h264_enc_vpu_deinit(struct venc_h264_handle *handle);

#endif
