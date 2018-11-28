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

#include <media/v4l2-event.h>
#include <media/v4l2-mem2mem.h>
#include <media/videobuf2-dma-contig.h>
#include <linux/semaphore.h>

#include "mtk_vcodec_drv.h"
#include "mtk_vcodec_dec.h"
#include "mtk_vcodec_intr.h"
#include "mtk_vcodec_util.h"
#include "vdec_drv_if.h"
#include "mtk_vcodec_dec_pm.h"

#define OUT_FMT_IDX	0
#define CAP_FMT_IDX	1

#define MTK_VDEC_MIN_W	64U
#define MTK_VDEC_MIN_H	64U
#define DFT_CFG_WIDTH	MTK_VDEC_MIN_W
#define DFT_CFG_HEIGHT	MTK_VDEC_MIN_H

static const struct mtk_slice_control mtk_slice_controls[] = {
	[MTK_SLICE_CTRL_DEC_H264_SPS] = {
		.id		= V4L2_CID_MPEG_VIDEO_H264_SPS,
		.type = V4L2_CTRL_TYPE_H264_SPS,
		.name = "H264 SPS Parameters",
		.elem_size	= sizeof(struct v4l2_ctrl_h264_sps),
	},
	[MTK_SLICE_CTRL_DEC_H264_PPS] = {
		.id 	= V4L2_CID_MPEG_VIDEO_H264_PPS,
		.type = V4L2_CTRL_TYPE_H264_PPS,
		.name = "H264 PPS Parameters",
		.elem_size	= sizeof(struct v4l2_ctrl_h264_pps),
	},
	[MTK_SLICE_CTRL_DEC_H264_SCALING_MATRIX] = {
		.id		= V4L2_CID_MPEG_VIDEO_H264_SCALING_MATRIX,
		.type = V4L2_CTRL_TYPE_H264_SCALING_MATRIX,
		.name = "H264 Scaling Matrix",
		.elem_size	= sizeof(struct v4l2_ctrl_h264_scaling_matrix),
	},
	[MTK_SLICE_CTRL_DEC_H264_SLICE_PARAM] = {
		.id		= V4L2_CID_MPEG_VIDEO_H264_SLICE_PARAM,
		.type = V4L2_CTRL_TYPE_H264_SLICE_PARAM,
		.name = "H264 Slice Parameters",
		.elem_size	= sizeof(struct v4l2_ctrl_h264_slice_param),
	},
	[MTK_SLICE_CTRL_DEC_H264_DECODE_PARAM] = {
		.id		= V4L2_CID_MPEG_VIDEO_H264_DECODE_PARAM,
		.type = V4L2_CTRL_TYPE_H264_DECODE_PARAM,
		.name = "H264 Decode Parameters",
		.elem_size	= sizeof(struct v4l2_ctrl_h264_decode_param),
	},
	[MTK_MIN_BUFFERS_FOR_CAPTURE] = {
		.id		= V4L2_CID_MIN_BUFFERS_FOR_CAPTURE,
		.type = V4L2_CTRL_TYPE_INTEGER,
		.name = "MIN Buffers For Capture",
	},
};

static struct mtk_video_fmt mtk_video_formats[] = {
	{
		.fourcc = V4L2_PIX_FMT_H264_SLICE,
		.type = MTK_FMT_DEC,
		.num_planes = 1,
	},
	{
		.fourcc = V4L2_PIX_FMT_NV12,//.fourcc = V4L2_PIX_FMT_MT21C,
		.type = MTK_FMT_FRAME,
		.num_planes = 1,
	},
};

static struct mtk_codec_framesizes mtk_vdec_framesizes[] = {
	{
		.fourcc	= V4L2_PIX_FMT_H264_SLICE,
		.stepwise = {  MTK_VDEC_MIN_W, MTK_VDEC_MAX_W, 16,
				MTK_VDEC_MIN_H, MTK_VDEC_MAX_H, 16 },
	},
};

#define NUM_SUPPORTED_FRAMESIZE ARRAY_SIZE(mtk_vdec_framesizes)
#define NUM_FORMATS ARRAY_SIZE(mtk_video_formats)

struct mtk_vcodec_mem *vdec_get_src_buffer(struct mtk_vcodec_ctx *ctx)
{
	struct mtk_vcodec_mem *bs_buf;
	struct vb2_v4l2_buffer	*vb2_v4l2;
	struct vb2_buffer *src_buf;
	struct mtk_video_dec_bs *vdec_bs_buf;
	
