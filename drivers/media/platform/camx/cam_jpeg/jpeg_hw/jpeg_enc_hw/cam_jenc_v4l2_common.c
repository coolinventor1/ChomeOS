// SPDX-License-Identifier: GPL-2.0-only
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

#include <media/v4l2-common.h>
#include <media/videobuf2-v4l2.h>

#include "cam_jenc_v4l2_hal.h"
#include "cam_jenc_v4l2_common.h"

struct jenc_v4l2_format {
	u32 type;
	u32 fourcc;
	u8  deept[VIDEO_MAX_PLANES];
	u8  x_div[VIDEO_MAX_PLANES];
	u8  y_div[VIDEO_MAX_PLANES];
	enum jenc_vid_id id;
};

static const struct jenc_v4l2_format jenc_src_formats[] = {
	{
		.fourcc	= V4L2_PIX_FMT_NV12,
		.type	= V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE,
		.id	= JENC_SRC_ID,
		.deept	= { 8, 8 },
		.x_div	= { 1, 1 },
		.y_div	= { 1, 2 }
	}, {
		.fourcc	= V4L2_PIX_FMT_NV21,
		.type	= V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE,
		.id	= JENC_SRC_ID,
		.deept	= { 8, 8 },
		.x_div	= { 1, 1 },
		.y_div	= { 1, 2 }
	}
};

#define JENC_NUM_OF_SRC_FORMATS ARRAY_SIZE(jenc_src_formats)

static const struct jenc_v4l2_format jenc_dst_formats[] = {
	{
		.fourcc	= V4L2_PIX_FMT_JPEG,
		.type	= V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE,
		.id	= JENC_DST_ID,
		.deept	= { 24 },
		.x_div	= { 1 },
		.y_div	= { 1 }
	}
};

#define JENC_NUM_OF_DST_FORMATS ARRAY_SIZE(jenc_dst_formats)

static const struct v4l2_frmsizeenum jenc_fsizes[JENC_MAX_ID] = {
	{
		.stepwise = {
			.min_width	= JENC_HW_MIN_WIDTH,
			.max_width	= JENC_HW_MAX_WIDTH,
			.step_width	= JENC_HW_SRC_WALIGN,
			.min_height	= JENC_HW_MIN_HEIGHT,
			.max_height	= JENC_HW_MAX_HEIGHT,
			.step_height	= JENC_HW_SRC_HALIGN,
		},
		.type = V4L2_FRMSIZE_TYPE_STEPWISE
	},
	{
		.stepwise = {
			.min_width	= JENC_HW_MIN_WIDTH,
			.max_width	= JENC_HW_MAX_WIDTH,
			.step_width	= JENC_HW_SRC_WALIGN,
			.min_height	= JENC_HW_MIN_HEIGHT,
			.max_height	= JENC_HW_MAX_HEIGHT,
			.step_height	= JENC_HW_SRC_HALIGN,
		},
		.type = V4L2_FRMSIZE_TYPE_STEPWISE
	},
};

static const struct jenc_v4l2_format *jenc_find_pix_format(enum jenc_vid_id id,
							   u32 fourcc)
{
	const struct jenc_v4l2_format *jf;
	unsigned int i, count;

	if (JENC_IS_SRC(id)) {
		count = JENC_NUM_OF_SRC_FORMATS;
		jf = jenc_src_formats;
	} else {
		count = JENC_NUM_OF_DST_FORMATS;
		jf = jenc_dst_formats;
	}

	for (i = 0; i < count; i++) {
		if (jf[i].fourcc == fourcc)
			break;
	}

	if (i < count)
		return &jf[i];

	return NULL;
}

static  size_t jenc_count_planes(struct jenc_context *jctx, enum jenc_vid_id id)
{
	size_t pln = 0;

	if (JENC_IS_SRC(id)) {
		while (jenc_src_formats->deept[pln])
			pln++;
	} else {
		while (jenc_dst_formats->deept[pln])
			pln++;
	}

	return pln;
}

