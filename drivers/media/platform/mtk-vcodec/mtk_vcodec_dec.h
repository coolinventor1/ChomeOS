/*
 * Copyright (c) 2016 MediaTek Inc.
 * Author: PC Chen <pc.chen@mediatek.com>
 *         Tiffany Lin <tiffany.lin@mediatek.com>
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

#ifndef _MTK_VCODEC_DEC_H_
#define _MTK_VCODEC_DEC_H_

#include <media/videobuf2-core.h>
#include <media/videobuf2-v4l2.h>

#define VCODEC_CAPABILITY_4K_DISABLED	0x10
#define VCODEC_DEC_4K_CODED_WIDTH	4096U
#define VCODEC_DEC_4K_CODED_HEIGHT	2304U
#define MTK_VDEC_MAX_W	2048U
#define MTK_VDEC_MAX_H	1088U

#define MTK_VDEC_IRQ_STATUS_DEC_SUCCESS        0x10000

#define VALID_CID_CONTROL(ctx, ctrl)					\
	if (!ctx->ctrls[(ctrl)]) {					\
		mtk_v4l2_err("Invalid " #ctrl " control\n"); \
		ret = -EINVAL; \
	}

/**
 * struct mtk_slice_control  - CID control type
 * @id	: CID control id
 * @v4l2_ctrl_type	: CID control type
 * @name      : CID control name
 * @elem_size      : CID control size of each element
 */
struct mtk_slice_control {
	u32	id;
	enum v4l2_ctrl_type type;
	const char *name;
	u32	elem_size;
};

/**
 * struct vdec_fb  - decoder frame buffer
 * @base_y	: Y plane memory info
 * @base_c	: C plane memory info
 * @status      : frame buffer status (vdec_fb_status)
 */
struct vdec_fb {
	struct mtk_vcodec_mem	base_y;
	struct mtk_vcodec_mem	base_c;
	unsigned int	status;
};

/**
 * struct mtk_video_dec_buf - Private data related to each VB2 buffer.
 * @vb:		VB2 buffer
 * @list:	link list
 * @timestamp:	current capture buffer timestamp
 * @used:	Capture buffer contain decoded frame data and keep in
 *			codec data structure
 * @ready_to_display:	Capture buffer not display yet
 * @queued_in_vb2:	Capture buffer is queue in vb2
 * @queued_in_v4l2:	Capture buffer is in v4l2 driver, but not in vb2
 *			queue yet
 * @lastframe:		Intput buffer is last buffer - EOS
 * @error:		An unrecoverable error occurs on this buffer.
 * @frame_buffer:	Decode status, and buffer information of Capture buffer
 *
 * Note : These status information help us track and debug buffer state
 */
struct mtk_video_dec_buf {
	struct vb2_v4l2_buffer	vb;
	struct list_head	list;
	u64			timestamp;

	bool	used;
	bool	ready_to_display;
	bool	queued_in_vb2;
	bool	queued_in_v4l2;
	bool	lastframe;
	bool	error;
	struct vdec_fb	frame_buffer;
};

/**
 * struct mtk_video_dec_bs - Private data related to each VB2 buffer.
 * @vb:		VB2 buffer
 * @list:	link list
 * @timestamp:	Output buffer timestamp
 * @used:	Output buffer queued to framework
 * @lastframe:		Intput buffer is last buffer - EOS
 * @error:		An unrecoverable error occurs on this buffer.
 * @bs_buffer:	Output buffer info
 *
 * Note : These status information help us track and debug buffer state
 */
struct mtk_video_dec_bs {
	struct vb2_v4l2_buffer	vb;
	struct list_head	list;
	u64			timestamp;

	bool	used;
	bool	lastframe;
	bool	error;
	struct mtk_vcodec_mem bs_buffer;
};

extern const struct v4l2_ioctl_ops mtk_vdec_ioctl_frame_ops;
extern const struct v4l2_m2m_ops mtk_vdec_m2m_frame_ops;
extern const struct v4l2_ioctl_ops mtk_vdec_ioctl_req_ops;
extern const struct v4l2_m2m_ops mtk_vdec_m2m_req_ops;