	vb2_v4l2 = v4l2_m2m_next_src_buf(ctx->m2m_ctx);
	if (src_buf == NULL) {
		mtk_v4l2_debug(1, "[%d] src_buf empty!!", ctx->id);
		return NULL;
	} else {
		src_buf = &vb2_v4l2->vb2_buf;
		vdec_bs_buf = container_of(vb2_v4l2, struct mtk_video_dec_bs, vb);

		if (vdec_bs_buf->lastframe) {
			mtk_v4l2_debug(1, "Got empty flush input buffer.");
			//src_buf = v4l2_m2m_src_buf_remove(ctx->m2m_ctx);
			//vdec_if_set_param(ctx, SET_PARAM_OUT_BUFFER_ADDR, NULL);
			v4l2_m2m_job_finish(ctx->dev->m2m_dev_dec, ctx->m2m_ctx);
			return NULL;
		}
		bs_buf = &vdec_bs_buf->bs_buffer;
		bs_buf->va = vb2_plane_vaddr(src_buf, 0);
		bs_buf->dma_addr = vb2_dma_contig_plane_dma_addr(src_buf, 0);
		bs_buf->size = (size_t)src_buf->planes[0].bytesused;;
		if (!bs_buf->va) {
			mtk_v4l2_err("[%d] id=%d src_addr is NULL!!",
				ctx->id, src_buf->index);
		}

		mtk_v4l2_debug(1, "[%d] Bitstream VA=%p DMA=%pad Size=%zx vb=%p",
			ctx->id, bs_buf->va, &bs_buf->dma_addr, bs_buf->size, src_buf);
		vdec_bs_buf->used = true;
	}

	return bs_buf;
}

struct vdec_fb *vdec_get_dst_buffer(struct mtk_vcodec_ctx *ctx)
{
	struct vb2_buffer *dst_buf;
	struct mtk_video_dec_buf *framebuf;
	struct vdec_fb *pfb;
	struct vb2_v4l2_buffer *vb2_v4l2;

	down(&ctx->dec_params.cap_count_sem);
	vb2_v4l2 = v4l2_m2m_next_dst_buf(ctx->m2m_ctx);
	if (vb2_v4l2 == NULL) {
		mtk_v4l2_debug(1, "[%d] dst_buf empty!!", ctx->id);
		return NULL;
	} else {
		dst_buf = &vb2_v4l2->vb2_buf;
		framebuf = container_of(vb2_v4l2, struct mtk_video_dec_buf, vb);

		pfb = &framebuf->frame_buffer;
		pfb->base_y.va = vb2_plane_vaddr(dst_buf, 0);
		pfb->base_y.dma_addr = vb2_dma_contig_plane_dma_addr(dst_buf, 0);
		//pfb->base_y.size = ctx->picinfo.y_bs_sz + ctx->picinfo.y_len_sz;
		pfb->base_y.size = ctx->q_data[MTK_Q_DATA_DST].sizeimage[0];

		if (ctx->q_data[MTK_Q_DATA_DST].fmt->num_planes == 2) {
			pfb->base_c.va = vb2_plane_vaddr(dst_buf, 1);
			pfb->base_c.dma_addr = vb2_dma_contig_plane_dma_addr(dst_buf, 1);
			//pfb->base_c.size = ctx->picinfo.c_bs_sz + ctx->picinfo.c_len_sz;
			pfb->base_c.size = ctx->q_data[MTK_Q_DATA_DST].sizeimage[1];
		}
		mtk_v4l2_debug(1,
			"id=%d Framebuf  pfb=%p VA=%p Y_DMA=%pad C_DMA=%pad Size=%zx frame_count = %d",
			dst_buf->index, pfb,
			pfb->base_y.va, &pfb->base_y.dma_addr,
			&pfb->base_c.dma_addr, pfb->base_y.size, ctx->decoded_frame_cnt);
	}

	return pfb;
}

void vdec_free_bs_buffer(struct mtk_vcodec_ctx *ctx, 
				struct mtk_vcodec_mem *bs_buffer, int flags)
{
	struct mtk_video_dec_bs *vdec_bs_buf;

	if (bs_buffer == NULL) {
		mtk_v4l2_err("Free bitstream buffer fail.");
		return;
	}

	vdec_bs_buf = container_of(bs_buffer, struct mtk_video_dec_bs,
					bs_buffer);
	if (vdec_bs_buf->used) {
		vb2_set_plane_payload(&vdec_bs_buf->vb.vb2_buf, 0, 0);
	
		mtk_v4l2_debug(2,
				"Free bitsteam buffer id = %d to done_list",
				vdec_bs_buf->vb.vb2_buf.index);

		v4l2_m2m_src_buf_remove(ctx->m2m_ctx);
		if (flags) {
			v4l2_m2m_buf_done(&vdec_bs_buf->vb, VB2_BUF_STATE_ERROR);
			if (flags == -EIO)
				vdec_bs_buf->error = true;
		} else
			v4l2_m2m_buf_done(&vdec_bs_buf->vb, VB2_BUF_STATE_DONE);
		vdec_bs_buf->used = false;
	} else
		mtk_v4l2_err("Free bitsteam buffer id = %d not used",
				vdec_bs_buf->vb.vb2_buf.index);
}

void vdec_free_frame_buffer(struct mtk_vcodec_ctx *ctx,
				struct vdec_fb *frame_buffer, int flags)
{
	struct mtk_video_dec_buf *vdec_frame_buf;

	if (frame_buffer == NULL) {
		mtk_v4l2_err("Free frame buffer fail.");
		return;
	}