static int jenc_update_planes(struct jenc_context *jctx,
			      const struct jenc_v4l2_format *jf,
			      struct v4l2_pix_format_mplane *pix_mp,
			      u32 width, u32 height)
{
	struct v4l2_plane_pix_format *pfmt = pix_mp->plane_fmt;
	int i;

	memset(pfmt, 0, sizeof(struct v4l2_plane_pix_format));

	for (i = 0; i < pix_mp->num_planes; i++) {
		pfmt[i].bytesperline = width * jf->deept[i] / jf->x_div[i] /
				       BITS_PER_BYTE;
		pfmt[i].sizeimage = pfmt[i].bytesperline * height /
				    jf->y_div[i];
	}

	return 0;
}

static int jenc_adjust_dimensions(struct jenc_context *jctx,
				  struct v4l2_format *f)
{
	enum jenc_vid_id id = TYPE2ID(f->type);

	if (jenc_fsizes[id].type == V4L2_FRMSIZE_TYPE_DISCRETE) {
		if (JENC_IS_SRC(id)) {
			f->fmt.pix_mp.width = JENC_HW_SRC_DEF_WIDTH;
			f->fmt.pix_mp.height = JENC_HW_SRC_DEF_HEIGHT;
		} else {
			f->fmt.pix_mp.width = JENC_HW_DST_DEF_WIDTH;
			f->fmt.pix_mp.height = JENC_HW_DST_DEF_HEIGHT;
		}

		return 0;
	}

	v4l2_apply_frmsize_constraints(&f->fmt.pix_mp.width,
				       &f->fmt.pix_mp.height,
				       &jenc_fsizes[id].stepwise);
	return 0;
}

int jenc_v4l2_enum_fmt_src(struct v4l2_fmtdesc *f)
{
	int i, relative_id = 0;

	for (i = 0; i < JENC_NUM_OF_SRC_FORMATS; ++i) {
		if (relative_id == f->index)
			break;
		++relative_id;
	}

	if (i < JENC_NUM_OF_SRC_FORMATS) {
		f->pixelformat = jenc_src_formats[i].fourcc;
		return 0;
	}

	return -EINVAL;
}

int jenc_v4l2_enum_fmt_dst(struct v4l2_fmtdesc *f)
{
	int i, relative_id = 0;

	for (i = 0; i < JENC_NUM_OF_DST_FORMATS; ++i) {
		if (relative_id == f->index)
			break;
		++relative_id;
	}

	if (i < JENC_NUM_OF_DST_FORMATS) {
		f->pixelformat = jenc_dst_formats[i].fourcc;
		return 0;
	}

	return -EINVAL;
}

int jenc_v4l2_enum_framesizes(struct file *file, void *priv,
			      struct v4l2_frmsizeenum *fsize)
{
	const struct jenc_v4l2_format *jf;

	if (fsize->index != 0)
		return -EINVAL;

	jf = jenc_find_pix_format(JENC_DST_ID, fsize->pixel_format);
	if (!jf) {
		jf = jenc_find_pix_format(JENC_SRC_ID, fsize->pixel_format);
		if (!jf)
			return -EINVAL;
	}

	fsize->type = jenc_fsizes[jf->id].type;
	fsize->stepwise = jenc_fsizes[jf->id].stepwise;

	return 0;
}

int jenc_v4l2_try_format(struct jenc_context *jctx, struct v4l2_format *f)
{
	const struct jenc_v4l2_format *jf;
	int i, rc;

	if (V4L2_TYPE_IS_OUTPUT(f->type)) {
		jf = jenc_find_pix_format(JENC_SRC_ID,
					  f->fmt.pix_mp.pixelformat);
		if (!jf)
			jf = jenc_src_formats;

		f->fmt.pix_mp.num_planes = jenc_count_planes(jctx, JENC_SRC_ID);
	} else {
		jf = jenc_find_pix_format(JENC_DST_ID,
					  f->fmt.pix_mp.pixelformat);
		if (!jf)
			jf = jenc_dst_formats;
		f->fmt.pix_mp.num_planes = jenc_count_planes(jctx, JENC_DST_ID);
	}

	if (f->fmt.pix_mp.field == V4L2_FIELD_ANY)
		f->fmt.pix_mp.field = V4L2_FIELD_NONE;

	jenc_adjust_dimensions(jctx, f);

	for (i = 0; i < f->fmt.pix_mp.num_planes; i++)
		f->fmt.pix_mp.pixelformat = jf->fourcc;

	rc = jenc_update_planes(jctx, jf, &f->fmt.pix_mp, f->fmt.pix_mp.width,
				f->fmt.pix_mp.height);
	if (rc)
		return -EINVAL;

	return rc;
}