/*
 * mtk_vdec_lock/mtk_vdec_unlock are for ctx instance to
 * get/release lock before/after access decoder hw.
 * mtk_vdec_lock get decoder hw lock and set curr_ctx
 * to ctx instance that get lock
 */
void mtk_vdec_unlock(struct mtk_vcodec_ctx *ctx);
void mtk_vdec_lock(struct mtk_vcodec_ctx *ctx);
void mtk_vcodec_dec_release(struct mtk_vcodec_ctx *ctx);
struct mtk_q_data *mtk_vdec_get_q_data(struct mtk_vcodec_ctx *ctx,
				enum v4l2_buf_type type);
void clean_display_buffer(struct mtk_vcodec_ctx *ctx);
void clean_free_buffer(struct mtk_vcodec_ctx *ctx);
void mtk_vdec_queue_res_chg_event(struct mtk_vcodec_ctx *ctx);
int mtk_vdec_pic_info_update(struct mtk_vcodec_ctx *ctx);
int vidioc_try_decoder_cmd(struct file *file, void *priv,
				struct v4l2_decoder_cmd *cmd);
int vidioc_decoder_cmd(struct file *file, void *priv,
				struct v4l2_decoder_cmd *cmd);
int vidioc_vdec_g_fmt(struct file *file, void *priv,
				struct v4l2_format *f);
int vb2ops_vdec_buf_prepare(struct vb2_buffer *vb);
int vb2ops_vdec_start_streaming(struct vb2_queue *q,
				unsigned int count);
void mtk_vdec_flush_decoder(struct mtk_vcodec_ctx *ctx);
int m2mops_vdec_job_ready(void *m2m_priv);
void m2mops_vdec_job_abort(void *priv);
int vidioc_vdec_qbuf(struct file *file, void *priv,
				struct v4l2_buffer *buf);
int vidioc_vdec_dqbuf(struct file *file, void *priv,
			     struct v4l2_buffer *buf);
int vidioc_vdec_querycap(struct file *file, void *priv,
				struct v4l2_capability *cap);
int vidioc_vdec_s_selection(struct file *file, void *priv,
				struct v4l2_selection *s);
int vidioc_vdec_g_selection(struct file *file, void *priv,
				struct v4l2_selection *s);
int vb2ops_vdec_queue_setup(struct vb2_queue *vq,
				unsigned int *nbuffers, unsigned int *nplanes,
				unsigned int sizes[], struct device *alloc_devs[]);
void m2mops_vdec_lock(void *m2m_priv);
void m2mops_vdec_unlock(void *m2m_priv);
int vidioc_vdec_subscribe_evt(struct v4l2_fh *fh,
				const struct v4l2_event_subscription *sub);
int vidioc_enum_framesizes(struct file *file, void *priv,
				struct v4l2_frmsizeenum *fsize);
struct mtk_video_fmt *mtk_vdec_find_format(struct v4l2_format *f,
				struct mtk_dec_params *dec_params);
int vidioc_try_fmt(struct v4l2_format *f, struct mtk_video_fmt *fmt);
int vidioc_try_fmt_vid_cap_mplane(struct file *file, void *priv,
				struct v4l2_format *f);
int vidioc_try_fmt_vid_out_mplane(struct file *file, void *priv,
				struct v4l2_format *f);
int vidioc_vdec_enum_fmt_vid_cap_mplane(struct file *file,
				void *pirv,	struct v4l2_fmtdesc *f);
int vidioc_vdec_enum_fmt_vid_out_mplane(struct file *file,
				void *priv,	struct v4l2_fmtdesc *f);

int mtk_vdec_set_req_default_params(struct mtk_vcodec_ctx *ctx);
int mtk_vdec_set_frame_default_params(struct mtk_vcodec_ctx *ctx);

#endif /* _MTK_VCODEC_DEC_H_ */