	vdec_frame_buf = container_of(frame_buffer, struct mtk_video_dec_buf,
					frame_buffer);
	if (vdec_frame_buf->used) {
		vb2_set_plane_payload(&vdec_frame_buf->vb.vb2_buf, 0, 0);
	
		mtk_v4l2_debug(2,
				"Free frame buffer id = %d to done_list",
				vdec_frame_buf->vb.vb2_buf.index);

		v4l2_m2m_dst_buf_remove(ctx->m2m_ctx);
		if (flags == 1)
			vdec_frame_buf->vb.flags |= V4L2_BUF_FLAG_LAST;
		vdec_frame_buf->vb.vb2_buf.timestamp
			= vdec_frame_buf->timestamp;
		v4l2_m2m_buf_done(&vdec_frame_buf->vb, VB2_BUF_STATE_DONE);
		vdec_frame_buf->used = false;
	} else
		mtk_v4l2_err("Free frame buffer id = %d not used",
				vdec_frame_buf->vb.vb2_buf.index);
}

static void mtk_vdec_worker(struct work_struct *work)
{
	struct mtk_vcodec_ctx *ctx = container_of(work, struct mtk_vcodec_ctx,
				decode_work);
	struct mtk_vcodec_dev *dev = ctx->dev;
	struct vb2_buffer *src_buf;
	struct mtk_vcodec_mem *buf;
	bool res_chg = false;
	int ret;
	struct mtk_video_dec_bs *src_buf_info;
	struct vb2_v4l2_buffer *src_vb2_v4l2;

	src_vb2_v4l2 = v4l2_m2m_next_src_buf(ctx->m2m_ctx);
	if (src_vb2_v4l2 == NULL) {
		v4l2_m2m_job_finish(dev->m2m_dev_dec, ctx->m2m_ctx);
		mtk_v4l2_debug(1, "[%d] src_buf empty!!", ctx->id);
		return;
	}

	src_buf = &src_vb2_v4l2->vb2_buf;
	src_buf_info = container_of(src_vb2_v4l2, struct mtk_video_dec_bs, vb);

	mtk_v4l2_debug(3, "===>[%d] vdec_if_req_decode() ===>", ctx->id);
	mtk_v4l2_debug(3, "[%d] (%d) id=%d, vb=%p buf_info = %p",
			ctx->id, src_buf->vb2_queue->type,
			src_buf->index, src_buf, src_buf_info);

	if (src_buf_info->lastframe) {
		mtk_v4l2_debug(1, "Got empty flush input buffer.");

		vdec_if_req_decode(ctx, NULL, &res_chg);
		v4l2_m2m_job_finish(dev->m2m_dev_dec, ctx->m2m_ctx);
		return;
	}
	src_buf_info->timestamp = src_buf_info->vb.vb2_buf.timestamp;
	buf = &src_buf_info->bs_buffer;
	buf->va = vb2_plane_vaddr(src_buf, 0);
	buf->dma_addr = vb2_dma_contig_plane_dma_addr(src_buf, 0);
	buf->size = (size_t)src_buf->planes[0].bytesused;
	if (!buf->va) {
		v4l2_m2m_job_finish(dev->m2m_dev_dec, ctx->m2m_ctx);
		mtk_v4l2_err("[%d] id=%d src_addr is NULL!!",
				ctx->id, src_buf->index);
		return;
	}

	mtk_v4l2_debug(3, "[%d] Bitstream VA=%p DMA=%pad Size=%zx vb=%p",
			ctx->id, buf->va, &buf->dma_addr, buf->size, src_buf);
	ret = vdec_if_req_decode(ctx, buf, &res_chg);

	if (ret) {
		mtk_v4l2_err(
			" <===[%d], src_buf[%d] sz=0x%zx pts=%llu vdec_if_decode() ret=%d res_chg=%d===>",
			ctx->id,
			src_buf->index,
			buf->size,
			src_buf_info->vb.vb2_buf.timestamp,
			ret, res_chg);
		//vb2_v4l2_buffer = v4l2_m2m_src_buf_remove(ctx->m2m_ctx);
		if (ret == -EIO) {
			mutex_lock(&ctx->lock);
			src_buf_info->error = true;
			mutex_unlock(&ctx->lock);
		}
		//v4l2_m2m_buf_done(&src_buf_info->vb, VB2_BUF_STATE_ERROR);
	} else if (res_chg == false) {
		/*
		 * we only return src buffer with VB2_BUF_STATE_DONE
		 * when decode success without resolution change
		 */
		//vb2_v4l2_buffer = v4l2_m2m_src_buf_remove(ctx->m2m_ctx);
		//v4l2_m2m_buf_done(&src_buf_info->vb, VB2_BUF_STATE_DONE);
	}

	if (!ret && res_chg) {
		//mtk_vdec_pic_info_update(ctx);
		/*
		 * On encountering a resolution change in the stream.
		 * The driver must first process and decode all
		 * remaining buffers from before the resolution change
		 * point, so call flush decode here
		 */
		//mtk_vdec_flush_decoder(ctx);
		/*
		 * After all buffers containing decoded frames from
		 * before the resolution change point ready to be
		 * dequeued on the CAPTURE queue, the driver sends a
		 * V4L2_EVENT_SOURCE_CHANGE event for source change
		 * type V4L2_EVENT_SRC_CH_RESOLUTION
		 */
		//mtk_vdec_queue_res_chg_event(ctx);
	}
	v4l2_m2m_job_finish(dev->m2m_dev_dec, ctx->m2m_ctx);
}