int jenc_v4l2_set_format(struct jenc_context *jctx, struct v4l2_format *f)
{
	struct jenc_bufq *bq = jenc_hal_get_bufq(jctx, TYPE2ID(f->type));
	struct jenc_bufq *dq = jenc_hal_get_bufq(jctx, JENC_DST_ID);
	int i;

	if (jenc_v4l2_try_format(jctx, f))
		return -EINVAL;

	if (V4L2_TYPE_IS_OUTPUT(f->type)) {
		dq->vf.fmt.pix_mp.colorspace   = f->fmt.pix_mp.colorspace;
		dq->vf.fmt.pix_mp.ycbcr_enc    = f->fmt.pix_mp.ycbcr_enc;
		dq->vf.fmt.pix_mp.quantization = f->fmt.pix_mp.quantization;
		dq->vf.fmt.pix_mp.xfer_func    = f->fmt.pix_mp.xfer_func;

		jctx->sel.r.left   = 0;
		jctx->sel.r.top	   = 0;
		jctx->sel.r.width  = f->fmt.pix_mp.width;
		jctx->sel.r.height = f->fmt.pix_mp.height;
	}

	for (i = 0; i < f->fmt.pix_mp.num_planes; i++) {
		dev_dbg(jctx->dev, "type:%d %dx%d[%d] %c%c%c%c bpl:%d sz:%d\n",
			f->type, f->fmt.pix_mp.width, f->fmt.pix_mp.height, i,
			(f->fmt.pix_mp.pixelformat >>  0) & 0xff,
			(f->fmt.pix_mp.pixelformat >>  8) & 0xff,
			(f->fmt.pix_mp.pixelformat >> 16) & 0xff,
			(f->fmt.pix_mp.pixelformat >> 24) & 0xff,
			f->fmt.pix_mp.plane_fmt[i].bytesperline,
			f->fmt.pix_mp.plane_fmt[i].sizeimage);
	}

	bq->vf = *f;

	if (V4L2_TYPE_IS_OUTPUT(f->type)) {
		bq->vf.fmt.pix_mp.width = dq->vf.fmt.pix_mp.width;
		bq->vf.fmt.pix_mp.height = dq->vf.fmt.pix_mp.height;
	}

	return 0;
}

int jenc_v4l2_get_format(struct jenc_context *jctx, struct v4l2_format *f)
{
	struct jenc_bufq *bq = jenc_hal_get_bufq(jctx, TYPE2ID(f->type));
	struct jenc_bufq *dq = jenc_hal_get_bufq(jctx, JENC_DST_ID);

	*f = bq->vf;

	if (V4L2_TYPE_IS_CAPTURE(f->type)) {
		f->fmt.pix_mp.colorspace   = dq->vf.fmt.pix_mp.colorspace;
		f->fmt.pix_mp.ycbcr_enc    = dq->vf.fmt.pix_mp.ycbcr_enc;
		f->fmt.pix_mp.quantization = dq->vf.fmt.pix_mp.quantization;
		f->fmt.pix_mp.xfer_func    = dq->vf.fmt.pix_mp.xfer_func;
	}

	return 0;
}

u32 jenc_v4l2_set_sequence(struct jenc_context *jctx, enum v4l2_buf_type type,
			   u32 sequence)
{
	struct jenc_bufq *bq = jenc_hal_get_bufq(jctx, TYPE2ID(type));

	if (!jctx)
		return -EINVAL;

	return bq->sequence = sequence;
}