static int vidioc_vdec_s_fmt(struct file *file, void *priv,
			     struct v4l2_format *f)
{
	struct mtk_vcodec_ctx *ctx = fh_to_ctx(priv);
	struct v4l2_pix_format_mplane *pix_mp;
	struct mtk_q_data *q_data, *out_q_data;
	int ret = 0, width = 0, height = 0;
	struct mtk_video_fmt *fmt;
	struct mtk_dec_params *dec_params = &ctx->dec_params;

	mtk_v4l2_debug(3, "[%d]", ctx->id);

	q_data = mtk_vdec_get_q_data(ctx, f->type);
	if (!q_data)
		return -EINVAL;

	pix_mp = &f->fmt.pix_mp;
	if ((f->type == V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE) &&
	    vb2_is_busy(&ctx->m2m_ctx->out_q_ctx.q)) {
		mtk_v4l2_err("out_q_ctx buffers already requested");
		ret = -EBUSY;
	}

	if ((f->type == V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE) &&
	    vb2_is_busy(&ctx->m2m_ctx->cap_q_ctx.q)) {
		mtk_v4l2_err("cap_q_ctx buffers already requested");
		ret = -EBUSY;
	}

	fmt = mtk_vdec_find_format(f, dec_params);
	if (fmt == NULL) {
		if (f->type == V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE) {
			f->fmt.pix.pixelformat =
				mtk_video_formats[OUT_FMT_IDX].fourcc;
			fmt = mtk_vdec_find_format(f, dec_params);
		} else if (f->type == V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE) {
			f->fmt.pix.pixelformat =
				mtk_video_formats[CAP_FMT_IDX].fourcc;
			fmt = mtk_vdec_find_format(f, dec_params);
		}
	}

	if (f->type == V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE) {
		width = pix_mp->width;
		height = pix_mp->height;
		out_q_data = mtk_vdec_get_q_data(ctx, V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE);
		if (!out_q_data)
			return -EINVAL;
	}
	q_data->fmt = fmt;
	vidioc_try_fmt(f, q_data->fmt);
	if (f->type == V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE) {
		q_data->sizeimage[0] = pix_mp->plane_fmt[0].sizeimage;
		q_data->coded_width = pix_mp->width;
		q_data->coded_height = pix_mp->height;

		ctx->colorspace = f->fmt.pix_mp.colorspace;
		ctx->ycbcr_enc = f->fmt.pix_mp.ycbcr_enc;
		ctx->quantization = f->fmt.pix_mp.quantization;
		ctx->xfer_func = f->fmt.pix_mp.xfer_func;

		if (ctx->state == MTK_STATE_FREE) {
			ret = vdec_if_init(ctx, q_data->fmt->fourcc);
			if (ret) {
				mtk_v4l2_err("[%d]: vdec_if_init() fail ret=%d",
					ctx->id, ret);
				return -EINVAL;
			}
			ctx->state = MTK_STATE_INIT;
		}
	} else {
		ctx->picinfo.pic_w = width;
		ctx->picinfo.pic_h = height;

		if (vdec_if_get_param(ctx, GET_PARAM_PIC_INFO, &ctx->picinfo)) {
				mtk_v4l2_err("[%d]Error!! Cannot get param : GET_PARAM_PICTURE_INFO ERR",
						ctx->id);
				return -EINVAL;
		}

		ctx->last_decoded_picinfo = ctx->picinfo;
		if (pix_mp->num_planes == 1) {
			ctx->q_data[MTK_Q_DATA_DST].sizeimage[0] =
							ctx->picinfo.y_bs_sz +
							ctx->picinfo.c_bs_sz +
							ctx->picinfo.y_len_sz +
							ctx->picinfo.c_len_sz;
			ctx->q_data[MTK_Q_DATA_DST].bytesperline[0] =
							ctx->picinfo.buf_w;
		} else {
			ctx->q_data[MTK_Q_DATA_DST].sizeimage[0] =
								ctx->picinfo.y_bs_sz +
								ctx->picinfo.y_len_sz;
			ctx->q_data[MTK_Q_DATA_DST].bytesperline[0] =
								ctx->picinfo.buf_w;
			ctx->q_data[MTK_Q_DATA_DST].sizeimage[1] =
								ctx->picinfo.c_bs_sz +
								ctx->picinfo.c_len_sz;
			ctx->q_data[MTK_Q_DATA_DST].bytesperline[1] =
								ctx->picinfo.buf_w;
		}

		ctx->q_data[MTK_Q_DATA_DST].coded_width= ctx->picinfo.buf_w;
		ctx->q_data[MTK_Q_DATA_DST].coded_height = ctx->picinfo.buf_h;
		mtk_v4l2_debug(2, "[%d] vdec_if_init() num_plane = %d wxh=%dx%d pic wxh=%dx%d sz[0]=0x%x sz[1]=0x%x",
				ctx->id, pix_mp->num_planes,
				ctx->picinfo.buf_w, ctx->picinfo.buf_h,
				ctx->picinfo.pic_w, ctx->picinfo.pic_h,
				ctx->q_data[MTK_Q_DATA_DST].sizeimage[0],
				ctx->q_data[MTK_Q_DATA_DST].sizeimage[1]);
	}
	return 0;
}

static void vb2ops_vdec_buf_queue(struct vb2_buffer *vb)
{
	struct mtk_vcodec_ctx *ctx = vb2_get_drv_priv(vb->vb2_queue);
	struct vb2_v4l2_buffer *vb2_v4l2 = NULL;
	struct mtk_video_dec_buf *dst_buf = NULL;
	struct mtk_video_dec_bs *src_buf = NULL;

	mtk_v4l2_debug(3, "[%d] (%d) id=%d, vb=%p",
			ctx->id, vb->vb2_queue->type,
			vb->index, vb);

	/*
	 * check if this buffer is ready to be used after decode
	 */
	vb2_v4l2 = to_vb2_v4l2_buffer(vb);
	if (vb->vb2_queue->type != V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE) {
		dst_buf = container_of(vb2_v4l2, struct mtk_video_dec_buf, vb);
		mutex_lock(&ctx->dec_params.cap_buf_lock);
		if (dst_buf->used)
			mtk_v4l2_err("Capture buffer still in used (%d).", vb->index);
		else {
			dst_buf->used = true;
			v4l2_m2m_buf_queue(ctx->m2m_ctx, vb2_v4l2);
			up(&ctx->dec_params.cap_count_sem);
		}
		mutex_unlock(&ctx->dec_params.cap_buf_lock);
		return;
	}

	src_buf = container_of(vb2_v4l2, struct mtk_video_dec_bs, vb);
	mutex_lock(&ctx->dec_params.out_buf_lock);
	if (src_buf->used)
		mtk_v4l2_err("Output buffer still in used (%d).", vb->index);
	else {
		src_buf->used = true;
		v4l2_m2m_buf_queue(ctx->m2m_ctx, vb2_v4l2);
	}
	mutex_unlock(&ctx->dec_params.out_buf_lock);

	mtk_v4l2_debug(3, "(%d) id=%d, bs=%p used = %d last_frame = %d",
		vb->vb2_queue->type,
		vb->index, src_buf, src_buf->used, src_buf->lastframe);

	if (ctx->state == MTK_STATE_INIT ) {
		ctx->state = MTK_STATE_HEADER;
		mtk_v4l2_debug(1, "Init driver from init to header.");
	} else
		mtk_v4l2_debug(3, "[%d] already init driver %d",
				ctx->id, ctx->state);

}

static void vb2ops_vdec_buf_finish(struct vb2_buffer *vb)
{
	struct mtk_vcodec_ctx *ctx = vb2_get_drv_priv(vb->vb2_queue);
	struct vb2_v4l2_buffer *vb2_v4l2;
	struct mtk_video_dec_buf *frame_buf;
	struct mtk_video_dec_bs *bs_buf;
	bool buf_error;

	vb2_v4l2 = container_of(vb, struct vb2_v4l2_buffer, vb2_buf);
	if (vb->vb2_queue->type == V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE) {
		frame_buf = container_of(vb2_v4l2,
					struct mtk_video_dec_buf, vb);
		buf_error = frame_buf->error;
	} else {
		bs_buf = container_of(vb2_v4l2,
					struct mtk_video_dec_bs, vb);
		buf_error = bs_buf->error;
	}

	if (buf_error) {
		mtk_v4l2_err("Unrecoverable error on buffer.");
		ctx->state = MTK_STATE_ABORT;
	}
}

static int vb2ops_vdec_buf_init(struct vb2_buffer *vb)
{
	struct vb2_v4l2_buffer *vb2_v4l2 = container_of(vb,
					struct vb2_v4l2_buffer, vb2_buf);
	struct mtk_video_dec_buf *frame_buf;
	struct mtk_video_dec_bs *bs_buf;

	if (vb->vb2_queue->type == V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE) {
		frame_buf = container_of(vb2_v4l2,
					struct mtk_video_dec_buf, vb);
		frame_buf->used = false;
	} else {
		bs_buf = container_of(vb2_v4l2,
					struct mtk_video_dec_bs, vb);
		bs_buf->lastframe = false;
		bs_buf->used = false;
	}

	return 0;
}