u32 jenc_v4l2_get_sequence(struct jenc_context *jctx, enum v4l2_buf_type type)
{
	struct jenc_bufq *bq = jenc_hal_get_bufq(jctx, TYPE2ID(type));

	if (!jctx)
		return -EINVAL;

	return bq->sequence;
}

int jenc_v4l2_set_defaults(struct jenc_context *jctx)
{
	struct jenc_bufq *s = jenc_hal_get_bufq(jctx, JENC_SRC_ID);
	struct jenc_bufq *d = jenc_hal_get_bufq(jctx, JENC_DST_ID);
	int rc;

	memset(&s->vf, 0, sizeof(s->vf));
	s->vf.type			= jenc_src_formats->type;
	s->vf.fmt.pix_mp.pixelformat	= jenc_src_formats->fourcc;
	s->vf.fmt.pix_mp.width		= JENC_HW_SRC_DEF_WIDTH;
	s->vf.fmt.pix_mp.height		= JENC_HW_SRC_DEF_HEIGHT;
	jctx->sel.r.left		= 0;
	jctx->sel.r.top			= 0;
	jctx->sel.r.width		= s->vf.fmt.pix_mp.width;
	jctx->sel.r.height		= s->vf.fmt.pix_mp.height;
	s->vf.fmt.pix_mp.num_planes	= jenc_count_planes(jctx, JENC_SRC_ID);
	s->vf.fmt.pix_mp.field		= V4L2_FIELD_NONE;
	s->vf.fmt.pix_mp.colorspace	= V4L2_COLORSPACE_DEFAULT;
	s->vf.fmt.pix_mp.ycbcr_enc	=
		V4L2_MAP_YCBCR_ENC_DEFAULT(s->vf.fmt.pix_mp.colorspace);
	s->vf.fmt.pix_mp.quantization	=
		V4L2_MAP_QUANTIZATION_DEFAULT(true, s->vf.fmt.pix_mp.colorspace,
					      s->vf.fmt.pix_mp.ycbcr_enc);
	s->vf.fmt.pix_mp.xfer_func =
		V4L2_MAP_XFER_FUNC_DEFAULT(s->vf.fmt.pix_mp.colorspace);

	jctx->sel.r.left   = 0;
	jctx->sel.r.top    = 0;
	jctx->sel.r.width  = s->vf.fmt.pix_mp.width;
	jctx->sel.r.height = s->vf.fmt.pix_mp.height;

	rc = jenc_update_planes(jctx, jenc_src_formats, &s->vf.fmt.pix_mp,
				s->vf.fmt.pix_mp.width,
				s->vf.fmt.pix_mp.height);

	memset(&d->vf, 0, sizeof(d->vf));
	d->vf.type			= jenc_dst_formats->type;
	d->vf.fmt.pix_mp.pixelformat	= jenc_dst_formats->fourcc;
	d->vf.fmt.pix_mp.width		= JENC_HW_DST_DEF_WIDTH;
	d->vf.fmt.pix_mp.height		= JENC_HW_DST_DEF_HEIGHT;
	d->vf.fmt.pix_mp.num_planes	= jenc_count_planes(jctx, JENC_DST_ID);
	d->vf.fmt.pix_mp.field		= V4L2_FIELD_NONE;
	d->vf.fmt.pix_mp.colorspace	= V4L2_COLORSPACE_JPEG;
	d->vf.fmt.pix_mp.ycbcr_enc	=
		V4L2_MAP_YCBCR_ENC_DEFAULT(d->vf.fmt.pix_mp.colorspace);
	d->vf.fmt.pix_mp.quantization	=
		V4L2_MAP_QUANTIZATION_DEFAULT(true, d->vf.fmt.pix_mp.colorspace,
					      d->vf.fmt.pix_mp.ycbcr_enc);
	d->vf.fmt.pix_mp.xfer_func =
		V4L2_MAP_XFER_FUNC_DEFAULT(d->vf.fmt.pix_mp.colorspace);

	rc = jenc_update_planes(jctx, jenc_dst_formats, &d->vf.fmt.pix_mp,
				d->vf.fmt.pix_mp.width,
				d->vf.fmt.pix_mp.height);

	return rc;
}