static void vb2ops_vdec_stop_streaming(struct vb2_queue *q)
{
	struct vb2_v4l2_buffer *src_vb2_v4l2 = NULL, *dst_vb2_v4l2 = NULL;
	struct mtk_vcodec_ctx *ctx = vb2_get_drv_priv(q);
	bool res_chg;
	int ret = 0;

	mtk_v4l2_debug(3, "[%d] (%d) state=(%x) ctx->decoded_frame_cnt=%d",
			ctx->id, q->type, ctx->state, ctx->decoded_frame_cnt);

	if (q->type == V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE) {
		while ((src_vb2_v4l2 = v4l2_m2m_src_buf_remove(ctx->m2m_ctx))) {
			struct mtk_video_dec_bs *buf_info = container_of(
					src_vb2_v4l2, struct mtk_video_dec_bs, vb);
			if (!buf_info->lastframe)
				v4l2_m2m_buf_done(src_vb2_v4l2, VB2_BUF_STATE_ERROR);
		}
		return;
	}

	if (ctx->state >= MTK_STATE_HEADER) {

		/* Until STREAMOFF is called on the CAPTURE queue
		 * (acknowledging the event), the driver operates
		 * as if the resolution hasn't changed yet, i.e.
		 * VIDIOC_G_FMT< etc. return previous resolution.
		 * So we update picinfo here
		 */
		ctx->picinfo = ctx->last_decoded_picinfo;

		mtk_v4l2_debug(2,
				"[%d]-> new(%d,%d), old(%d,%d), real(%d,%d)",
				ctx->id, ctx->last_decoded_picinfo.pic_w,
				ctx->last_decoded_picinfo.pic_h,
				ctx->picinfo.pic_w, ctx->picinfo.pic_h,
				ctx->last_decoded_picinfo.buf_w,
				ctx->last_decoded_picinfo.buf_h);

		ret = vdec_if_req_decode(ctx, NULL, &res_chg);
		if (ret)
			mtk_v4l2_err("DecodeFinal failed, ret=%d", ret);
	}
	ctx->state = MTK_STATE_FLUSH;

	while ((dst_vb2_v4l2 = v4l2_m2m_dst_buf_remove(ctx->m2m_ctx))) {
		vb2_set_plane_payload(&dst_vb2_v4l2->vb2_buf, 0, 0);
		if (ctx->q_data[MTK_Q_DATA_DST].fmt->num_planes == 2)
			vb2_set_plane_payload(&dst_vb2_v4l2->vb2_buf, 1, 0);
		v4l2_m2m_buf_done(dst_vb2_v4l2, VB2_BUF_STATE_ERROR);
	}

}

static void m2mops_vdec_device_run(void *priv)
{
	struct mtk_vcodec_ctx *ctx = priv;
	struct mtk_vcodec_dev *dev = ctx->dev;

	queue_work(dev->decode_workqueue, &ctx->decode_work);
}

static int mtk_vdec_g_v_ctrl(struct v4l2_ctrl *ctrl)
{
	struct mtk_vcodec_ctx *ctx = ctrl_to_ctx(ctrl);
	int ret = 0;

	switch (ctrl->id) {
	case V4L2_CID_MIN_BUFFERS_FOR_CAPTURE:
		if (ctx->state >= MTK_STATE_HEADER) {
			ctrl->val = ctx->dpb_size;
		} else {
			mtk_v4l2_debug(0, "Seqinfo not ready");
			ctrl->val = 0;
		}
		break;
	default:
		ret = -EINVAL;
	}
	return ret;
}

static int mtk_vdec_s_ctrl(struct v4l2_ctrl *ctrl)
{
	struct mtk_vcodec_ctx *ctx = ctrl_to_ctx(ctrl);
	int ret = 0;

	mtk_v4l2_debug(4, "[%d] ctrl_id = 0x%x addr = %p %d",
		ctx->id, ctrl->id,
		ctrl->p_cur.p, *(unsigned int*)(ctrl->p_cur.p));
	switch (ctrl->id) {
	case V4L2_CID_MPEG_VIDEO_H264_SPS:
		VALID_CID_CONTROL(ctx, MTK_SLICE_CTRL_DEC_H264_SPS);
		break;
	case V4L2_CID_MPEG_VIDEO_H264_PPS:
		VALID_CID_CONTROL(ctx, MTK_SLICE_CTRL_DEC_H264_PPS);
		break;
	case V4L2_CID_MPEG_VIDEO_H264_SCALING_MATRIX:
		VALID_CID_CONTROL(ctx, MTK_SLICE_CTRL_DEC_H264_SCALING_MATRIX);
		break;
	case V4L2_CID_MPEG_VIDEO_H264_SLICE_PARAM:
		VALID_CID_CONTROL(ctx, MTK_SLICE_CTRL_DEC_H264_SLICE_PARAM);
		break;
	case V4L2_CID_MPEG_VIDEO_H264_DECODE_PARAM:
		VALID_CID_CONTROL(ctx, MTK_SLICE_CTRL_DEC_H264_DECODE_PARAM);
		break;
	default:
		mtk_v4l2_err("ctrl-id=%d not support!", ctrl->id);
		ret = -EINVAL;
		break;
	}

	return ret;
}

static const struct v4l2_ctrl_ops mtk_vcodec_dec_ctrl_ops = {
	.g_volatile_ctrl = mtk_vdec_g_v_ctrl,
	.s_ctrl = mtk_vdec_s_ctrl,
};

static int mtk_vcodec_dec_ctrls_setup(struct mtk_vcodec_ctx *ctx)
{
	struct v4l2_ctrl *ctrl;
	unsigned int num_ctrls = ARRAY_SIZE(mtk_slice_controls);
	unsigned int i;

	v4l2_ctrl_handler_init(&ctx->ctrl_hdl, num_ctrls);

	if (ctx->ctrl_hdl.error) {
		mtk_v4l2_err("v4l2_ctrl_handler_init failed\n");
		return ctx->ctrl_hdl.error;
	}

	for (i = 0; i < num_ctrls; i++) {
		if (mtk_slice_controls[i].type >= V4L2_CTRL_TYPE_H264_SPS) {
			struct v4l2_ctrl_config cfg = { 0 };

			cfg.ops = &mtk_vcodec_dec_ctrl_ops;
			cfg.id = mtk_slice_controls[i].id;
			cfg.elem_size = mtk_slice_controls[i].elem_size;
			cfg.type = mtk_slice_controls[i].type;

			ctx->ctrls[i] = v4l2_ctrl_new_custom(&ctx->ctrl_hdl, &cfg, NULL);
		} else {
			ctrl = v4l2_ctrl_new_std(&ctx->ctrl_hdl,
				&mtk_vcodec_dec_ctrl_ops,
				V4L2_CID_MIN_BUFFERS_FOR_CAPTURE,
				0, 32, 1, 1);
			ctrl->flags |= V4L2_CTRL_FLAG_VOLATILE;
		}

		if (ctx->ctrl_hdl.error) {
			mtk_v4l2_err("Adding control failed %d",
					ctx->ctrl_hdl.error);
			return ctx->ctrl_hdl.error;
		}
	}

	v4l2_ctrl_handler_setup(&ctx->ctrl_hdl);
	return 0;
}

const struct v4l2_m2m_ops mtk_vdec_m2m_req_ops = {
	.device_run	= m2mops_vdec_device_run,
	.job_ready	= m2mops_vdec_job_ready,
	.job_abort	= m2mops_vdec_job_abort,
	.lock		= m2mops_vdec_lock,
	.unlock		= m2mops_vdec_unlock,
};

static const struct vb2_ops mtk_vdec_vb2_req_ops = {
	.queue_setup	= vb2ops_vdec_queue_setup,
	.buf_prepare	= vb2ops_vdec_buf_prepare,
	.buf_queue	= vb2ops_vdec_buf_queue,
	.wait_prepare	= vb2_ops_wait_prepare,
	.wait_finish	= vb2_ops_wait_finish,
	.buf_init	= vb2ops_vdec_buf_init,
	.buf_finish	= vb2ops_vdec_buf_finish,
	.start_streaming	= vb2ops_vdec_start_streaming,
	.stop_streaming	= vb2ops_vdec_stop_streaming,
};

const struct v4l2_ioctl_ops mtk_vdec_ioctl_req_ops = {
	.vidioc_streamon	= v4l2_m2m_ioctl_streamon,
	.vidioc_streamoff	= v4l2_m2m_ioctl_streamoff,
	.vidioc_reqbufs		= v4l2_m2m_ioctl_reqbufs,
	.vidioc_querybuf	= v4l2_m2m_ioctl_querybuf,
	.vidioc_expbuf		= v4l2_m2m_ioctl_expbuf,

	.vidioc_qbuf		= vidioc_vdec_qbuf,
	.vidioc_dqbuf		= vidioc_vdec_dqbuf,

	.vidioc_try_fmt_vid_cap_mplane	= vidioc_try_fmt_vid_cap_mplane,
	.vidioc_try_fmt_vid_out_mplane	= vidioc_try_fmt_vid_out_mplane,

	.vidioc_s_fmt_vid_cap_mplane	= vidioc_vdec_s_fmt,
	.vidioc_s_fmt_vid_out_mplane	= vidioc_vdec_s_fmt,
	.vidioc_g_fmt_vid_cap_mplane	= vidioc_vdec_g_fmt,
	.vidioc_g_fmt_vid_out_mplane	= vidioc_vdec_g_fmt,

	.vidioc_create_bufs		= v4l2_m2m_ioctl_create_bufs,

	.vidioc_enum_fmt_vid_cap_mplane	= vidioc_vdec_enum_fmt_vid_cap_mplane,
	.vidioc_enum_fmt_vid_out_mplane	= vidioc_vdec_enum_fmt_vid_out_mplane,
	.vidioc_enum_framesizes	= vidioc_enum_framesizes,

	.vidioc_querycap		= vidioc_vdec_querycap,
	.vidioc_subscribe_event		= vidioc_vdec_subscribe_evt,
	.vidioc_unsubscribe_event	= v4l2_event_unsubscribe,
	.vidioc_g_selection             = vidioc_vdec_g_selection,
	.vidioc_s_selection             = vidioc_vdec_s_selection,

	.vidioc_decoder_cmd = vidioc_decoder_cmd,
	.vidioc_try_decoder_cmd = vidioc_try_decoder_cmd,
};

struct mtk_vdec_handle vdec_buffer_handle = {
	.get_frame = vdec_get_dst_buffer,
	.free_bs = vdec_free_bs_buffer,
	.free_frame = vdec_free_frame_buffer,
};

static int mtk_vcodec_dec_queue_init(void *priv, struct vb2_queue *src_vq,
			   struct vb2_queue *dst_vq)
{
	struct mtk_vcodec_ctx *ctx = priv;
	int ret = 0;

	mtk_v4l2_debug(3, "[%d]", ctx->id);

	src_vq->type		= V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
	src_vq->io_modes	= VB2_DMABUF | VB2_MMAP;
	src_vq->drv_priv	= ctx;
	src_vq->buf_struct_size = sizeof(struct mtk_video_dec_bs);
	src_vq->ops		= &mtk_vdec_vb2_req_ops;
	src_vq->mem_ops		= &vb2_dma_contig_memops;
	src_vq->timestamp_flags = V4L2_BUF_FLAG_TIMESTAMP_COPY;
	src_vq->lock		= &ctx->dev->dev_mutex;
	src_vq->dev             = &ctx->dev->plat_dev->dev;

	ret = vb2_queue_init(src_vq);
	if (ret) {
		mtk_v4l2_err("Failed to initialize videobuf2 queue(output)");
		return ret;
	}
	dst_vq->type		= V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	dst_vq->io_modes	= VB2_DMABUF | VB2_MMAP;
	dst_vq->drv_priv	= ctx;
	dst_vq->buf_struct_size = sizeof(struct mtk_video_dec_buf);
	dst_vq->ops		= &mtk_vdec_vb2_req_ops;
	dst_vq->mem_ops		= &vb2_dma_contig_memops;
	dst_vq->timestamp_flags = V4L2_BUF_FLAG_TIMESTAMP_COPY;
	dst_vq->lock		= &ctx->dev->dev_mutex;
	dst_vq->dev             = &ctx->dev->plat_dev->dev;

	ret = vb2_queue_init(dst_vq);
	if (ret) {
		vb2_queue_release(src_vq);
		mtk_v4l2_err("Failed to initialize videobuf2 queue(capture)");
	}

	return ret;
}

int mtk_vdec_set_req_default_params(struct mtk_vcodec_ctx *ctx)
{
	struct mtk_q_data *q_data;
	int ret = 0;

	ret = mtk_vcodec_dec_ctrls_setup(ctx);
	if (ret) {
		mtk_v4l2_err("Failed to setup mt vcodec controls");
		return ret;
	}

	ctx->m2m_ctx = v4l2_m2m_ctx_init(ctx->dev->m2m_dev_dec, ctx,
			&mtk_vcodec_dec_queue_init);
	if (IS_ERR((__force void *)ctx->m2m_ctx)) {
		ret = PTR_ERR((__force void *)ctx->m2m_ctx);
		mtk_v4l2_err("Failed to v4l2_m2m_ctx_init() (%d)",
			ret);
		goto err_m2m_ctx_init;
	}

	ctx->m2m_ctx->q_lock = &ctx->dev->dev_mutex;
	ctx->fh.m2m_ctx = ctx->m2m_ctx;
	ctx->fh.ctrl_handler = &ctx->ctrl_hdl;
	INIT_WORK(&ctx->decode_work, mtk_vdec_worker);
	ctx->colorspace = V4L2_COLORSPACE_REC709;
	ctx->ycbcr_enc = V4L2_YCBCR_ENC_DEFAULT;
	ctx->quantization = V4L2_QUANTIZATION_DEFAULT;
	ctx->xfer_func = V4L2_XFER_FUNC_DEFAULT;
	ctx->dec_params.vdec_formats = mtk_video_formats;
	ctx->dec_params.vdec_framesizes = mtk_vdec_framesizes;
	ctx->dec_params.num_formats = NUM_FORMATS;
	ctx->dec_params.num_framesizes = NUM_SUPPORTED_FRAMESIZE;
	ctx->dec_params.vdec_buf_handle = &vdec_buffer_handle;
	sema_init(&ctx->dec_params.cap_count_sem, 0);
	mutex_init(&ctx->dec_params.out_buf_lock);
	mutex_init(&ctx->dec_params.cap_buf_lock);
	v4l2_m2m_set_dst_buffered(ctx->m2m_ctx, 1);

	q_data = &ctx->q_data[MTK_Q_DATA_SRC];
	memset(q_data, 0, sizeof(struct mtk_q_data));
	q_data->visible_width = DFT_CFG_WIDTH;
	q_data->visible_height = DFT_CFG_HEIGHT;
	q_data->fmt = &mtk_video_formats[OUT_FMT_IDX];
	q_data->field = V4L2_FIELD_NONE;

	q_data->sizeimage[0] = DFT_CFG_WIDTH * DFT_CFG_HEIGHT;
	q_data->bytesperline[0] = 0;

	q_data = &ctx->q_data[MTK_Q_DATA_DST];
	memset(q_data, 0, sizeof(struct mtk_q_data));
	q_data->visible_width = DFT_CFG_WIDTH;
	q_data->visible_height = DFT_CFG_HEIGHT;
	q_data->coded_width = DFT_CFG_WIDTH;
	q_data->coded_height = DFT_CFG_HEIGHT;
	q_data->fmt = &mtk_video_formats[CAP_FMT_IDX];
	q_data->field = V4L2_FIELD_NONE;

	v4l_bound_align_image(&q_data->coded_width,
				MTK_VDEC_MIN_W,
				MTK_VDEC_MAX_W, 4,
				&q_data->coded_height,
				MTK_VDEC_MIN_H,
				MTK_VDEC_MAX_H, 5, 6);

	q_data->sizeimage[0] = q_data->coded_width * q_data->coded_height;
	q_data->bytesperline[0] = q_data->coded_width;
	q_data->sizeimage[1] = q_data->sizeimage[0] / 2;
	q_data->bytesperline[1] = q_data->coded_width;
	return ret;

err_m2m_ctx_init:
	v4l2_ctrl_handler_free(&ctx->ctrl_hdl);

	return ret;
}

