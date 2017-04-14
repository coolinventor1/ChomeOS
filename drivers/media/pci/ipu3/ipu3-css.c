/*
 * Copyright (c) 2017 Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version
 * 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <asm/cacheflush.h>
#include <linux/delay.h>
#include <linux/dma-mapping.h>
#include <linux/firmware.h>
#include <linux/gcd.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/swab.h>

#include "ipu3-css.h"
#include "ipu3-tables.h"

#ifndef V4L2_PIX_FMT_YUV422M
#define V4L2_PIX_FMT_YUV422M v4l2_fourcc('Y', 'M', '1', '6')
#endif
#ifndef V4L2_PIX_FMT_YUV444M
#define V4L2_PIX_FMT_YUV444M v4l2_fourcc('Y', 'M', '2', '4')
#endif

#define IMGU_FW_NAME			"ipu3-fw.bin"

#define sqr(x)			((x) * (x))
#define DIV_ROUND_CLOSEST_DOWN(a, b) (((a) + (b / 2) - 1) / (b))
#define roundclosest_down(a, b) (DIV_ROUND_CLOSEST_DOWN(a, b) * (b))
#define roundclosest(n, di)				\
	({ typeof(n) __n = (n); typeof(di) __di = (di); \
	DIV_ROUND_CLOSEST(__n, __di) * __di; })

/* IRQ configuration */
#define IMGU_IRQCTRL_IRQ_MASK	(IMGU_IRQCTRL_IRQ_SP1 | \
				 IMGU_IRQCTRL_IRQ_SP2 | \
				 IMGU_IRQCTRL_IRQ_SW_PIN(0) | \
				 IMGU_IRQCTRL_IRQ_SW_PIN(1))

#define IPU3_CSS_FORMAT_BPP_DEN	50	/* Denominator */

/* Some sane limits for resolutions */
#define IPU3_CSS_MIN_RES	32
#define IPU3_CSS_MAX_RES	65535

/* Formats supported by IPU3 Camera Sub System */
static const struct ipu3_css_format ipu3_css_formats[] = {
	{
		.pixelformat = V4L2_PIX_FMT_NV12,
		.colorspace = V4L2_COLORSPACE_SRGB,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_NV12,
		.osys_format = IPU3_UAPI_OSYS_FORMAT_NV12,
		.osys_tiling = IPU3_UAPI_OSYS_TILING_NONE,
		.bytesperpixel_num = 1 * IPU3_CSS_FORMAT_BPP_DEN,
		.chroma_decim = 4,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
		.flags = IPU3_CSS_FORMAT_FL_OUT | IPU3_CSS_FORMAT_FL_VF,
	}, {
		.pixelformat = V4L2_PIX_FMT_NV21,
		.colorspace = V4L2_COLORSPACE_SRGB,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_NV21,
		.osys_format = IPU3_UAPI_OSYS_FORMAT_NV21,
		.osys_tiling = IPU3_UAPI_OSYS_TILING_NONE,
		.bytesperpixel_num = 1 * IPU3_CSS_FORMAT_BPP_DEN,
		.chroma_decim = 4,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
		.flags = IPU3_CSS_FORMAT_FL_OUT | IPU3_CSS_FORMAT_FL_VF,
	}, {
		.pixelformat = V4L2_PIX_FMT_YVU420,
		.colorspace = V4L2_COLORSPACE_SRGB,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_YV12,
		.osys_format = IPU3_UAPI_OSYS_FORMAT_YV12,
		.osys_tiling = IPU3_UAPI_OSYS_TILING_NONE,
		.bytesperpixel_num = 1 * IPU3_CSS_FORMAT_BPP_DEN,
		.chroma_decim = 4,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
		.flags = IPU3_CSS_FORMAT_FL_VF,
	}, {
		.pixelformat = V4L2_PIX_FMT_YUV420,
		.colorspace = V4L2_COLORSPACE_SRGB,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_YUV420,
		.osys_format = IPU3_UAPI_OSYS_FORMAT_YUV420,
		.osys_tiling = IPU3_UAPI_OSYS_TILING_NONE,
		.bytesperpixel_num = 1 * IPU3_CSS_FORMAT_BPP_DEN,
		.chroma_decim = 4,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
		.flags = IPU3_CSS_FORMAT_FL_VF,
	}, {
		.pixelformat = V4L2_PIX_FMT_YUV422M,
		.colorspace = V4L2_COLORSPACE_SRGB,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_YUV422,
		.bytesperpixel_num = 1 * IPU3_CSS_FORMAT_BPP_DEN,
		.chroma_decim = 2,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
	}, {
		.pixelformat = V4L2_PIX_FMT_UYVY,
		.colorspace = V4L2_COLORSPACE_SRGB,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_UYVY,
		.bytesperpixel_num = 2 * IPU3_CSS_FORMAT_BPP_DEN,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
	}, {
		.pixelformat = V4L2_PIX_FMT_YUYV,
		.colorspace = V4L2_COLORSPACE_SRGB,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_YUYV,
		.bytesperpixel_num = 2 * IPU3_CSS_FORMAT_BPP_DEN,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
	}, {
		.pixelformat = V4L2_PIX_FMT_YUV444M,
		.colorspace = V4L2_COLORSPACE_SRGB,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_YUV444,
		.bytesperpixel_num = 1 * IPU3_CSS_FORMAT_BPP_DEN,
		.chroma_decim = 1,
		.width_align = 2 * IPU3_UAPI_ISP_VEC_ELEMS,
	}, {
		.pixelformat = V4L2_PIX_FMT_SBGGR10,
		.colorspace = V4L2_COLORSPACE_RAW,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_RAW,
		.bayer_order = IPU3_UAPI_BAYER_ORDER_BGGR,
		.bit_depth = 10,
		.bytesperpixel_num = 2 * IPU3_CSS_FORMAT_BPP_DEN,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
	}, {
		.pixelformat = V4L2_PIX_FMT_SGBRG10,
		.colorspace = V4L2_COLORSPACE_RAW,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_RAW,
		.bayer_order = IPU3_UAPI_BAYER_ORDER_GBRG,
		.bit_depth = 10,
		.bytesperpixel_num = 2 * IPU3_CSS_FORMAT_BPP_DEN,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
	}, {
		.pixelformat = V4L2_PIX_FMT_SGRBG10,
		.colorspace = V4L2_COLORSPACE_RAW,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_RAW,
		.bayer_order = IPU3_UAPI_BAYER_ORDER_GRBG,
		.bit_depth = 10,
		.bytesperpixel_num = 2 * IPU3_CSS_FORMAT_BPP_DEN,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
	}, {
		.pixelformat = V4L2_PIX_FMT_SRGGB10,
		.colorspace = V4L2_COLORSPACE_RAW,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_RAW,
		.bayer_order = IPU3_UAPI_BAYER_ORDER_RGGB,
		.bit_depth = 10,
		.bytesperpixel_num = 2 * IPU3_CSS_FORMAT_BPP_DEN,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
	}, {
		.pixelformat = V4L2_PIX_FMT_RGB565,
		.colorspace = V4L2_COLORSPACE_RAW,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_RGB565,
		.bytesperpixel_num = 2 * IPU3_CSS_FORMAT_BPP_DEN,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
	}, {
		.pixelformat = V4L2_PIX_FMT_XBGR32,
		.colorspace = V4L2_COLORSPACE_RAW,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_RGBA888,
		.bytesperpixel_num = 4 * IPU3_CSS_FORMAT_BPP_DEN,
		.width_align = IPU3_UAPI_ISP_VEC_ELEMS,
	}, {
		/* Each 32 bytes contains 25 10-bit pixels */
		.pixelformat = V4L2_PIX_FMT_IPU3_SBGGR10,
		.colorspace = V4L2_COLORSPACE_RAW,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_RAW_PACKED,
		.bayer_order = IPU3_UAPI_BAYER_ORDER_BGGR,
		.bit_depth = 10,
		.bytesperpixel_num = 64,
		.width_align = 2 * IPU3_UAPI_ISP_VEC_ELEMS,
		.flags = IPU3_CSS_FORMAT_FL_IN,
	}, {
		.pixelformat = V4L2_PIX_FMT_IPU3_SGBRG10,
		.colorspace = V4L2_COLORSPACE_RAW,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_RAW_PACKED,
		.bayer_order = IPU3_UAPI_BAYER_ORDER_GBRG,
		.bit_depth = 10,
		.bytesperpixel_num = 64,
		.width_align = 2 * IPU3_UAPI_ISP_VEC_ELEMS,
		.flags = IPU3_CSS_FORMAT_FL_IN,
	}, {
		.pixelformat = V4L2_PIX_FMT_IPU3_SGRBG10,
		.colorspace = V4L2_COLORSPACE_RAW,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_RAW_PACKED,
		.bayer_order = IPU3_UAPI_BAYER_ORDER_GRBG,
		.bit_depth = 10,
		.bytesperpixel_num = 64,
		.width_align = 2 * IPU3_UAPI_ISP_VEC_ELEMS,
		.flags = IPU3_CSS_FORMAT_FL_IN,
	}, {
		.pixelformat = V4L2_PIX_FMT_IPU3_SRGGB10,
		.colorspace = V4L2_COLORSPACE_RAW,
		.frame_format = IPU3_UAPI_FRAME_FORMAT_RAW_PACKED,
		.bayer_order = IPU3_UAPI_BAYER_ORDER_RGGB,
		.bit_depth = 10,
		.bytesperpixel_num = 64,
		.width_align = 2 * IPU3_UAPI_ISP_VEC_ELEMS,
		.flags = IPU3_CSS_FORMAT_FL_IN,

	}, {	/* Parameter pseudo-format */

		.pixelformat = V4L2_PIX_FMT_IPU3_PARAMS,
		.colorspace = V4L2_COLORSPACE_DEFAULT,
		.bytesperpixel_num = sizeof(struct ipu3_uapi_params) *
					IPU3_CSS_FORMAT_BPP_DEN,
		.width_align = 1,
		.flags = IPU3_CSS_FORMAT_FL_PARAMS,

	}, {	/* Statistics pseudo-formats */

		.pixelformat = V4L2_PIX_FMT_IPU3_STAT_3A,
		.colorspace = V4L2_COLORSPACE_DEFAULT,
		.bytesperpixel_num = sizeof(struct ipu3_uapi_stats_3a) *
					IPU3_CSS_FORMAT_BPP_DEN,
		.width_align = 1,
		.flags = IPU3_CSS_FORMAT_FL_STAT_3A,
	}, {
		.pixelformat = V4L2_PIX_FMT_IPU3_STAT_DVS,
		.colorspace = V4L2_COLORSPACE_DEFAULT,
		.bytesperpixel_num = sizeof(struct ipu3_uapi_stats_dvs) *
					IPU3_CSS_FORMAT_BPP_DEN,
		.width_align = 1,
		.flags = IPU3_CSS_FORMAT_FL_STAT_DVS,
	}, {
		.pixelformat = V4L2_PIX_FMT_IPU3_STAT_LACE,
		.colorspace = V4L2_COLORSPACE_DEFAULT,
		.bytesperpixel_num = sizeof(struct ipu3_uapi_stats_lace) *
					IPU3_CSS_FORMAT_BPP_DEN,
		.width_align = 1,
		.flags = IPU3_CSS_FORMAT_FL_STAT_LACE,
	},
};

static int ipu3_css_ctrl_ops_s_ctrl(struct v4l2_ctrl *ctrl);
static bool ipu3_css_ctrl_ops_equal(const struct v4l2_ctrl *ctrl, u32 idx,
				    union v4l2_ctrl_ptr ptr1,
				    union v4l2_ctrl_ptr ptr2);
static void ipu3_css_ctrl_ops_init(const struct v4l2_ctrl *ctrl, u32 idx,
				   union v4l2_ctrl_ptr ptr);
static void ipu3_css_ctrl_ops_log(const struct v4l2_ctrl *ctrl);
static int ipu3_css_ctrl_ops_validate(const struct v4l2_ctrl *ctrl, u32 idx,
				      union v4l2_ctrl_ptr ptr);

static const struct v4l2_ctrl_ops ipu3_css_ctrl_ops = {
	.s_ctrl = ipu3_css_ctrl_ops_s_ctrl,
};

static const struct v4l2_ctrl_type_ops ipu3_css_ctrl_type_ops = {
	.equal = ipu3_css_ctrl_ops_equal,
	.init = ipu3_css_ctrl_ops_init,
	.log = ipu3_css_ctrl_ops_log,
	.validate = ipu3_css_ctrl_ops_validate,
};

static const struct v4l2_ctrl_config ipu3_css_ctrl_configs[IPU3_CSS_CTRLS] = {
	[IPU3_CSS_CTRL_AE_GRID] = {
				   .ops = &ipu3_css_ctrl_ops,
				   .type_ops = &ipu3_css_ctrl_type_ops,
				   .id = V4L2_CID_IPU3_AE_GRID,
				   .name = "AE grid",
				   .type = V4L2_CTRL_TYPE_PRIVATE,
				   .elem_size =
				   sizeof(struct ipu3_uapi_ae_grid_config),
				   .flags = V4L2_CTRL_FLAG_HAS_PAYLOAD,
	}
};

static const struct {
	enum imgu_abi_queue_id qid;
	size_t ptr_ofs;
} ipu3_css_queues[IPU3_CSS_QUEUES] = {
	[IPU3_CSS_QUEUE_IN] = {
		IMGU_ABI_QUEUE_C_ID,
		offsetof(struct imgu_abi_buffer, payload.frame.frame_data)
	},
	[IPU3_CSS_QUEUE_OUT] = {
		IMGU_ABI_QUEUE_D_ID,
		offsetof(struct imgu_abi_buffer, payload.frame.frame_data)
	},
	[IPU3_CSS_QUEUE_VF] = {
		IMGU_ABI_QUEUE_E_ID,
		offsetof(struct imgu_abi_buffer, payload.frame.frame_data)
	},
	[IPU3_CSS_QUEUE_STAT_3A] = {
		IMGU_ABI_QUEUE_F_ID,
		offsetof(struct imgu_abi_buffer, payload.s3a.data_ptr)
	},
	[IPU3_CSS_QUEUE_STAT_DVS] = {
		IMGU_ABI_QUEUE_G_ID,
		offsetof(struct imgu_abi_buffer, payload.skc_dvs_statistics)
	}
};

/* Code */

/* Initialize queue based on given format, adjust format as needed */
static int ipu3_css_queue_init(struct ipu3_css_queue *queue,
			       struct v4l2_pix_format *fmt, u32 flags)
{
	struct v4l2_pix_format *const f = &queue->pix_fmt;
	int i;

	INIT_LIST_HEAD(&queue->bufs);

	queue->css_fmt = NULL;	/* Disable */
	if (!fmt)
		return 0;

	for (i = 0; i < ARRAY_SIZE(ipu3_css_formats); i++) {
		if (!(ipu3_css_formats[i].flags & flags))
			continue;
		queue->css_fmt = &ipu3_css_formats[i];
		if (ipu3_css_formats[i].pixelformat == fmt->pixelformat)
			break;
	}
	if (!queue->css_fmt)
		return -EINVAL;	/* Could not find any suitable format */

	queue->pix_fmt = *fmt;
	queue->pix_fmt.pixelformat = queue->css_fmt->pixelformat;
	if (queue->css_fmt->flags & IPU3_CSS_FORMAT_FL_PSEUDO) {
		f->width = 1;
		f->height = 1;
	} else {
		f->width = ALIGN(clamp_t(u32, f->width,
				       IPU3_CSS_MIN_RES, IPU3_CSS_MAX_RES), 2);
		f->height = ALIGN(clamp_t(u32, f->height,
					IPU3_CSS_MIN_RES, IPU3_CSS_MAX_RES), 2);
	}
	queue->width_pad = ALIGN(f->width, queue->css_fmt->width_align);
	if (queue->css_fmt->frame_format != IPU3_UAPI_FRAME_FORMAT_RAW_PACKED)
		f->bytesperline = DIV_ROUND_UP(queue->width_pad *
					queue->css_fmt->
					bytesperpixel_num,
					IPU3_CSS_FORMAT_BPP_DEN);
	else
		/* For packed raw, alignment for bpl is by 50 to the width */
		f->bytesperline = DIV_ROUND_UP(f->width,
					IPU3_CSS_FORMAT_BPP_DEN) *
					queue->css_fmt->bytesperpixel_num;
	f->sizeimage = f->height * f->bytesperline;
	if (queue->css_fmt->chroma_decim)
		f->sizeimage += 2 * f->sizeimage / queue->css_fmt->chroma_decim;

	f->field = V4L2_FIELD_NONE;
	f->colorspace = queue->css_fmt->colorspace;
	f->priv = 0;
	f->flags = 0;
	f->ycbcr_enc = V4L2_YCBCR_ENC_DEFAULT;
	f->quantization = V4L2_QUANTIZATION_DEFAULT;
	f->xfer_func = V4L2_XFER_FUNC_DEFAULT;

	return 0;
}

static bool ipu3_css_queue_enabled(struct ipu3_css_queue *q)
{
	return q->css_fmt != NULL;
}

static int ipu3_css_dma_alloc(struct device *dev,
			      struct ipu3_css_map *map, size_t size)
{
	if (size == 0) {
		map->vaddr = NULL;
		return 0;
	}

	map->vaddr = dma_alloc_coherent(dev, size, &map->daddr, GFP_KERNEL);
	if (!map->vaddr)
		return -ENOMEM;
	map->size = size;

	return 0;
}

static void ipu3_css_dma_free(struct device *dev, struct ipu3_css_map *map)
{
	if (map->vaddr)
		dma_free_coherent(dev, map->size, map->vaddr, map->daddr);
	map->vaddr = NULL;
}

static void writes(void *mem, ssize_t len, void __iomem *reg)
{
	while (len >= 4) {
		writel(*(u32 *)mem, reg);
		mem += 4;
		reg += 4;
		len -= 4;
	}

	while (len >= 1) {
		writeb(*(u8 *)mem, reg);
		mem++;
		reg++;
		len--;
	}
}

/******************* V4L2 controls *******************/

static int ipu3_css_ctrl_ops_s_ctrl(struct v4l2_ctrl *ctrl)
{
	struct ipu3_css *css =
	    container_of(ctrl->handler, struct ipu3_css, ctrls.handler);

	dev_dbg(css->dev, "%s\n", __func__);

	return 0;
}

static bool ipu3_css_ctrl_ops_equal(const struct v4l2_ctrl *ctrl, u32 idx,
				    union v4l2_ctrl_ptr ptr1,
				    union v4l2_ctrl_ptr ptr2)
{
	return !memcmp(ptr1.p, ptr2.p, ctrl->elem_size);
}

static void ipu3_css_ctrl_ops_init(const struct v4l2_ctrl *ctrl, u32 idx,
				   union v4l2_ctrl_ptr ptr)
{
	switch (ctrl->id) {
	case V4L2_CID_IPU3_AE_GRID:
		*(struct ipu3_uapi_ae_grid_config *)ptr.p =
		    ipu3_css_ae_grid_defaults;
		break;
	}
}

static void ipu3_css_ctrl_ops_log(const struct v4l2_ctrl *ctrl)
{
	struct ipu3_uapi_ae_grid_config *ae_grid_config = ctrl->p_cur.p;

	switch (ctrl->id) {
	case V4L2_CID_IPU3_AE_GRID:
		pr_cont("blocks:(%i,%i) block size:(%i,%i) en:%i\n",
			ae_grid_config->width, ae_grid_config->height,
			1 << ae_grid_config->block_width_log2,
			1 << ae_grid_config->block_height_log2,
			ae_grid_config->ae_en);
		break;
	default:
		pr_cont("ipu3 ctrl 0x%x", ctrl->id);
	}
}

static int ipu3_css_ctrl_ops_validate(const struct v4l2_ctrl *ctrl, u32 idx,
				      union v4l2_ctrl_ptr ptr)
{
	return 0;
};

static int ipu3_css_ctrl_init(struct ipu3_css *css,
			      struct ipu3_css_ctrls *ctrls)
{
	int i, r;

	v4l2_ctrl_handler_init(&ctrls->handler, IPU3_CSS_CTRLS);

	for (i = 0; i < IPU3_CSS_CTRLS; i++)
		ctrls->ctrl[i] = v4l2_ctrl_new_custom(&ctrls->handler,
						      &ipu3_css_ctrl_configs[i],
						      NULL);

	r = ctrls->handler.error;
	if (r)
		v4l2_ctrl_handler_free(&ctrls->handler);

	return r;
}

/*******************  *******************/

/* Wait until register `reg', masked with `mask', becomes `cmp' */
static int ipu3_css_hw_wait(struct ipu3_css *css, int reg, u32 mask, u32 cmp)
{
	static const unsigned int delay = 1000;
	unsigned int maxloops = 1000000 / 10 / delay;

	do {
		if ((readl(css->base + reg) & mask) == cmp)
			return 0;
		usleep_range(delay, 2 * delay);
	} while (--maxloops);

	return -EIO;
}

/* Initialize the IPU3 CSS hardware and associated h/w blocks */

int ipu3_css_set_powerup(struct ipu3_css *css)
{
	struct device *dev = css->dev;
	void __iomem *const base = css->base;
	u32 pm_ctrl, state;

	/* Clear the CSS busy signal */
	readl(base + IMGU_REG_GP_BUSY);
	writel(0, base + IMGU_REG_GP_BUSY);

	/* Wait for idle signal */
	if (ipu3_css_hw_wait(css, IMGU_REG_STATE, IMGU_STATE_IDLE_STS,
						IMGU_STATE_IDLE_STS))
		dev_warn(dev, "failed to set CSS idle\n");

	/* Reset the css */
	writel(readl(base + IMGU_REG_PM_CTRL) | IMGU_PM_CTRL_FORCE_RESET,
		base + IMGU_REG_PM_CTRL);

	usleep_range(200, 300);

	/** Prepare CSS */

	pm_ctrl = readl(base + IMGU_REG_PM_CTRL);
	state = readl(base + IMGU_REG_STATE);

	dev_dbg(dev, "CSS pm_ctrl 0x%x state 0x%x (power %s)\n",
		pm_ctrl, state, state & IMGU_STATE_POWER_DOWN ? "down" : "up");

	/* Power up CSS using wrapper */
	if (state & IMGU_STATE_POWER_DOWN) {
		writel(IMGU_PM_CTRL_RACE_TO_HALT | IMGU_PM_CTRL_START,
			base + IMGU_REG_PM_CTRL);
		if (ipu3_css_hw_wait(css, IMGU_REG_PM_CTRL,
					IMGU_PM_CTRL_START, 0))
			dev_warn(dev, "failed to power up CSS\n");
		usleep_range(2000, 3000);
	} else
		writel(IMGU_PM_CTRL_RACE_TO_HALT, base + IMGU_REG_PM_CTRL);

	/* Set the busy bit */
	writel(readl(base + IMGU_REG_GP_BUSY) | 1, base + IMGU_REG_GP_BUSY);

	return 0;
}

int ipu3_css_set_powerdown(struct ipu3_css *css)
{
	struct device *dev = css->dev;
	void __iomem *const base = css->base;

	/* Clear the CSS busy signal */
	readl(base + IMGU_REG_GP_BUSY);
	writel(0, base + IMGU_REG_GP_BUSY);

	/* Wait for idle signal */
	if (ipu3_css_hw_wait(css, IMGU_REG_STATE, IMGU_STATE_IDLE_STS,
						IMGU_STATE_IDLE_STS))
		dev_warn(dev, "failed to set CSS idle\n");

	/* Reset the css */
	writel(readl(base + IMGU_REG_PM_CTRL) | IMGU_PM_CTRL_CSS_PWRDN,
		base + IMGU_REG_PM_CTRL);

	return 0;
}

static int ipu3_css_hw_init(struct ipu3_css *css)
{
	/* For checking that streaming monitor statuses are valid */
	static const struct {
		u32 reg;
		u32 mask;
		const char *name;
	} stream_monitors[] = {
		{
			IMGU_REG_GP_SP1_STRMON_STAT,
			IMGU_GP_STRMON_STAT_ISP_PORT_SP12ISP,
			"ISP0 to SP0"
		}, {
			IMGU_REG_GP_ISP_STRMON_STAT,
			IMGU_GP_STRMON_STAT_SP1_PORT_ISP2SP1,
			"SP0 to ISP0"
		}, {
			IMGU_REG_GP_MOD_STRMON_STAT,
			IMGU_GP_STRMON_STAT_MOD_PORT_ISP2DMA,
			"ISP0 to DMA0"
		}, {
			IMGU_REG_GP_ISP_STRMON_STAT,
			IMGU_GP_STRMON_STAT_ISP_PORT_DMA2ISP,
			"DMA0 to ISP0"
		}, {
			IMGU_REG_GP_MOD_STRMON_STAT,
			IMGU_GP_STRMON_STAT_MOD_PORT_CELLS2GDC,
			"ISP0 to GDC0"
		}, {
			IMGU_REG_GP_MOD_STRMON_STAT,
			IMGU_GP_STRMON_STAT_MOD_PORT_GDC2CELLS,
			"GDC0 to ISP0"
		}, {
			IMGU_REG_GP_MOD_STRMON_STAT,
			IMGU_GP_STRMON_STAT_MOD_PORT_SP12DMA,
			"SP0 to DMA0"
		}, {
			IMGU_REG_GP_SP1_STRMON_STAT,
			IMGU_GP_STRMON_STAT_SP1_PORT_DMA2SP1,
			"DMA0 to SP0"
		}, {
			IMGU_REG_GP_MOD_STRMON_STAT,
			IMGU_GP_STRMON_STAT_MOD_PORT_CELLS2GDC,
			"SP0 to GDC0"
		}, {
			IMGU_REG_GP_MOD_STRMON_STAT,
			IMGU_GP_STRMON_STAT_MOD_PORT_GDC2CELLS,
			"GDC0 to SP0"
		},
	};

	static const unsigned int freq = 320;	/* MHz, 200..650 */

	struct device *dev = css->dev;
	void __iomem *const base = css->base;
	u32 pm_ctrl, val, i;

	/** Set CSS clock frequency **/

	pm_ctrl = readl(base + IMGU_REG_PM_CTRL);
	val = pm_ctrl & ~(IMGU_PM_CTRL_CSS_PWRDN | IMGU_PM_CTRL_RST_AT_EOF);
	writel(val, base + IMGU_REG_PM_CTRL);
	writel(0, base + IMGU_REG_GP_BUSY);
	if (ipu3_css_hw_wait(css, IMGU_REG_STATE,
			     IMGU_STATE_PWRDNM_FSM_MASK, 0))
		dev_err(dev, "failed to pwrdn CSS\n");
	val = (freq / IMGU_SYSTEM_REQ_FREQ_DIVIDER) & IMGU_SYSTEM_REQ_FREQ_MASK;
	writel(val, base + IMGU_REG_SYSTEM_REQ);
	writel(1, base + IMGU_REG_GP_BUSY);
	writel(readl(base + IMGU_REG_PM_CTRL) | IMGU_PM_CTRL_FORCE_HALT,
	       base + IMGU_REG_PM_CTRL);
	if (ipu3_css_hw_wait(css, IMGU_REG_STATE, IMGU_STATE_HALT_STS,
			     IMGU_STATE_HALT_STS))
		dev_err(dev, "failed to halt CSS\n");

	writel(readl(base + IMGU_REG_PM_CTRL) | IMGU_PM_CTRL_START,
	       base + IMGU_REG_PM_CTRL);
	if (ipu3_css_hw_wait(css, IMGU_REG_PM_CTRL, IMGU_PM_CTRL_START, 0))
		dev_err(dev, "failed to start CSS\n");
	writel(readl(base + IMGU_REG_PM_CTRL) | IMGU_PM_CTRL_FORCE_UNHALT,
	       base + IMGU_REG_PM_CTRL);

	val = readl(base + IMGU_REG_PM_CTRL);	/* get pm_ctrl */
	val &= ~(IMGU_PM_CTRL_CSS_PWRDN | IMGU_PM_CTRL_RST_AT_EOF);
	val |= pm_ctrl & (IMGU_PM_CTRL_CSS_PWRDN | IMGU_PM_CTRL_RST_AT_EOF);
	writel(val, base + IMGU_REG_PM_CTRL);

	/* Set MMU L1 table address and flush TLB */

	writel(css->mmu_l1_addr >> IMGU_MMU_PADDR_SHIFT,
	       base + IMGU_REG_L1_PHYS);
	writel(IMGU_TLB_INVALIDATE, base + IMGU_REG_TLB_INVALIDATE);

	/* Set up interrupts */

	/* Enable IRQ on the SP which signals that SP goes to idle
	 * (aka ready state) and set trigger to pulse
	 */
	val = readl(base + IMGU_REG_SP_CTRL(0)) | IMGU_CTRL_IRQ_READY;
	writel(val, base + IMGU_REG_SP_CTRL(0));
	writel(val | IMGU_CTRL_IRQ_CLEAR, base + IMGU_REG_SP_CTRL(0));

	/* Enable IRQs from the IMGU wrapper */
	writel(IMGU_REG_INT_CSS_IRQ, base + IMGU_REG_INT_ENABLE);
	/* Clear */
	writel(IMGU_REG_INT_CSS_IRQ, base + IMGU_REG_INT_STATUS);

	/* Enable IRQs from main IRQ controller */
	writel(~0, base + IMGU_REG_IRQCTRL_EDGE_NOT_PULSE(IMGU_IRQCTRL_MAIN));
	writel(0, base + IMGU_REG_IRQCTRL_MASK(IMGU_IRQCTRL_MAIN));
	writel(IMGU_IRQCTRL_IRQ_MASK,
	       base + IMGU_REG_IRQCTRL_EDGE(IMGU_IRQCTRL_MAIN));
	writel(IMGU_IRQCTRL_IRQ_MASK,
	       base + IMGU_REG_IRQCTRL_ENABLE(IMGU_IRQCTRL_MAIN));
	writel(IMGU_IRQCTRL_IRQ_MASK,
	       base + IMGU_REG_IRQCTRL_CLEAR(IMGU_IRQCTRL_MAIN));
	writel(IMGU_IRQCTRL_IRQ_MASK,
	       base + IMGU_REG_IRQCTRL_MASK(IMGU_IRQCTRL_MAIN));
	/* Wait for write complete */
	readl(base + IMGU_REG_IRQCTRL_ENABLE(IMGU_IRQCTRL_MAIN));

	/* Enable IRQs from SP0 and SP1 controllers */
	for (i = IMGU_IRQCTRL_SP0; i <= IMGU_IRQCTRL_SP1; i++) {
		writel(~0, base + IMGU_REG_IRQCTRL_EDGE_NOT_PULSE(i));
		writel(0, base + IMGU_REG_IRQCTRL_MASK(i));
		writel(IMGU_IRQCTRL_IRQ_MASK, base + IMGU_REG_IRQCTRL_EDGE(i));
		writel(IMGU_IRQCTRL_IRQ_MASK,
		       base + IMGU_REG_IRQCTRL_ENABLE(i));
		writel(IMGU_IRQCTRL_IRQ_MASK, base + IMGU_REG_IRQCTRL_CLEAR(i));
		writel(IMGU_IRQCTRL_IRQ_MASK, base + IMGU_REG_IRQCTRL_MASK(i));
		/* Wait for write complete */
		readl(base + IMGU_REG_IRQCTRL_ENABLE(i));
	}

	/* Set instruction cache address and inv bit for ISP, SP, and SP1 */
	for (i = 0; i < IMGU_NUM_SP; i++) {
		struct imgu_fw_info *bi =
		    &css->fwp->binary_header[css->fw_sp[i]];

		writel(css->binary[css->fw_sp[i]].daddr,
		       base + IMGU_REG_SP_ICACHE_ADDR(bi->type));
		writel(readl(base + IMGU_REG_SP_CTRL(bi->type)) |
		       IMGU_CTRL_ICACHE_INV, base + IMGU_REG_SP_CTRL(bi->type));
	}
	writel(css->binary[css->fw_bl].daddr, base + IMGU_REG_ISP_ICACHE_ADDR);
	writel(readl(base + IMGU_REG_ISP_CTRL) | IMGU_CTRL_ICACHE_INV,
	       base + IMGU_REG_ISP_CTRL);

	/* Check that IMGU hardware is ready */

	if (!(readl(base + IMGU_REG_SP_CTRL(0)) & IMGU_CTRL_IDLE)) {
		dev_err(dev, "SP is not idle\n");
		return -EIO;
	}
	if (!(readl(base + IMGU_REG_ISP_CTRL) & IMGU_CTRL_IDLE)) {
		dev_err(dev, "ISP is not idle\n");
		return -EIO;
	}

	for (i = 0; i < ARRAY_SIZE(stream_monitors); i++) {
		val = readl(base + stream_monitors[i].reg);
		if (val & stream_monitors[i].mask) {
			dev_err(dev, "Stream monitor %s is valid\n",
				stream_monitors[i].name);
			return -EIO;
		}
	}

	/* Initialize GDC with default values */

	for (i = 0; i < ARRAY_SIZE(ipu3_css_gdc_lut[0]); i++) {
		u32 val0 = ipu3_css_gdc_lut[0][i] & IMGU_GDC_LUT_MASK;
		u32 val1 = ipu3_css_gdc_lut[1][i] & IMGU_GDC_LUT_MASK;
		u32 val2 = ipu3_css_gdc_lut[2][i] & IMGU_GDC_LUT_MASK;
		u32 val3 = ipu3_css_gdc_lut[3][i] & IMGU_GDC_LUT_MASK;

		writel(val0 | (val1 << 16),
		       base + IMGU_REG_GDC_LUT_BASE + i * 8);
		writel(val2 | (val3 << 16),
		       base + IMGU_REG_GDC_LUT_BASE + i * 8 + 4);
	};

	return 0;
}

/* Boot the given IPU3 CSS SP */
static int ipu3_css_hw_start_sp(struct ipu3_css *css, int sp)
{
	void __iomem *const base = css->base;
	struct imgu_fw_info *bi = &css->fwp->binary_header[css->fw_sp[sp]];
	struct imgu_abi_sp_init_dmem_cfg dmem_cfg = {
		.ddr_data_addr = css->binary[css->fw_sp[sp]].daddr
		    + bi->blob.data_source,
		.dmem_data_addr = bi->blob.data_target,
		.dmem_bss_addr = bi->blob.bss_target,
		.data_size = bi->blob.data_size,
		.bss_size = bi->blob.bss_size,
		.sp_id = sp,
	};

	writes(&dmem_cfg, sizeof(dmem_cfg), base +
	       IMGU_REG_SP_DMEM_BASE(sp) + bi->info.sp.init_dmem_data);

	writel(bi->info.sp.sp_entry, base + IMGU_REG_SP_START_ADDR(sp));

	writel(readl(base + IMGU_REG_SP_CTRL(sp))
	       | IMGU_CTRL_START | IMGU_CTRL_RUN, base + IMGU_REG_SP_CTRL(sp));

	if (ipu3_css_hw_wait(css, IMGU_REG_SP_DMEM_BASE(sp)
			     + bi->info.sp.sw_state,
			     ~0, IMGU_ABI_SP_SWSTATE_INITIALIZED))
		return -EIO;

	return 0;
}

/* Start the IPU3 CSS ImgU (Imaging Unit) and all the SPs */
static int ipu3_css_hw_start(struct ipu3_css *css)
{
	static const u32 event_mask =
	    ((1 << IMGU_ABI_EVTTYPE_OUT_FRAME_DONE) |
	     (1 << IMGU_ABI_EVTTYPE_2ND_OUT_FRAME_DONE) |
	     (1 << IMGU_ABI_EVTTYPE_VF_OUT_FRAME_DONE) |
	     (1 << IMGU_ABI_EVTTYPE_2ND_VF_OUT_FRAME_DONE) |
	     (1 << IMGU_ABI_EVTTYPE_3A_STATS_DONE) |
	     (1 << IMGU_ABI_EVTTYPE_DIS_STATS_DONE) |
	     (1 << IMGU_ABI_EVTTYPE_PIPELINE_DONE) |
	     (1 << IMGU_ABI_EVTTYPE_FRAME_TAGGED) |
	     (1 << IMGU_ABI_EVTTYPE_INPUT_FRAME_DONE) |
	     (1 << IMGU_ABI_EVTTYPE_METADATA_DONE) |
	     (1 << IMGU_ABI_EVTTYPE_LACE_STATS_DONE) |
	     (1 << IMGU_ABI_EVTTYPE_ACC_STAGE_COMPLETE))
	    << IMGU_ABI_SP_COMM_EVENT_IRQ_MASK_OR_SHIFT;

	void __iomem *const base = css->base;
	struct imgu_fw_info *bi, *bl = &css->fwp->binary_header[css->fw_bl];
	int i;

	writel(IMGU_TLB_INVALIDATE, base + IMGU_REG_TLB_INVALIDATE);

	/* Start bootloader */

	writel(IMGU_ABI_BL_SWSTATE_BUSY,
	       base + IMGU_REG_ISP_DMEM_BASE + bl->info.bl.sw_state);
	writel(IMGU_NUM_SP,
	       base + IMGU_REG_ISP_DMEM_BASE + bl->info.bl.num_dma_cmds);

	for (i = 0; i < IMGU_NUM_SP; i++) {
		int j = IMGU_NUM_SP - i - 1;	/* load sp1 first, then sp0 */
		struct imgu_fw_info *sp =
		    &css->fwp->binary_header[css->fw_sp[j]];
		struct imgu_abi_bl_dma_cmd_entry dma_cmd = {
			.src_addr = css->binary[css->fw_sp[j]].daddr
			    + sp->blob.text_source,
			.size = sp->blob.text_size,
			.dst_type = IMGU_ABI_BL_DMACMD_TYPE_SP_PMEM,
			.dst_addr = IMGU_SP_PMEM_BASE(j),
		};

		writes(&dma_cmd, sizeof(dma_cmd),
		       base + IMGU_REG_ISP_DMEM_BASE + i * sizeof(dma_cmd) +
		       bl->info.bl.dma_cmd_list);
	}

	writel(bl->info.bl.bl_entry, base + IMGU_REG_ISP_START_ADDR);

	writel(readl(base + IMGU_REG_ISP_CTRL)
	       | IMGU_CTRL_START | IMGU_CTRL_RUN, base + IMGU_REG_ISP_CTRL);
	if (ipu3_css_hw_wait(css, IMGU_REG_ISP_DMEM_BASE + bl->info.bl.sw_state,
			     ~0, IMGU_ABI_BL_SWSTATE_OK)) {
		dev_err(css->dev, "failed to start bootloader\n");
		return -EIO;
	}

	/* Start ISP */

	memset(css->xmem_sp_group_ptrs.vaddr, 0,
	       sizeof(struct imgu_abi_sp_group));
	clflush_cache_range(css->xmem_sp_group_ptrs.vaddr,
			    sizeof(struct imgu_abi_sp_group));

	bi = &css->fwp->binary_header[css->fw_sp[0]];

	writel(css->xmem_sp_group_ptrs.daddr,
	       base + IMGU_REG_SP_DMEM_BASE(0) + bi->info.sp.per_frame_data);

	writel(IMGU_ABI_SP_SWSTATE_TERMINATED,
	       base + IMGU_REG_SP_DMEM_BASE(0) + bi->info.sp.sw_state);

	writel(1, base + IMGU_REG_SP_DMEM_BASE(0) + bi->info.sp.invalidate_tlb);

	if (ipu3_css_hw_start_sp(css, 0))
		return -EIO;

	writel(0, base + IMGU_REG_SP_DMEM_BASE(0) + bi->info.sp.isp_started);
	writel(0, base + IMGU_REG_SP_DMEM_BASE(0) +
	       bi->info.sp.host_sp_queues_initialized);
	writel(0, base + IMGU_REG_SP_DMEM_BASE(0) + bi->info.sp.sleep_mode);
	writel(0, base + IMGU_REG_SP_DMEM_BASE(0) + bi->info.sp.invalidate_tlb);
	writel(IMGU_ABI_SP_COMM_COMMAND_READY, base + IMGU_REG_SP_DMEM_BASE(0)
	       + bi->info.sp.host_sp_com + IMGU_ABI_SP_COMM_COMMAND);

	/* Enable all events for all queues */

	for (i = 0; i < IPU3_CSS_PIPE_ID_NUM; i++)
		writel(event_mask, base + IMGU_REG_SP_DMEM_BASE(0)
		       + bi->info.sp.host_sp_com
		       + IMGU_ABI_SP_COMM_EVENT_IRQ_MASK(i));
	writel(1, base + IMGU_REG_SP_DMEM_BASE(0) +
	       bi->info.sp.host_sp_queues_initialized);

	/* Start SP1 */

	bi = &css->fwp->binary_header[css->fw_sp[1]];

	writel(IMGU_ABI_SP_SWSTATE_TERMINATED,
	       base + IMGU_REG_SP_DMEM_BASE(1) + bi->info.sp.sw_state);

	if (ipu3_css_hw_start_sp(css, 1))
		return -EIO;

	writel(IMGU_ABI_SP_COMM_COMMAND_READY, base + IMGU_REG_SP_DMEM_BASE(1)
	       + bi->info.sp.host_sp_com + IMGU_ABI_SP_COMM_COMMAND);

	return 0;
}

static void ipu3_css_hw_cleanup(struct ipu3_css *css)
{
	void __iomem *const base = css->base;

	/** Reset CSS **/

	/* Clear the CSS busy signal */
	readl(base + IMGU_REG_GP_BUSY);
	writel(0, base + IMGU_REG_GP_BUSY);

	/* Wait for idle signal */
	if (ipu3_css_hw_wait(css, IMGU_REG_STATE, IMGU_STATE_IDLE_STS,
			     IMGU_STATE_IDLE_STS))
		dev_err(css->dev, "failed to shut down hw cleanly\n");

	/* Reset the css */
	writel(readl(base + IMGU_REG_PM_CTRL) | IMGU_PM_CTRL_FORCE_RESET,
	       base + IMGU_REG_PM_CTRL);

	usleep_range(200, 300);
}

static void ipu3_css_pool_cleanup(struct ipu3_css *css,
				  struct ipu3_css_pool *pool)
{
	int i;

	for (i = 0; i < IPU3_CSS_POOL_SIZE; i++)
		ipu3_css_dma_free(css->dev, &pool->entry[i].param);
}

static int ipu3_css_pool_init(struct ipu3_css *css, struct ipu3_css_pool *pool,
			      int size)
{
	int n;

	for (n = 0; n < IPU3_CSS_POOL_SIZE; n++) {
		pool->entry[n].framenum = INT_MIN;
		if (ipu3_css_dma_alloc(css->dev, &pool->entry[n].param, size))
			goto fail;
	}

	pool->last = IPU3_CSS_POOL_SIZE;

	return 0;

fail:
	ipu3_css_pool_cleanup(css, pool);
	return -ENOMEM;
}

/*
 * Check that the following call to pool_get succeeds.
 * Return negative on error.
 */
static int ipu3_css_pool_check(struct ipu3_css_pool *pool, long framenum)
{
	/* Get the oldest entry */
	int n = (pool->last + 1) % IPU3_CSS_POOL_SIZE;

	/* Is it old enough? */
	if (pool->entry[n].framenum + IPU3_CSS_POOL_SIZE > framenum)
		return -ENOSPC;

	return n;
}

/*
 * Allocate a new parameter from pool at frame number `framenum'.
 * Release the oldest entry in the pool to make space for the new entry.
 * Return negative on error.
 */
static int ipu3_css_pool_get(struct ipu3_css_pool *pool, long framenum)
{
	int n = ipu3_css_pool_check(pool, framenum);

	if (n < 0)
		return n;

	pool->entry[n].framenum = framenum;
	pool->last = n;

	return n;
}

/*
 * Undo, for all practical purposes, the effect of pool_get().
 */
static void ipu3_css_pool_put(struct ipu3_css_pool *pool)
{
	pool->entry[pool->last].framenum = INT_MIN;
	pool->last = (pool->last + IPU3_CSS_POOL_SIZE - 1) % IPU3_CSS_POOL_SIZE;
}

static const struct ipu3_css_map
*ipu3_css_pool_last(struct ipu3_css_pool *pool, unsigned int n)
{
	static const struct ipu3_css_map null_map = { 0 };
	int i = (pool->last + IPU3_CSS_POOL_SIZE - n) % IPU3_CSS_POOL_SIZE;

	BUG_ON(n >= IPU3_CSS_POOL_SIZE);

	if (pool->entry[i].framenum < 0)
		return &null_map;

	return &pool->entry[i].param;
}

static const int ipu3_css_fw_obgrid_size(const struct imgu_fw_info *bi)
{
	unsigned int stripes = bi->info.isp.sp.iterator.num_stripes;
	unsigned int width, height, obgrid_size;

	width = ALIGN(DIV_ROUND_UP(bi->info.isp.sp.internal.max_width,
		IMGU_OBGRID_TILE_SIZE * 2) + 1, IPU3_UAPI_ISP_VEC_ELEMS / 4);
	height = DIV_ROUND_UP(bi->info.isp.sp.internal.max_height,
		IMGU_OBGRID_TILE_SIZE * 2) + 1;
	obgrid_size = PAGE_ALIGN(width * height *
		sizeof(struct ipu3_uapi_obgrid_param)) * stripes;

	return obgrid_size;
}

/* Generate unity morphing table without morphing effect */
static void ipu3_css_cfg_gdc_table(struct ipu3_uapi_gdc_warp_param *gdc,
				   int frame_in_x, int frame_in_y,
				   int frame_out_x, int frame_out_y)
{
	static const unsigned int S = IPU3_UAPI_GDC_FRAC_BITS;
	static const unsigned int XMEM_ALIGN = 4;
	const unsigned int XMEM_ALIGN_MASK = ~(XMEM_ALIGN - 1);
	static const unsigned int BCI_ENV = 4;
	static const unsigned int BYP = 2;	/* Bytes per pixel */
	const unsigned int OFFSET_X = 2 * IMGU_DVS_BLOCK_W + 1;
	const unsigned int OFFSET_Y = IMGU_DVS_BLOCK_H + 1;

	struct ipu3_uapi_gdc_warp_param gdc_luma, gdc_chroma;

	unsigned int blocks_x = ALIGN(DIV_ROUND_UP(frame_out_x,
						   IMGU_DVS_BLOCK_W), 2);
	unsigned int blocks_y = DIV_ROUND_UP(frame_out_y, IMGU_DVS_BLOCK_H);
	unsigned int y0, x0, x1, x, y;

	/* Global luma settings */
	gdc_luma.origin_x = gdc_luma.origin_y = 0;
	gdc_luma.p0_x = (OFFSET_X - (OFFSET_X & XMEM_ALIGN_MASK)) << S;
	gdc_luma.p0_y = 0;
	gdc_luma.p1_x = gdc_luma.p0_x + (IMGU_DVS_BLOCK_W << S);
	gdc_luma.p1_y = gdc_luma.p0_y;
	gdc_luma.p2_x = gdc_luma.p0_x;
	gdc_luma.p2_y = gdc_luma.p0_y + (IMGU_DVS_BLOCK_H << S);
	gdc_luma.p3_x = gdc_luma.p1_x;
	gdc_luma.p3_y = gdc_luma.p2_y;

	gdc_luma.in_block_width = IMGU_DVS_BLOCK_W +
				  (OFFSET_X - (OFFSET_X & XMEM_ALIGN_MASK)) +
				  BCI_ENV;
	gdc_luma.in_block_width_a = DIV_ROUND_UP(gdc_luma.in_block_width,
						 IPU3_UAPI_ISP_VEC_ELEMS);
	gdc_luma.in_block_width_b = DIV_ROUND_UP(gdc_luma.in_block_width,
						 IMGU_ABI_ISP_DDR_WORD_BYTES /
						 BYP);
	gdc_luma.in_block_height = IMGU_DVS_BLOCK_H + BCI_ENV;
	gdc_luma.padding = 0;

	/* Global chroma settings */
	gdc_chroma.origin_x = gdc_chroma.origin_y = 0;
	gdc_chroma.p0_x = 0;
	gdc_chroma.p0_y = 0;
	gdc_chroma.p1_x = gdc_chroma.p0_x + (IMGU_DVS_BLOCK_W << S);
	gdc_chroma.p1_y = gdc_chroma.p0_y;
	gdc_chroma.p2_x = gdc_chroma.p0_x;
	gdc_chroma.p2_y = gdc_chroma.p0_y + (IMGU_DVS_BLOCK_H / 2 << S);
	gdc_chroma.p3_x = gdc_chroma.p1_x;
	gdc_chroma.p3_y = gdc_chroma.p2_y;

	gdc_chroma.in_block_width = IMGU_DVS_BLOCK_W + BCI_ENV;
	gdc_chroma.in_block_width_a = DIV_ROUND_UP(gdc_chroma.in_block_width,
						   IPU3_UAPI_ISP_VEC_ELEMS);
	gdc_chroma.in_block_width_b = DIV_ROUND_UP(gdc_chroma.in_block_width,
						   IMGU_ABI_ISP_DDR_WORD_BYTES /
						   BYP);
	gdc_chroma.in_block_height = IMGU_DVS_BLOCK_H / 2 + BCI_ENV;
	gdc_chroma.padding = 0;

	/* Calculate block offsets for luma and chroma */
	for (y0 = 0; y0 < blocks_y; y0++) {
		for (x0 = 0; x0 < blocks_x / 2; x0++) {
			for (x1 = 0; x1 < 2; x1++) {
				/* Luma blocks */
				x = (x0 * 2 + x1) * IMGU_DVS_BLOCK_W + OFFSET_X;
				x &= XMEM_ALIGN_MASK;
				y = y0 * IMGU_DVS_BLOCK_H + OFFSET_Y;
				*gdc = gdc_luma;
				gdc->in_addr_offset =
				    (y * frame_in_x + x) * BYP;
				gdc++;
			}

			/* Chroma block */
			x = x0 * IMGU_DVS_BLOCK_W + OFFSET_X / 2;
			x &= XMEM_ALIGN_MASK;
			y = y0 * (IMGU_DVS_BLOCK_H / 2) + OFFSET_Y / 2;
			*gdc = gdc_chroma;
			gdc->in_addr_offset = (y * frame_in_x + x) * BYP;
			gdc++;
		}
	}
}

static unsigned int ipu3_css_scaler_get_exp(unsigned int counter,
					    unsigned int divider)
{
	unsigned int i = 0;

	while (counter <= divider / 2) {
		divider /= 2;
		i++;
	}

	return i;
}

/* Set up the CSS scaler look up table */
static void ipu3_css_scaler_setup_lut(unsigned int taps,
				      unsigned int input_width,
				      unsigned int output_width,
				      int phase_step_correction,
				      const int *coeffs,
				      unsigned int coeffs_size,
				      s8 coeff_lut[IMGU_SCALER_PHASES *
						   IMGU_SCALER_FILTER_TAPS],
				      struct ipu3_css_scaler_info *info)
{
	int tap;
	int phase;

	int exponent = ipu3_css_scaler_get_exp(output_width, input_width);
	int mantissa = (1 << exponent) * output_width;
	unsigned int phase_step = 0;
	int phase_sum_left = 0;
	int phase_sum_right = 0;

	for (phase = 0; phase < IMGU_SCALER_PHASES; phase++) {
		for (tap = 0; tap < taps; tap++) {
			/* flip table to for convolution reverse indexing */
			s64 coeff = coeffs[coeffs_size -
					   ((tap * (coeffs_size / taps)) +
					    phase) - 1];
			coeff *= mantissa;
			coeff /= input_width;

			/* Add +"0.5" */
			coeff += 1 << (IMGU_SCALER_COEFF_BITS - 1);
			coeff >>= IMGU_SCALER_COEFF_BITS;

			coeff_lut[phase * IMGU_SCALER_FILTER_TAPS + tap] =
			    coeff;
		}
	}

	phase_step = ((IMGU_SCALER_PHASES *
		       (1 << IMGU_SCALER_PHASE_COUNTER_PREC_REF)
		       * output_width)) / input_width;
	phase_step += phase_step_correction;
	phase_sum_left = (taps / 2 * IMGU_SCALER_PHASES *
			  (1 << IMGU_SCALER_PHASE_COUNTER_PREC_REF))
	    - (1 << (IMGU_SCALER_PHASE_COUNTER_PREC_REF - 1));
	phase_sum_right = (taps / 2 * IMGU_SCALER_PHASES *
			   (1 << IMGU_SCALER_PHASE_COUNTER_PREC_REF))
	    + (1 << (IMGU_SCALER_PHASE_COUNTER_PREC_REF - 1));

	info->exp_shift = IMGU_SCALER_MAX_EXPONENT_SHIFT - exponent;
	info->pad_left = (phase_sum_left % phase_step == 0) ?
	    phase_sum_left / phase_step - 1 : phase_sum_left / phase_step;
	info->pad_right = (phase_sum_right % phase_step == 0) ?
	    phase_sum_right / phase_step - 1 : phase_sum_right / phase_step;
	info->phase_init = phase_sum_left - phase_step * info->pad_left;
	info->phase_step = phase_step;
	info->crop_left = taps - 1;
	info->crop_top = taps - 1;
}

/*
 * Calculates the exact output image width/height, based on phase_step setting
 * (must be perfectly aligned with hardware).
 */
static unsigned int ipu3_css_scaler_calc_scaled_output(unsigned int input,
					struct ipu3_css_scaler_info *info)
{
	unsigned int arg1 = input * info->phase_step +
		(1 - IMGU_SCALER_TAPS_Y / 2) *
		IMGU_SCALER_FIR_PHASES - IMGU_SCALER_FIR_PHASES
		/ (2 * IMGU_SCALER_PHASES);
	unsigned int arg2 = ((IMGU_SCALER_TAPS_Y / 2) * IMGU_SCALER_FIR_PHASES
		+ IMGU_SCALER_FIR_PHASES / (2 * IMGU_SCALER_PHASES))
		* IMGU_SCALER_FIR_PHASES + info->phase_step / 2;

	return ((arg1 + (arg2 - IMGU_SCALER_FIR_PHASES * info->phase_step)
		/ IMGU_SCALER_FIR_PHASES) / (2 * IMGU_SCALER_FIR_PHASES)) * 2;
}

/*
 * Calcuates the output width and height, given the luma
 * and chroma details of a scaler
 */
static int ipu3_css_scaler_calc(struct ipu3_css *css,
				struct ipu3_uapi_osys_config *cfg,
				struct ipu3_css_scaler_info *info_luma,
				struct ipu3_css_scaler_info *info_chroma,
				unsigned int *output_width,
				unsigned int *output_height)
{
	unsigned int target_width = css->queue[IPU3_CSS_QUEUE_VF].pix_fmt.width;
	unsigned int target_height =
	    css->queue[IPU3_CSS_QUEUE_VF].pix_fmt.height;
	int input_width = css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width;
	int input_height = css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;
	int out_width = target_width;
	int out_height = target_height;
	unsigned int height_alignment = 2;
	int phase_step_correction = -1;

	/*
	 * Calculate scaled output width. If the horizontal and vertical scaling
	 * factor is different, then choose the biggest and crop off excess
	 * lines or columns after formatting.
	 */
	if (target_height * input_width > target_width * input_height)
		target_width = DIV_ROUND_UP(target_height * input_width,
			input_height);

	/* memset(cfg, 0, sizeof(*cfg)); */
	memset(&cfg->scaler_coeffs_chroma, 0,
	       sizeof(cfg->scaler_coeffs_chroma));
	memset(&cfg->scaler_coeffs_luma, 0, sizeof(*cfg->scaler_coeffs_luma));
	do {
		phase_step_correction++;

		ipu3_css_scaler_setup_lut(IMGU_SCALER_TAPS_Y,
					  input_width, target_width,
					  phase_step_correction,
					  ipu3_css_downscale_4taps,
					  IMGU_SCALER_DOWNSCALE_4TAPS_LEN,
					  cfg->scaler_coeffs_luma, info_luma);

		ipu3_css_scaler_setup_lut(IMGU_SCALER_TAPS_UV,
					  input_width, target_width,
					  phase_step_correction,
					  ipu3_css_downscale_2taps,
					  IMGU_SCALER_DOWNSCALE_2TAPS_LEN,
					  cfg->scaler_coeffs_chroma,
					  info_chroma);

		out_width = ipu3_css_scaler_calc_scaled_output(input_width,
							       info_luma);
		out_height = ipu3_css_scaler_calc_scaled_output(input_height,
								info_luma);
	} while ((out_width < target_width || out_height < target_height
		  || !IS_ALIGNED(out_height, height_alignment))
		 && phase_step_correction <= 5);

	*output_width = out_width;
	*output_height = out_height;

	return 0;
}

static void ipu3_css_osys_set_format(enum ipu3_uapi_frame_format host_format,
				     unsigned int *osys_format,
				     unsigned int *osys_tiling)
{
	*osys_format = IPU3_UAPI_OSYS_FORMAT_YUV420;
	*osys_tiling = IPU3_UAPI_OSYS_TILING_NONE;

	switch (host_format) {
	case IPU3_UAPI_FRAME_FORMAT_YUV420:
		*osys_format = IPU3_UAPI_OSYS_FORMAT_YUV420;
		break;
	case IPU3_UAPI_FRAME_FORMAT_YV12:
		*osys_format = IPU3_UAPI_OSYS_FORMAT_YV12;
		break;
/*	case IMGU_ABI_FRAME_FORMAT_YUV_LINE:
		*osys_format = IMGU_ABI_OSYS_FORMAT_M420;
		break;
	*/
	case IPU3_UAPI_FRAME_FORMAT_NV12:
		*osys_format = IPU3_UAPI_OSYS_FORMAT_NV12;
		break;
	case IMGU_ABI_FRAME_FORMAT_NV16:
		*osys_format = IMGU_ABI_OSYS_FORMAT_NV16;
		break;
	case IPU3_UAPI_FRAME_FORMAT_NV21:
		*osys_format = IPU3_UAPI_OSYS_FORMAT_NV21;
		break;
	case IPU3_UAPI_FRAME_FORMAT_NV12_TILEY:
		*osys_format = IPU3_UAPI_OSYS_FORMAT_NV12;
		*osys_tiling = IPU3_UAPI_OSYS_TILING_Y;
		break;
	default:
		/* For now, assume use default values */
		break;
	}
}

/* Function calculates input frame stripe offset, based .. */
/* .. on output frame stripe offset and filter parameters */
static int ipu3_css_osys_calc_stripe_offset(int stripe_offset_out,
					    int fir_phases,
					    int phase_init,
					    int phase_step, int pad_left)
{
	int stripe_offset_inp;

	stripe_offset_inp = stripe_offset_out * fir_phases -
	    pad_left * phase_step;
	stripe_offset_inp = DIV_ROUND_UP(stripe_offset_inp -
					 phase_init, phase_step);

	return stripe_offset_inp;
}

/*
 * Calcuate input frame phase, given the output frame
 * stripe offset and filter parameters
 */
static int ipu3_css_osys_calc_stripe_phase_init(
				int stripe_offset_out,
				int fir_phases,
				int phase_init,
				int phase_step,
				int pad_left)
{
	int stripe_phase_init_inp;
	int stripe_offset_inp;

	stripe_offset_inp = ipu3_css_osys_calc_stripe_offset(stripe_offset_out,
							     fir_phases,
							     phase_init,
							     phase_step,
							     pad_left);

	stripe_phase_init_inp = phase_init +
	    ((pad_left + stripe_offset_inp) * phase_step) -
	    stripe_offset_out * fir_phases;

	return stripe_phase_init_inp;
}

/*
 * This function calculates input frame stripe width,
 * based on output frame stripe offset and filter parameters
 */
static int ipu3_css_osys_calc_inp_stripe_width(
				int stripe_width_out,
				int fir_phases,
				int phase_init,
				int phase_step,
				int fir_taps,
				int pad_left,
				int pad_right)
{
	int stripe_width_inp;

	stripe_width_inp = (stripe_width_out + fir_taps - 1) * fir_phases;
	stripe_width_inp = DIV_ROUND_UP(stripe_width_inp -
					phase_init, phase_step);
	stripe_width_inp = stripe_width_inp - pad_left - pad_right;

	return stripe_width_inp;
}

/*
 * This function calculates output frame stripe width, basedi
 * on output frame stripe offset and filter parameters
 */
static int ipu3_css_osys_out_stripe_width(
				int stripe_width_inp,
				int fir_phases,
				int phase_init,
				int phase_step,
				int fir_taps,
				int pad_left,
				int pad_right,
				int column_offset)
{
	int stripe_width_out;

	stripe_width_out = (pad_left + stripe_width_inp +
			    pad_right - column_offset) * phase_step;
	stripe_width_out = (stripe_width_out + phase_init) / fir_phases;
	stripe_width_out -= fir_taps - 1;

	return stripe_width_out;
}

#define SCALER_elems_per_vec    0x10
#define SCALER_filter_taps_y    0x4
#define SCALER_out_bpp          0x8

#define HIVE_OF_SYS_SCALER_TO_FA_OFFSET         0xC
#define HIVE_OF_SYS_OF_TO_FA_OFFSET             0x8

#define scaler_ms_to_outformacc_sl_addr 0x400
#define scaler_to_of_ack_fa_addr   (0xC00  + HIVE_OF_SYS_SCALER_TO_FA_OFFSET)
#define of_to_of_ack_fa_addr (0xC00 + HIVE_OF_SYS_OF_TO_FA_OFFSET)
#define outformacc_ms_to_scaler_sl_addr 0
#define OSYS_PHASES             0x20
#define OSYS_FILTER_TAPS        0x4
#define SCALER_intr_bpp         10

#define _PS_SNR_PRESERVE_BITS   (3)
#define CNTX_bpp                11
#define SCALER_filter_taps_uv   (SCALER_filter_taps_y/2)

#define VMEM2_elems_per_vec     (SCALER_elems_per_vec)
#define CNTX_stride_y           (SCALER_filter_taps_y + 1)
#define MAX_FRAME_WIDTH         3840
#define VMEM3_elems_per_vec     (SCALER_elems_per_vec)

#define VER_CNTX_WORDS          DIV_ROUND_UP((SCALER_out_bpp + \
	_PS_SNR_PRESERVE_BITS), CNTX_bpp)	/* 1 */
#define MAX_INPUT_BLOCK_HEIGHT  64
#define HOR_CNTX_WORDS          DIV_ROUND_UP((SCALER_intr_bpp + \
	_PS_SNR_PRESERVE_BITS), CNTX_bpp)	/* 2 */
#define MAX_OUTPUT_BLOCK_WIDTH  128
#define CNTX_stride_uv          (SCALER_filter_taps_uv + 1)

#define OSYS_PHASE_COUNTER_PREC_REF     (6)
#define VMEM1_y_size            (OSYS_BLOCK_HEIGHT * VMEM1_y_stride)
#define VMEM1_uv_size           (VMEM1_y_size / 4)
#define VMEM1_out_buf_addr      (VMEM1_inp_buf_addr + \
	(OSYS_NUM_INPUT_BUFFERS * VMEM1_buf_size))
#define OSYS_NUM_OUTPUT_BUFFERS (2)

/* transpose of input height */
#define VMEM2_vecs_per_line \
	(DIV_ROUND_UP(OSYS_BLOCK_HEIGHT, VMEM2_elems_per_vec))
/* size in words (vectors)  */
#define VMEM2_buf_size \
	(VMEM2_vecs_per_line * VMEM2_lines_per_block)
#define VMEM3_ver_y_size        (((CNTX_stride_y * MAX_FRAME_WIDTH \
	/ VMEM3_elems_per_vec) * VER_CNTX_WORDS))
#define VMEM3_hor_y_size        (((CNTX_stride_y * MAX_INPUT_BLOCK_HEIGHT \
	/ VMEM3_elems_per_vec) * HOR_CNTX_WORDS))
#define VMEM3_ver_y_extra       (((CNTX_stride_y * MAX_OUTPUT_BLOCK_WIDTH \
	/ VMEM3_elems_per_vec) * VER_CNTX_WORDS))
#define VMEM3_ver_u_size        (((CNTX_stride_uv * MAX_FRAME_WIDTH \
	/ VMEM3_elems_per_vec) * VER_CNTX_WORDS) / 2)
#define VMEM3_hor_u_size        (((CNTX_stride_y * MAX_INPUT_BLOCK_HEIGHT \
	/ VMEM3_elems_per_vec) * HOR_CNTX_WORDS) / 2)
#define VMEM3_ver_u_extra       (((CNTX_stride_uv * MAX_OUTPUT_BLOCK_WIDTH \
	/ VMEM3_elems_per_vec) * VER_CNTX_WORDS) / 2)
#define VMEM3_ver_v_size        (((CNTX_stride_uv * MAX_FRAME_WIDTH \
	/ VMEM3_elems_per_vec) * VER_CNTX_WORDS) / 2)

#define OSYS_DMA_CROP_W_LIMIT   (64)
#define OSYS_DMA_CROP_H_LIMIT   (4)
#define ISP_VEC_NELEMS                         64
#define LUMA_TO_CHROMA_RATIO    (2)
#define OSYS_FIR_PHASES \
	(OSYS_PHASES << OSYS_PHASE_COUNTER_PREC_REF)
#define OSYS_TAPS_UV                            (OSYS_FILTER_TAPS / 2)
#define INPUT_BLOCK_WIDTH       (128)
#define OSYS_TAPS_Y                                     (OSYS_FILTER_TAPS)
#define FIFO_ADDR_SCALER_TO_FMT (scaler_ms_to_outformacc_sl_addr >> 2)
#define FIFO_ADDR_SCALER_TO_SP  (scaler_to_of_ack_fa_addr >> 2)
#define VMEM1_inp_buf_addr      (0)
#define VMEM1_y_stride          (OSYS_BLOCK_WIDTH / VMEM1_elems_per_vec)
#define VMEM1_buf_size          (VMEM1_v_offset + VMEM1_uv_size)
#define VMEM1_u_offset          (VMEM1_y_size)
#define VMEM1_v_offset          (VMEM1_u_offset + VMEM1_uv_size)
#define VMEM1_uv_stride         (VMEM1_y_stride / 2)
#define OSYS_NUM_INPUT_BUFFERS  (2)
#define VMEM1_int_buf_addr      (VMEM1_out_buf_addr + \
	(OSYS_NUM_OUTPUT_BUFFERS * VMEM1_buf_size))
#define VMEM1_elems_per_vec     (HIVE_OF_SYS_OF_SYSTEM_NWAYS)
#define OSYS_NUM_INTERM_BUFFERS (2)
#define VMEM2_buf_y_addr        (0)
#define VMEM2_buf_y_stride      (VMEM2_vecs_per_line)
#define VMEM2_buf_u_addr        (VMEM2_buf_y_addr + VMEM2_buf_size)
#define VMEM2_buf_v_addr        (VMEM2_buf_u_addr + VMEM2_buf_size/4)
#define VMEM2_buf_uv_stride     (VMEM2_vecs_per_line/2)
#define VMEM2_lines_per_block   (192)	/* 1.5 x depth of intermediate buffer */
#define VMEM3_hor_y_addr        (VMEM3_ver_y_addr + VMEM3_ver_y_size)
#define VMEM3_hor_u_addr        (VMEM3_ver_u_addr + VMEM3_ver_u_size)
#define VMEM3_hor_v_addr        (VMEM3_ver_v_addr + VMEM3_ver_v_size)
#define VMEM3_ver_y_addr        (0)
#define VMEM3_ver_u_addr        (VMEM3_ver_y_addr + VMEM3_ver_y_size + \
	max(VMEM3_hor_y_size, VMEM3_ver_y_extra))
#define VMEM3_ver_v_addr        (VMEM3_ver_u_addr + VMEM3_ver_u_size + \
	max(VMEM3_hor_u_size, VMEM3_ver_u_extra))
#define OSYS_BLOCK_HEIGHT               32
#define OSYS_BLOCK_WIDTH                (2 * ISP_VEC_NELEMS)
#define HIVE_OF_SYS_OF_SYSTEM_NWAYS             32
#define FIFO_ADDR_FMT_TO_SP     (of_to_of_ack_fa_addr >> 2)
#define FIFO_ADDR_FMT_TO_SCALER (outformacc_ms_to_scaler_sl_addr >> 2)
#define VMEM1_hst_buf_addr      (VMEM1_int_buf_addr + \
	(OSYS_NUM_INTERM_BUFFERS * VMEM1_buf_size))
#define VMEM1_hst_buf_stride    (120)
#define VMEM1_hst_buf_nlines    (3)

/*
 * This function configures the Output System, given the number of
 * stripes, scaler luma and chrome parameters
 */
static int ipu3_css_osys_calc(struct ipu3_css *css, unsigned int stripes,
			      struct ipu3_uapi_osys_config *osys,
			      struct ipu3_css_scaler_info *scaler_luma,
			      struct ipu3_css_scaler_info *scaler_chroma,
			      struct ipu3_uapi_stripes block_stripes
						[IPU3_UAPI_MAX_STRIPES])
{
	struct {
		/* Output pins */
		unsigned int enable;
		unsigned int format;
		unsigned int flip;
		unsigned int mirror;
		unsigned int tiling;
		unsigned int reduce_range;
		unsigned int width;
		unsigned int height;
		unsigned int stride;
		unsigned int scaled;
		unsigned int crop_left;
		unsigned int crop_top;
	} frame_params[IPU3_UAPI_OSYS_PINS];

	struct {
		unsigned int processing_mode;
		unsigned int phase_step;
		unsigned int exp_shift;
		unsigned int phase_init_left_y;
		unsigned int phase_init_left_uv;
		unsigned int phase_init_top_y;
		unsigned int phase_init_top_uv;
		unsigned int pad_left_y;
		unsigned int pad_left_uv;
		unsigned int pad_right_y;
		unsigned int pad_right_uv;
		unsigned int pad_top_y;
		unsigned int pad_top_uv;
		unsigned int pad_bottom_y;
		unsigned int pad_bottom_uv;
		unsigned int crop_left_y;
		unsigned int crop_top_y;
		unsigned int crop_left_uv;
		unsigned int crop_top_uv;
		unsigned int start_column_y;
		unsigned int start_column_uv;
		unsigned int chunk_width;
		unsigned int chunk_height;
		unsigned int block_width;
		unsigned int block_height;
		unsigned int input_width;
		unsigned int input_height;
		int output_width[IPU3_UAPI_OSYS_PINS];
		int output_height[IPU3_UAPI_OSYS_PINS];
		int output_offset[IPU3_UAPI_OSYS_PINS];
	} stripe_params[IPU3_UAPI_MAX_STRIPES];

	struct {
		unsigned int input_width;
		unsigned int input_height;
		enum ipu3_uapi_frame_format input_format;
		unsigned int pin_width[IPU3_UAPI_OSYS_PINS];
		unsigned int pin_height[IPU3_UAPI_OSYS_PINS];
		unsigned int pin_stride[IPU3_UAPI_OSYS_PINS];
		enum ipu3_uapi_frame_format pin_format[IPU3_UAPI_OSYS_PINS];
		int chunk_width;
		int chunk_height;
		int block_height;
		int block_width;
	} reso;

	int output_width;
	int pin, s;
	struct ipu3_uapi_osys_formatter_params *param;

	memset(osys, 0, sizeof(*osys));

	memset(&frame_params, 0xfe, sizeof(frame_params));
	memset(&stripe_params, 0xfe, sizeof(stripe_params));
	memset(&reso, 0xfe, sizeof(reso));

	if (ipu3_css_scaler_calc(css, osys, scaler_luma, scaler_chroma,
				 &reso.pin_width[IPU3_UAPI_OSYS_PIN_VF],
				 &reso.pin_height[IPU3_UAPI_OSYS_PIN_VF]))
		return -EINVAL;
	output_width = reso.pin_width[IPU3_UAPI_OSYS_PIN_VF];

	if (output_width < css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width / 2) {
		/* Scaling factor <= 0.5 */
		reso.chunk_width = IMGU_OSYS_BLOCK_WIDTH;
		reso.block_width = IMGU_OSYS_BLOCK_WIDTH;
	} else { /* 0.5 <= Scaling factor <= 1.0 */
		reso.chunk_width = IMGU_OSYS_BLOCK_WIDTH / 2;
		reso.block_width = IMGU_OSYS_BLOCK_WIDTH;
	}

	if (output_width <=
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width * 7 / 8) {
		/* Scaling factor <= 0.875 */
		reso.chunk_height = IMGU_OSYS_BLOCK_HEIGHT;
		reso.block_height = IMGU_OSYS_BLOCK_HEIGHT;
	} else { /* 1.0 <= Scaling factor <= 1.75 */
		reso.chunk_height = IMGU_OSYS_BLOCK_HEIGHT / 2;
		reso.block_height = IMGU_OSYS_BLOCK_HEIGHT;
	}

	/**** Frame params ****/

	/* Input width for Output System is output width of DVS (with GDC) */
	reso.input_width = css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width;

	/* Input height for Output System is output height of DVS (with GDC) */
	reso.input_height = css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;
	reso.input_format =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->frame_format;

	reso.pin_width[IPU3_UAPI_OSYS_PIN_OUT] =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width;
	reso.pin_height[IPU3_UAPI_OSYS_PIN_OUT] =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;
	reso.pin_stride[IPU3_UAPI_OSYS_PIN_OUT] =
	    css->queue[IPU3_CSS_QUEUE_OUT].width_pad;
	reso.pin_format[IPU3_UAPI_OSYS_PIN_OUT] =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->frame_format;

	reso.pin_stride[IPU3_UAPI_OSYS_PIN_VF] =
	    css->queue[IPU3_CSS_QUEUE_VF].width_pad;
	reso.pin_format[IPU3_UAPI_OSYS_PIN_VF] =
	    css->queue[IPU3_CSS_QUEUE_VF].css_fmt->frame_format;

	/* Configure the frame parameters for all output pins */

	frame_params[IPU3_UAPI_OSYS_PIN_OUT].width =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width;
	frame_params[IPU3_UAPI_OSYS_PIN_OUT].height =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;
	frame_params[IPU3_UAPI_OSYS_PIN_VF].width =
	    css->queue[IPU3_CSS_QUEUE_VF].pix_fmt.width;
	frame_params[IPU3_UAPI_OSYS_PIN_VF].height =
	    css->queue[IPU3_CSS_QUEUE_VF].pix_fmt.height;
	frame_params[IPU3_UAPI_OSYS_PIN_VF].crop_top = 0;
	frame_params[IPU3_UAPI_OSYS_PIN_VF].crop_left = 0;

	for (pin = 0; pin < IPU3_UAPI_OSYS_PINS; pin++) {
		int enable = 0;
		int scaled = 0;
		unsigned int format = 0;
		unsigned int tiling = 0;

		frame_params[pin].flip = 0;
		frame_params[pin].mirror = 0;
		frame_params[pin].reduce_range = 0;
		if (reso.pin_width[pin] != 0 && reso.pin_height[pin] != 0) {
			enable = 1;
			if (pin == IPU3_UAPI_OSYS_PIN_OUT) {
				if (reso.input_width < reso.pin_width[pin] ||
				    reso.input_height < reso.pin_height[pin])
					return -EINVAL;
				/* When input and output resolution is
				 * different instead of scaling, cropping
				 * should happen. Determine the crop factor
				 * to do the symmetric cropping
				 */
				frame_params[pin].crop_left = roundclosest_down(
						(reso.input_width -
						 reso.pin_width[pin]) / 2,
						 OSYS_DMA_CROP_W_LIMIT);
				frame_params[pin].crop_top = roundclosest_down(
						(reso.input_height -
						 reso.pin_height[pin]) / 2,
						 OSYS_DMA_CROP_H_LIMIT);
			} else {
				if (reso.pin_width[pin] !=
				    reso.input_width ||
				    reso.pin_height[pin] != reso.input_height) {
					/* If resolution is different at input
					 * and output of OSYS, scaling is
					 * considered except when pin is MAIN.
					 * Later it will be decide whether
					 * scaler factor is 1 or other
					 * and cropping has to be done or not.
					 */
					scaled = 1;
				}
			}
			ipu3_css_osys_set_format(reso.pin_format[pin], &format,
						 &tiling);
		} else
			enable = 0;
		frame_params[pin].enable = enable;
		frame_params[pin].format = format;
		frame_params[pin].tiling = tiling;
		/* frame_params[pin].width  = reso.pin_width[pin]; */
		/* frame_params[pin].height = reso.pin_height[pin]; */
		frame_params[pin].stride = reso.pin_stride[pin];
		frame_params[pin].scaled = scaled;
	}

	/*
	 * Calculate scaler configuration parameters based on input and output
	 * resolution.
	 */

	if (frame_params[IPU3_UAPI_OSYS_PIN_VF].enable) {
		/* When aspect ratio is different between target resolution and
		 * required resolution, determine the crop factor to do
		 * symmetric cropping
		 */
		frame_params[IPU3_UAPI_OSYS_PIN_VF].crop_left =
			roundclosest_down((reso.pin_width[IPU3_UAPI_OSYS_PIN_VF] -
			frame_params[IPU3_UAPI_OSYS_PIN_VF].width) / 2,
			OSYS_DMA_CROP_W_LIMIT);
		frame_params[IPU3_UAPI_OSYS_PIN_VF].crop_top =
			roundclosest_down((reso.pin_height[IPU3_UAPI_OSYS_PIN_VF] -
			frame_params[IPU3_UAPI_OSYS_PIN_VF].height) / 2,
			OSYS_DMA_CROP_H_LIMIT);

		if (reso.input_height % 4 || reso.input_width % 8) {
			dev_err(css->dev, "OSYS input width is not multiple of 8 or\n");
			dev_err(css->dev, "height is not multiple of 4\n");
			return -EINVAL;
		}
	}

	/* stripe parameters */

	if (frame_params[IPU3_UAPI_OSYS_PIN_VF].enable) {
		output_width = reso.pin_width[IPU3_UAPI_OSYS_PIN_VF];
	} else {
		/* in case scaler output is not enabled
		 * take output width as input width since
		 * there is no scaling at main pin.
		 * Due to the fact that main pin can be different
		 * from input resolution to osys in the case of cropping,
		 * main pin resolution is not taken.
		 */
		output_width = reso.input_width;
	}

	for (s = 0; s < stripes; s++) {
		int stripe_offset_inp_y = 0;
		int stripe_offset_inp_uv = 0;
		int stripe_offset_out_y = 0;
		int stripe_offset_out_uv = 0;
		int stripe_phase_init_y = scaler_luma->phase_init;
		int stripe_phase_init_uv = scaler_chroma->phase_init;
		int stripe_offset_blk_y = 0;
		int stripe_offset_blk_uv = 0;
		int stripe_offset_col_y = 0;
		int stripe_offset_col_uv = 0;
		int stripe_pad_left_y = scaler_luma->pad_left;
		int stripe_pad_left_uv = scaler_chroma->pad_left;
		int stripe_pad_right_y = scaler_luma->pad_right;
		int stripe_pad_right_uv = scaler_chroma->pad_right;
		int stripe_crop_left_y = scaler_luma->crop_left;
		int stripe_crop_left_uv = scaler_chroma->crop_left;
		int stripe_input_width_y = reso.input_width;
		int stripe_input_width_uv = 0;
		int stripe_output_width_y = output_width;
		int stripe_output_width_uv = 0;
		int chunk_floor_y = 0;
		int chunk_floor_uv = 0;
		int chunk_ceil_uv = 0;

		if (stripes > 1) {
			if (s > 0) {
				/* Calculate stripe offsets */
				stripe_offset_out_y = output_width * s /
				    stripes;
				stripe_offset_out_y =
				    rounddown(stripe_offset_out_y,
					      ISP_VEC_NELEMS);
				stripe_offset_out_uv =
				    stripe_offset_out_y / LUMA_TO_CHROMA_RATIO;
				stripe_offset_inp_y =
				    ipu3_css_osys_calc_stripe_offset
				    (stripe_offset_out_y, OSYS_FIR_PHASES,
				     scaler_luma->phase_init,
				     scaler_luma->phase_step,
				     scaler_luma->pad_left);
				stripe_offset_inp_uv =
				    ipu3_css_osys_calc_stripe_offset
				    (stripe_offset_out_uv, OSYS_FIR_PHASES,
				     scaler_chroma->phase_init,
				     scaler_chroma->phase_step,
				     scaler_chroma->pad_left);

				/* Calculate stripe phase init */
				stripe_phase_init_y =
				    ipu3_css_osys_calc_stripe_phase_init
				    (stripe_offset_out_y, OSYS_FIR_PHASES,
				     scaler_luma->phase_init,
				     scaler_luma->phase_step,
				     scaler_luma->pad_left);
				stripe_phase_init_uv =
				    ipu3_css_osys_calc_stripe_phase_init
				    (stripe_offset_out_uv, OSYS_FIR_PHASES,
				     scaler_chroma->phase_init,
				     scaler_chroma->phase_step,
				     scaler_chroma->pad_left);

				/* Chunk boundary corner case - luma and chroma
				 * start from different input chunks.
				 */
				chunk_floor_y = rounddown(stripe_offset_inp_y,
							  reso.chunk_width);
				chunk_floor_uv =
					rounddown(stripe_offset_inp_uv,
					reso.chunk_width /
					LUMA_TO_CHROMA_RATIO);

				if (chunk_floor_y != chunk_floor_uv *
				    LUMA_TO_CHROMA_RATIO) {
					/* Match starting luma/chroma chunks.
					 * Decrease offset for UV and add output
					 * cropping.
					 */
					stripe_offset_inp_uv -= 1;
					stripe_crop_left_uv += 1;
					stripe_phase_init_uv -=
					    scaler_luma->phase_step;
					if (stripe_phase_init_uv < 0)
						stripe_phase_init_uv =
						    stripe_phase_init_uv +
						    OSYS_FIR_PHASES;
				}
				/* FW workaround for a HW bug: if the first
				 * chroma pixel is generated exactly at the end
				 * of chunck scaler HW may not output the pixel
				 * for downscale factors smaller than 1.5
				 * (timing issue).
				 */
				chunk_ceil_uv = roundup(stripe_offset_inp_uv,
							reso.chunk_width /
							LUMA_TO_CHROMA_RATIO);

				if (stripe_offset_inp_uv ==
				    chunk_ceil_uv - OSYS_TAPS_UV) {
					/* Decrease input offset and add
					 * output cropping
					 */
					stripe_offset_inp_uv -= 1;
					stripe_phase_init_uv -=
					    scaler_luma->phase_step;
					if (stripe_phase_init_uv < 0) {
						stripe_phase_init_uv +=
						    OSYS_FIR_PHASES;
						stripe_crop_left_uv += 1;
					}
				}

				/* Calculate block and column offsets for the
				 * input stripe
				 */
				stripe_offset_blk_y =
				    rounddown(stripe_offset_inp_y,
					      INPUT_BLOCK_WIDTH);
				stripe_offset_blk_uv =
				    rounddown(stripe_offset_inp_uv,
					      INPUT_BLOCK_WIDTH /
					      LUMA_TO_CHROMA_RATIO);
				stripe_offset_col_y =
				    stripe_offset_inp_y - stripe_offset_blk_y;
				stripe_offset_col_uv =
				    stripe_offset_inp_uv - stripe_offset_blk_uv;

				/* Left padding is only for the first stripe */
				stripe_pad_left_y = 0;
				stripe_pad_left_uv = 0;
			}

			/* Right padding is only for the last stripe */
			if (s < stripes - 1) {
				int next_offset;

				stripe_pad_right_y = 0;
				stripe_pad_right_uv = 0;

				next_offset = output_width * (s + 1) / stripes;
				next_offset = rounddown(next_offset, 64);
				stripe_output_width_y = next_offset -
				    stripe_offset_out_y;
			} else {
				stripe_output_width_y = output_width -
				    stripe_offset_out_y;
			}

			/* Calculate target output stripe width */
			stripe_output_width_uv = stripe_output_width_y /
			    LUMA_TO_CHROMA_RATIO;
			/* Calculate input stripe width */
			stripe_input_width_y =
			    ipu3_css_osys_calc_inp_stripe_width
			    (stripe_output_width_y, OSYS_FIR_PHASES,
			     stripe_phase_init_y, scaler_luma->phase_step,
			     OSYS_TAPS_Y, stripe_pad_left_y,
			     stripe_pad_right_y) + stripe_offset_col_y;

			stripe_input_width_uv =
			    ipu3_css_osys_calc_inp_stripe_width
			    (stripe_output_width_uv, OSYS_FIR_PHASES,
			     stripe_phase_init_uv, scaler_chroma->phase_step,
			     OSYS_TAPS_UV, stripe_pad_left_uv,
			     stripe_pad_right_uv) + stripe_offset_col_uv;

			stripe_input_width_uv =
			    max(DIV_ROUND_UP(stripe_input_width_y,
					     LUMA_TO_CHROMA_RATIO),
				stripe_input_width_uv);

			stripe_input_width_y = stripe_input_width_uv *
			    LUMA_TO_CHROMA_RATIO;

			if (s >= stripes - 1) {
				stripe_input_width_y = reso.input_width -
				    stripe_offset_blk_y;
				/* The scaler requires that the last stripe
				 * spans at least two input blocks.
				 */
			}

			/* Spec: input stripe width must be a multiple of 8.
			 * Increase the input width and recalculate the output
			 * width. This may produce an extra column of junk
			 * blocks which will be overwritten by the
			 * next stripe.
			 */
			stripe_input_width_y = ALIGN(stripe_input_width_y, 8);
			stripe_output_width_y =
			    ipu3_css_osys_out_stripe_width(stripe_input_width_y,
							   OSYS_FIR_PHASES,
							   stripe_phase_init_y,
							   scaler_luma->
							   phase_step,
							   OSYS_TAPS_Y,
							   stripe_pad_left_y,
							   stripe_pad_right_y,
							   stripe_offset_col_y);

			stripe_output_width_y = rounddown(stripe_output_width_y,
							  LUMA_TO_CHROMA_RATIO);
		}
		/* Following section executes and process parameters
		 * for both cases - Striping or No Striping.
		 */
		{
			unsigned int i;
			int pin_scale = 0;
			/*Input resolution */

			stripe_params[s].input_width = stripe_input_width_y;
			stripe_params[s].input_height = reso.input_height;

			for (i = 0; i < IPU3_UAPI_OSYS_PINS; i++) {
				if (frame_params[i].scaled) {
					/* Output stripe resolution and offset
					 * as produced by the scaler; actual
					 * output resolution may be slightly
					 * smaller.
					 */
					stripe_params[s].output_width[i] =
					    stripe_output_width_y;
					stripe_params[s].output_height[i] =
					    reso.pin_height[i];
					stripe_params[s].output_offset[i] =
					    stripe_offset_out_y;

					pin_scale += frame_params[i].scaled;
				} else {
					/* Unscaled pin */
					stripe_params[s].output_width[i] =
					    stripe_params[s].input_width;
					stripe_params[s].output_height[i] =
					    stripe_params[s].input_height;
					stripe_params[s].output_offset[i] =
					    stripe_offset_blk_y;
				}
			}

			/* If no pin use scale, we use BYPASS mode */
			if (pin_scale == 0)
				stripe_params[s].processing_mode =
				    IMGU_ABI_OSYS_PROCMODE_BYPASS;
			else
				stripe_params[s].processing_mode =
				    IMGU_ABI_OSYS_PROCMODE_DOWNSCALE;

			stripe_params[s].phase_step = scaler_luma->phase_step;
			stripe_params[s].exp_shift = scaler_luma->exp_shift;
			stripe_params[s].phase_init_left_y =
			    stripe_phase_init_y;
			stripe_params[s].phase_init_left_uv =
			    stripe_phase_init_uv;
			stripe_params[s].phase_init_top_y =
			    scaler_luma->phase_init;
			stripe_params[s].phase_init_top_uv =
			    scaler_chroma->phase_init;
			stripe_params[s].pad_left_y = stripe_pad_left_y;
			stripe_params[s].pad_left_uv = stripe_pad_left_uv;
			stripe_params[s].pad_right_y = stripe_pad_right_y;
			stripe_params[s].pad_right_uv = stripe_pad_right_uv;
			stripe_params[s].pad_top_y = scaler_luma->pad_left;
			stripe_params[s].pad_top_uv = scaler_chroma->pad_left;
			stripe_params[s].pad_bottom_y = scaler_luma->pad_right;
			stripe_params[s].pad_bottom_uv =
			    scaler_chroma->pad_right;
			stripe_params[s].crop_left_y = stripe_crop_left_y;
			stripe_params[s].crop_top_y = scaler_luma->crop_top;
			stripe_params[s].crop_left_uv = stripe_crop_left_uv;
			stripe_params[s].crop_top_uv = scaler_chroma->crop_top;
			stripe_params[s].start_column_y = stripe_offset_col_y;
			stripe_params[s].start_column_uv = stripe_offset_col_uv;
			stripe_params[s].chunk_width = reso.chunk_width;
			stripe_params[s].chunk_height = reso.chunk_height;
			stripe_params[s].block_width = reso.block_width;
			stripe_params[s].block_height = reso.block_height;
		}
	}

	/**** osys parameters ****/

	for (s = 0; s < stripes; s++) {
		struct ipu3_uapi_osys_scaler_params *scaler =
		    &osys->scaler[s].param;
		int fifo_addr_fmt = FIFO_ADDR_SCALER_TO_FMT;
		int fifo_addr_ack = FIFO_ADDR_SCALER_TO_SP;

		/* SCALER: CONFIGURATION */
		/* OUTPUT 0 / PIN 0 is only Scaler output */
		/* Input buffers */
		scaler->inp_buf_y_st_addr = VMEM1_inp_buf_addr;	/* = 0 */

		/* = (OSYS_BLOCK_WIDTH / VMEM1_elems_per_vec) =
		 * (2 * ISP_VEC_NELEMS) / (HIVE_OF_SYS_OF_SYSTEM_NWAYS)
		 * = 2 * 64 / 32 = 4
		 */
		scaler->inp_buf_y_line_stride = VMEM1_y_stride;
		/* = (VMEM1_v_offset + VMEM1_uv_size) =
		 * (VMEM1_u_offset + VMEM1_uv_size) +
		 * (VMEM1_y_size / 4) = (VMEM1_y_size) + (VMEM1_y_size / 4) +
		 * (OSYS_BLOCK_HEIGHT * VMEM1_y_stride)/4 =
		 * (OSYS_BLOCK_HEIGHT * VMEM1_y_stride)
		 */
		scaler->inp_buf_y_buffer_stride = VMEM1_buf_size;
		scaler->inp_buf_u_st_addr = VMEM1_inp_buf_addr + VMEM1_u_offset;
		scaler->inp_buf_v_st_addr = VMEM1_inp_buf_addr + VMEM1_v_offset;
		scaler->inp_buf_uv_line_stride = VMEM1_uv_stride;
		scaler->inp_buf_uv_buffer_stride = VMEM1_buf_size;
		scaler->inp_buf_chunk_width = stripe_params[s].chunk_width;
		scaler->inp_buf_nr_buffers = OSYS_NUM_INPUT_BUFFERS;

		/* Output buffers */
		scaler->out_buf_y_st_addr = VMEM1_int_buf_addr;
		scaler->out_buf_y_line_stride = stripe_params[s].block_width /
		    VMEM1_elems_per_vec;
		scaler->out_buf_y_buffer_stride = VMEM1_buf_size;
		scaler->out_buf_u_st_addr = VMEM1_int_buf_addr + VMEM1_u_offset;
		scaler->out_buf_v_st_addr = VMEM1_int_buf_addr + VMEM1_v_offset;
		scaler->out_buf_uv_line_stride = stripe_params[s].block_width /
		    VMEM1_elems_per_vec / 2;
		scaler->out_buf_uv_buffer_stride = VMEM1_buf_size;
		scaler->out_buf_nr_buffers = OSYS_NUM_INTERM_BUFFERS;

		/* Intermediate buffers */
		scaler->int_buf_y_st_addr = VMEM2_buf_y_addr;
		scaler->int_buf_y_line_stride = VMEM2_buf_y_stride;
		scaler->int_buf_u_st_addr = VMEM2_buf_u_addr;
		scaler->int_buf_v_st_addr = VMEM2_buf_v_addr;
		scaler->int_buf_uv_line_stride = VMEM2_buf_uv_stride;
		scaler->int_buf_height = VMEM2_lines_per_block;
		scaler->int_buf_chunk_width = stripe_params[s].chunk_height;
		scaler->int_buf_chunk_height = stripe_params[s].block_width;

		/* Context buffers */
		scaler->ctx_buf_hor_y_st_addr = VMEM3_hor_y_addr;
		scaler->ctx_buf_hor_u_st_addr = VMEM3_hor_u_addr;
		scaler->ctx_buf_hor_v_st_addr = VMEM3_hor_v_addr;
		scaler->ctx_buf_ver_y_st_addr = VMEM3_ver_y_addr;
		scaler->ctx_buf_ver_u_st_addr = VMEM3_ver_u_addr;
		scaler->ctx_buf_ver_v_st_addr = VMEM3_ver_v_addr;

		/* Addresses for release-input and process-output tokens */
		scaler->release_inp_buf_addr = fifo_addr_ack;
		scaler->release_inp_buf_en = 1;
		scaler->release_out_buf_en = 1;
		scaler->process_out_buf_addr = fifo_addr_fmt;

		/* Settings dimensions, padding, cropping */
		scaler->input_image_y_width = stripe_params[s].input_width;
		scaler->input_image_y_height = stripe_params[s].input_height;
		scaler->input_image_y_start_column =
		    stripe_params[s].start_column_y;
		scaler->input_image_uv_start_column =
		    stripe_params[s].start_column_uv;
		scaler->input_image_y_left_pad = stripe_params[s].pad_left_y;
		scaler->input_image_uv_left_pad = stripe_params[s].pad_left_uv;
		scaler->input_image_y_right_pad = stripe_params[s].pad_right_y;
		scaler->input_image_uv_right_pad =
		    stripe_params[s].pad_right_uv;
		scaler->input_image_y_top_pad = stripe_params[s].pad_top_y;
		scaler->input_image_uv_top_pad = stripe_params[s].pad_top_uv;
		scaler->input_image_y_bottom_pad =
		    stripe_params[s].pad_bottom_y;
		scaler->input_image_uv_bottom_pad =
		    stripe_params[s].pad_bottom_uv;
		scaler->processing_mode = stripe_params[s].processing_mode;
		scaler->scaling_ratio = stripe_params[s].phase_step;
		scaler->y_left_phase_init = stripe_params[s].phase_init_left_y;
		scaler->uv_left_phase_init =
		    stripe_params[s].phase_init_left_uv;
		scaler->y_top_phase_init = stripe_params[s].phase_init_top_y;
		scaler->uv_top_phase_init = stripe_params[s].phase_init_top_uv;
		scaler->coeffs_exp_shift = stripe_params[s].exp_shift;
		scaler->out_y_left_crop = stripe_params[s].crop_left_y;
		scaler->out_uv_left_crop = stripe_params[s].crop_left_uv;
		scaler->out_y_top_crop = stripe_params[s].crop_top_y;
		scaler->out_uv_top_crop = stripe_params[s].crop_top_uv;

		for (pin = 0; pin < IPU3_UAPI_OSYS_PINS; pin++) {
			int in_fifo_addr;
			int out_fifo_addr;
			int block_width_vecs;
			int input_width_s;
			int input_width_vecs;
			int input_buf_y_st_addr;
			int input_buf_u_st_addr;
			int input_buf_v_st_addr;
			int input_buf_y_line_stride;
			int input_buf_uv_line_stride;
			int output_buf_y_line_stride;
			int output_buf_uv_line_stride;
			int output_buf_nr_y_lines;
			int block_height;
			int block_width;

			/* FRAME PARAMETERS */
			osys->frame[pin].param.enable =
			    frame_params[pin].enable;
			osys->frame[pin].param.format =
			    frame_params[pin].format;
			osys->frame[pin].param.mirror =
			    frame_params[pin].mirror;
			osys->frame[pin].param.flip = frame_params[pin].flip;
			osys->frame[pin].param.tiling =
			    frame_params[pin].tiling;
			osys->frame[pin].param.width = frame_params[pin].width;
			osys->frame[pin].param.height =
			    frame_params[pin].height;
			osys->frame[pin].param.stride =
			    frame_params[pin].stride;
			osys->frame[pin].param.scaled =
			    frame_params[pin].scaled;

			/* STRIPING PARAMETERS */
			osys->stripe[s].crop_top[pin] =
			    frame_params[pin].crop_top;
			osys->stripe[s].input_width =
			    stripe_params[s].input_width;
			osys->stripe[s].input_height =
			    stripe_params[s].input_height;
			osys->stripe[s].block_height =
			    stripe_params[s].block_height;
			osys->stripe[s].block_width =
			    stripe_params[s].block_width;
			osys->stripe[s].output_width[pin] =
			    stripe_params[s].output_width[pin];
			osys->stripe[s].output_height[pin] =
			    stripe_params[s].output_height[pin];

			if (s == 0) {
				/* Only first strip should do left cropping */
				osys->stripe[s].crop_left[pin] =
				    frame_params[pin].crop_left;
				osys->stripe[s].output_offset[pin] =
				    stripe_params[s].output_offset[pin];
			} else {
				/* stripe offset for other strips should be
				 * adjusted according to the cropping done
				 * at the first strip
				 */
				osys->stripe[s].crop_left[pin] = 0;
				osys->stripe[s].output_offset[pin] =
				    (stripe_params[s].output_offset[pin] -
				     osys->stripe[0].crop_left[pin]);
			}

			if (!frame_params[pin].enable)
				continue;

			/* FORMATTER: CONFIGURATION */

			/* Get the dimensions of the input blocks of the
			 * formatter, which is the same as the output
			 * blocks of the scaler.
			 */
			if (frame_params[pin].scaled) {
				block_height =
				    stripe_params[s].block_height;
				block_width =
				    stripe_params[s].block_width;
			} else {
				block_height = OSYS_BLOCK_HEIGHT;
				block_width = OSYS_BLOCK_WIDTH;
			}
			block_width_vecs =
			    block_width / VMEM1_elems_per_vec;
			/* The input/output line stride depends on the
			 * block size.
			 */
			input_buf_y_line_stride = block_width_vecs;
			input_buf_uv_line_stride = block_width_vecs / 2;
			output_buf_y_line_stride = block_width_vecs;
			output_buf_uv_line_stride =
			    block_width_vecs / 2;
			output_buf_nr_y_lines = block_height;
			if (frame_params[pin].format ==
			    IPU3_UAPI_OSYS_FORMAT_NV12
			    || frame_params[pin].format ==
			    IPU3_UAPI_OSYS_FORMAT_NV21)
				output_buf_uv_line_stride =
				    output_buf_y_line_stride;
			/* Tiled outputs use a different output buffer
			 *  configuration. The input (= scaler output) block
			 * width translates to a tile height, and the block
			 * height to the tile width. The default block size of
			 * 128x32 maps exactly onto a 4kB tile (512x8) for Y.
			 * For UV, the tile width is always half.
			 */
			if (frame_params[pin].tiling) {
				output_buf_nr_y_lines = 8;
				output_buf_y_line_stride =
				    512 / VMEM1_elems_per_vec;
				output_buf_uv_line_stride =
				    256 / VMEM1_elems_per_vec;
			}

			/* Store the output buffer line stride. Will be
			 * used to compute buffer offsets in boundary
			 * conditions when output blocks are partially
			 * outside the image.
			 */
			osys->stripe[s].buf_stride[pin] =
			    output_buf_y_line_stride *
			    HIVE_OF_SYS_OF_SYSTEM_NWAYS;
			if (frame_params[pin].scaled) {
				/* the input buffs are the intermediate
				 * buffers (scalers' output)
				 */
				input_buf_y_st_addr =
				    VMEM1_int_buf_addr;
				input_buf_u_st_addr =
				    VMEM1_int_buf_addr + VMEM1_u_offset;
				input_buf_v_st_addr =
				    VMEM1_int_buf_addr + VMEM1_v_offset;
			} else {
				/* the input bufferss are the buffers
				 * filled by the SP
				 */
				input_buf_y_st_addr =
				    VMEM1_inp_buf_addr;
				input_buf_u_st_addr =
				    VMEM1_inp_buf_addr + VMEM1_u_offset;
				input_buf_v_st_addr =
				    VMEM1_inp_buf_addr + VMEM1_v_offset;
			}

			/* The formatter input width must be rounded to
			 * the block width. Otherwise the formatter will
			 * not recognize the end of the line, resulting
			 * in incorrect tiling (system may hang!) and
			 * possibly other problems.
			 */
			input_width_s =
			    roundup(stripe_params[s].output_width[pin],
				    block_width);
			input_width_vecs =
			    input_width_s / VMEM1_elems_per_vec;
			out_fifo_addr = FIFO_ADDR_FMT_TO_SP;
			/* Process-output tokens must be sent to the SP.
			 * When scaling, the release-input tokens can be
			 * sent directly to the scaler, otherwise the
			 * formatter should send them to the SP.
			 */
			if (frame_params[pin].scaled)
				in_fifo_addr = FIFO_ADDR_FMT_TO_SCALER;
			else
				in_fifo_addr = FIFO_ADDR_FMT_TO_SP;

			/* FORMATTER */
			param = &osys->formatter[s][pin].param;

			param->format = frame_params[pin].format;
			param->flip = frame_params[pin].flip;
			param->mirror = frame_params[pin].mirror;
			param->tiling = frame_params[pin].tiling;
			param->reduce_range =
				frame_params[pin].reduce_range;
			param->alpha_blending = 0;
			param->release_inp_addr = in_fifo_addr;
			param->release_inp_en = 1;
			param->process_out_buf_addr = out_fifo_addr;
			param->image_width_vecs = input_width_vecs;
			param->image_height_lines =
				stripe_params[s].output_height[pin];
			param->inp_buff_y_st_addr = input_buf_y_st_addr;
			param->inp_buff_y_line_stride =
				input_buf_y_line_stride;
			param->inp_buff_y_buffer_stride =
				VMEM1_buf_size;
			param->int_buff_u_st_addr = input_buf_u_st_addr;
			param->int_buff_v_st_addr = input_buf_v_st_addr;
			param->inp_buff_uv_line_stride =
				input_buf_uv_line_stride;
			param->inp_buff_uv_buffer_stride = VMEM1_buf_size;
			param->out_buff_level = 0;
			param->out_buff_nr_y_lines =
				output_buf_nr_y_lines;
			param->out_buff_u_st_offset = VMEM1_u_offset;
			param->out_buff_v_st_offset = VMEM1_v_offset;
			param->out_buff_y_line_stride =
				output_buf_y_line_stride;
			param->out_buff_uv_line_stride =
				output_buf_uv_line_stride;
			param->hist_buff_st_addr = VMEM1_hst_buf_addr;
			param->hist_buff_line_stride = VMEM1_hst_buf_stride;
			param->hist_buff_nr_lines = VMEM1_hst_buf_nlines;
		}
	}
	block_stripes[0].offset = 0;
	if (stripes <= 1) {
		block_stripes[0].width = stripe_params[0].input_width;
	} else {
		struct imgu_fw_info *bi =
				&css->fwp->binary_header[css->current_binary];
		unsigned int sp_block_width =
				bi->info.isp.sp.block.block_width *
					IPU3_UAPI_ISP_VEC_ELEMS;

		block_stripes[0].width =
			roundup(stripe_params[0].input_width, sp_block_width);
		block_stripes[1].offset =
			rounddown(css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width
			- stripe_params[1].input_width, sp_block_width);
		block_stripes[1].width =
			roundup(css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width
			- block_stripes[1].offset, sp_block_width);
	}
	block_stripes[0].height =
	block_stripes[1].height =
			css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;

	return 0;
}

/*
 * This function creates a "TO-DO list" (operations) for the sp code.
 *
 * There are 2 types of operations:
 * 1. Transfer: Issue DMA transfer request for copying grid cells from DDR to
 *    accelerator space (NOTE that this space is limited) associated data:
 *    DDR address + accelerator's config set index(acc's address).
 *
 * 2. Issue "Process Lines Command" to shd accelerator
 *    associated data: #lines + which config set to use (actually, accelerator
 *    will use x AND (x+1)%num_of_sets - NOTE that this implies the restriction
 *    of not touching config sets x & (x+1)%num_of_sets when process_lines(x)
 *    is active).
 *
 * Basically there are 2 types of operations "chunks":
 * 1. "initial chunk": Initially, we do as much transfers as we can (and need)
 *    [0 - max sets(3) ] followed by 1 or 2 "process lines" operations.
 *
 * 2. "regular chunk" - 1 transfer followed by 1 process line operation.
 *    (in some cases we might need additional transfer ate the last chunk).
 *
 * for some case:
 * --> init
 *	tr (0)
 *	tr (1)
 *	tr (2)
 *	pl (0)
 *	pl (1)
 * --> ack (0)
 *	tr (3)
 *	pl (2)
 * --> ack (1)
 *	pl (3)
 * --> ack (2)
 *	do nothing
 * --> ack (3)
 *	do nothing
 */
static int ipu3_css_shd_ops_calc(
			struct ipu3_uapi_shd_intra_frame_operations_data *ops,
			const struct ipu3_uapi_shd_grid_config *grid,
			unsigned int image_height)
{
	unsigned int block_height = 1 << grid->block_height_log2;
	unsigned int grid_height_per_slice = grid->grid_height_per_slice;
	unsigned int set_height = grid_height_per_slice * block_height;

	/* We currently support only abs(y_start) > grid_height_per_slice */
	unsigned int positive_y_start = (unsigned int)-grid->y_start;
	unsigned int first_process_lines =
	    set_height - (positive_y_start % set_height);
	unsigned int last_set_height;
	unsigned int num_of_sets;

	struct ipu3_uapi_acc_operation *p_op;
	struct ipu3_uapi_acc_process_lines_cmd_data *p_pl;
	struct ipu3_uapi_shd_transfer_luts_set_data *p_tr;

	unsigned int op_idx;
	unsigned int pl_idx;
	unsigned int tr_idx;
	unsigned char tr_set_num;
	unsigned char pl_cfg_set;

	/*
	 * When the number of lines for the last process lines command
	 * is equal to a set height, we need another line of grid cell -
	 * additional transfer is required.
	 */
	unsigned char last_tr = 0;

	/* Add "process lines" command to the list of operations */
	bool add_pl;
	/* Add DMA xfer (config set) command to the list of ops */
	bool add_tr;

	/*
	 * Available partial grid (the part that fits into #IMGU_SHD_SETS sets)
	 * doesn't cover whole frame - need to process in chunks
	 */
	if (image_height > first_process_lines) {
		last_set_height =
		    (image_height - first_process_lines) % set_height;
		num_of_sets = last_set_height > 0 ?
		    (image_height - first_process_lines) / set_height + 2 :
		    (image_height - first_process_lines) / set_height + 1;
		last_tr = (set_height - last_set_height <= block_height
			   || last_set_height == 0) ? 1 : 0;
	} else { /* partial grid covers whole frame */
		last_set_height = 0;
		num_of_sets = 1;
		first_process_lines = image_height;
		last_tr = set_height - image_height <= block_height ? 1 : 0;
	}

	/* Init operations lists and counters */
	p_op = ops->operation_list;
	op_idx = 0;
	p_pl = ops->process_lines_data;
	pl_idx = 0;
	p_tr = ops->transfer_data;
	tr_idx = 0;

	memset(ops, 0, sizeof(*ops));

	/* Cyclic counters that holds config set number [0,IMGU_SHD_SETS) */
	tr_set_num = 0;
	pl_cfg_set = 0;

	/*
	 * Always start with a transfer - process lines command must be
	 * initiated only after appropriate config sets are in place
	 * (2 configuration sets per process line command, exept for last one).
	 */
	add_pl = false;
	add_tr = true;

	while (add_pl || add_tr) {
		/* Transfer ops */
		if (add_tr) {
			if (op_idx >= IPU3_UAPI_SHD_MAX_OPERATIONS ||
			    tr_idx >= IPU3_UAPI_SHD_MAX_TRANSFERS)
				return -EINVAL;
			p_op[op_idx].op_type =
			    IMGU_ABI_ACC_OPTYPE_TRANSFER_DATA;
			p_op[op_idx].op_indicator = IMGU_ABI_ACC_OP_IDLE;
			op_idx++;
			p_tr[tr_idx].set_number = tr_set_num;
			tr_idx++;
			tr_set_num = (tr_set_num + 1) % IMGU_SHD_SETS;
		}

		/* Process-lines ops */
		if (add_pl) {
			if (op_idx >= IPU3_UAPI_SHD_MAX_OPERATIONS ||
			    pl_idx >= IPU3_UAPI_SHD_MAX_PROCESS_LINES)
				return -EINVAL;
			p_op[op_idx].op_type =
			    IMGU_ABI_ACC_OPTYPE_PROCESS_LINES;

			/*
			 * In case we have 2 process lines commands -
			 * don't stop after the first one
			 */
			if (pl_idx == 0 && num_of_sets != 1)
				p_op[op_idx].op_indicator =
				    IMGU_ABI_ACC_OP_IDLE;
			/*
			 * Initiate last process lines command -
			 * end of operation list.
			 */
			else if (pl_idx == num_of_sets - 1)
				p_op[op_idx].op_indicator =
				    IMGU_ABI_ACC_OP_END_OF_OPS;
			/*
			 * Intermediate process line command - end of operation
			 * "chunk" (meaning few "transfers" followed by few
			 * "process lines" commands).
			 */
			else
				p_op[op_idx].op_indicator =
				    IMGU_ABI_ACC_OP_END_OF_ACK;

			op_idx++;

			/* first process line operation */
			if (pl_idx == 0)
				p_pl[pl_idx].lines = first_process_lines;
			/* Last process line operation */
			else if (pl_idx == num_of_sets - 1 &&
				 last_set_height > 0)
				p_pl[pl_idx].lines = last_set_height;
			else	/* "regular" process lines operation */
				p_pl[pl_idx].lines = set_height;

			p_pl[pl_idx].cfg_set = pl_cfg_set;
			pl_idx++;
			pl_cfg_set = (pl_cfg_set + 1) % IMGU_SHD_SETS;
		}

		/*
		 * Initially, we always transfer
		 * min(IMGU_SHD_SETS, num_of_sets) - after that we fill in the
		 * corresponding process lines commands.
		 */
		if (tr_idx == IMGU_SHD_SETS ||
			tr_idx == num_of_sets + last_tr) {
			add_tr = false;
			add_pl = true;
		}

		/*
		 * We have finished the "initial" operations chunk -
		 * be ready to get more chunks.
		 */
		if (pl_idx == 2) {
			add_tr = true;
			add_pl = true;
		}

		/* Stop conditions for each operation type */
		if (tr_idx == num_of_sets + last_tr)
			add_tr = false;
		if (pl_idx == num_of_sets)
			add_pl = false;
	}

	return 0;
}

/* for n sets of meta-data, the flow is:
 * --> init
 *  process-lines  (0)
 *  process-lines  (1)	 eoc
 *  --> ack (0)
 *  read-meta-data (0)
 *  process-lines  (2)	 eoc
 *  --> ack (1)
 *  read-meta-data (1)
 *  process-lines  (3)	 eoc
 *  ...
 *
 *  --> ack (n-3)
 *  read-meta-data (n-3)
 *  process-lines  (n-1) eoc
 *  --> ack (n-2)
 *  read-meta-data (n-2) eoc
 *  --> ack (n-1)
 *  read-meta-data (n-1) eof
 *
 * for 2 sets we get:
 * --> init
 * pl (0)
 * pl (1) eoc
 * --> ack (0)
 * pl (2) - rest of image, if applicable)
 * rmd (0) eoc
 * --> ack (1)
 * rmd (1) eof
 * --> (ack (2))
 * do nothing
 *
 * for only one set:
 *
 * --> init
 * pl(0)   eoc
 * --> ack (0)
 * rmd (0) eof
 *
 * grid smaller than image case
 * for example 128x128 grid (block size 8x8, 16x16 num of blocks)
 * start at (0,0)
 * 1st set holds 160 cells - 10 blocks vertical, 16 horizontal
 * => 1st process lines = 80
 * we're left with 128-80=48 lines (6 blocks vertical)
 * => 2nd process lines = 48
 * last process lines to cover the image - image_height - 128
 *
 * --> init
 * pl (0) first
 * pl (1) last-in-grid
 * --> ack (0)
 * rmd (0)
 * pl (2) after-grid
 * --> ack (1)
 * rmd (1) eof
 * --> ack (2)
 * do nothing
 */
static int ipu3_css_af_ops_calc(struct ipu3_css *css,
				struct ipu3_uapi_af_config *af_config)
{
	const unsigned char grid_height_per_slice =
	    af_config->stripes[0].grid_cfg.height_per_slice;
	struct ipu3_uapi_af_intra_frame_operations_data *to =
	    &af_config->operations_data;
	unsigned int image_height = css->rect[IPU3_CSS_RECT_BDS].height;
	unsigned short block_height =
	    1 << af_config->config.grid_cfg.block_height_log2;
	unsigned short grid_height = af_config->config.grid_cfg.height;
	unsigned short y_start = af_config->config.grid_cfg.y_start
	    & IPU3_UAPI_GRID_START_MASK;
	unsigned short grid_last_line = y_start + grid_height * block_height;
	unsigned short num_of_sets;
	unsigned short num_of_process_lines;
	unsigned short first_process_lines;
	unsigned short last_process_lines_in_grid;
	unsigned int process_lines_after_grid;
	unsigned short process_lines;
	unsigned short op_idx;
	unsigned short pl_idx;
	unsigned short tr_idx;
	struct ipu3_uapi_acc_operation *p_op;
	struct ipu3_uapi_acc_process_lines_cmd_data *p_pl;
	struct imgu_fw_info *bi = &css->fwp->binary_header[css->current_binary];

	if (grid_height_per_slice == 0)
		return -EINVAL;

	num_of_sets = grid_height / grid_height_per_slice;
	if (num_of_sets * grid_height_per_slice < grid_height)
		num_of_sets++;

	if (bi->info.isp.sp.enable.af && grid_last_line > image_height)
		return -EINVAL;

	process_lines = grid_height_per_slice * block_height;

	/* account for two line delay inside the FF */
	first_process_lines = process_lines + y_start + 2;
	last_process_lines_in_grid = (grid_last_line - first_process_lines) -
	    ((num_of_sets - 2) * process_lines) + 4;
	process_lines_after_grid = image_height - grid_last_line - 4;

	num_of_process_lines = num_of_sets;
	if (process_lines_after_grid > 0)
		num_of_process_lines++;

	p_op = to->ops;
	op_idx = 0;
	p_pl = to->process_lines_data;
	pl_idx = 0;
	tr_idx = 0;

	while (tr_idx < num_of_sets || pl_idx < num_of_process_lines) {
		/* read-meta-data */
		if (pl_idx >= 2 || (num_of_sets == 1 && pl_idx == 1)) {
			if (op_idx >= IPU3_UAPI_AF_MAX_OPERATIONS ||
			    tr_idx >= IPU3_UAPI_AF_MAX_TRANSFERS)
				return -EINVAL;

			p_op[op_idx].op_type =
			    IMGU_ABI_ACC_OPTYPE_TRANSFER_DATA;

			if (tr_idx == num_of_sets - 1)
				/* the last operation is always a tr */
				p_op[op_idx].op_indicator =
				    IMGU_ABI_ACC_OP_END_OF_OPS;
			else if (tr_idx == num_of_sets - 2)
				if (process_lines_after_grid == 0)
					/* no additional pl op left -
					 * this op is left as lats of cycle
					 */
					p_op[op_idx].op_indicator =
					    IMGU_ABI_ACC_OP_END_OF_ACK;
				else
					/* we still have to process-lines after
					 * the grid so we have to have one more
					 * pl op
					 */
					p_op[op_idx].op_indicator =
					    IMGU_ABI_ACC_OP_IDLE;
			else
				/* default - usually there's a pl after a tr */
				p_op[op_idx].op_indicator =
				    IMGU_ABI_ACC_OP_IDLE;

			op_idx++;
			tr_idx++;
		}

		/* process_lines */
		if (pl_idx < num_of_process_lines) {
			if (op_idx >= IPU3_UAPI_AF_MAX_OPERATIONS ||
			    pl_idx >= IPU3_UAPI_AF_MAX_PROCESS_LINES)
				return -EINVAL;

			p_op[op_idx].op_type =
			    IMGU_ABI_ACC_OPTYPE_PROCESS_LINES;
			if (pl_idx == 0)
				if (num_of_process_lines == 1)
					/* only one pl op */
					p_op[op_idx].op_indicator =
					    IMGU_ABI_ACC_OP_END_OF_ACK;
				else
					/* on init - do two pl ops */
					p_op[op_idx].op_indicator =
					    IMGU_ABI_ACC_OP_IDLE;
			else
				/* usually pl is the end of the ack cycle */
				p_op[op_idx].op_indicator =
				    IMGU_ABI_ACC_OP_END_OF_ACK;

			op_idx++;

			if (pl_idx == 0)
				/* first */
				p_pl[pl_idx].lines = first_process_lines;
			else if (pl_idx == num_of_sets - 1)
				/* last in grid */
				p_pl[pl_idx].lines = last_process_lines_in_grid;
			else if (pl_idx == num_of_process_lines - 1)
				/* after the grid */
				p_pl[pl_idx].lines = process_lines_after_grid;
			else
				/* inside the grid */
				p_pl[pl_idx].lines = process_lines;

			pl_idx++;

		} /* if (pl_idx<num_of_sets-2) */
	} /* while ( op_idx < 2*num_of_sets ) */

	return 0;
}

/*
 * for n sets of meta-data, the flow is:
 *
 * --> init
 *          process-lines  (0)
 *          process-lines  (1)   eoc
 * --> ack (0)
 *          read-meta-data (0)
 *          process-lines  (2)   eoc
 * --> ack (1)
 *          read-meta-data (1)
 *          process-lines  (3)   eoc
 * ...
 *
 * --> ack (n-3)
 *          read-meta-data (n-3)
 *          process-lines  (n-1) eoc
 * --> ack (n-2)
 *          read-meta-data (n-2) eoc
 * --> ack (n-1)
 *          read-meta-data (n-1) eof
 *
 * for 2 sets we get:
 *
 * --> init
 *          pl (0)
 *          pl (1) eoc
 * --> ack (0)
 *          (pl (2) - rest of image, if applicable)
 *          rmd (0) eoc
 * --> ack (1)
 *          rmd (1) eof
 * --> (ack (2))
 *          do nothing
 *
 * for only one set:
 *
 * --> init
 *          pl(0)   eoc
 * --> ack (0)
 *          rmd (0) eof
 *
 * grid smaller than image case
 * for example 128x128 grid (block size 8x8, 16x16 num of blocks)
 * start at (0,0)
 * 1st set holds 160 cells - 10 blocks vertical, 16 horizontal
 * => 1st process lines = 80
 * we're left with 128-80=48 lines (6 blocks vertical)
 * => 2nd process lines = 48
 * last process lines to cover the image - image_height - 128
 *
 * --> init
 *          pl (0) first
 *          pl (1) last-in-grid
 * --> ack (0)
 *          rmd (0)
 *          pl (2) after-grid
 * --> ack (1)
 *          rmd (1) eof
 * --> ack (2)
 *          do nothing
 */
static int ipu3_css_awb_fr_ops_calc(struct ipu3_css *css,
				    struct ipu3_uapi_awb_fr_config
				    *awb_fr_config)
{
	const unsigned char grid_height_per_slice =
	    awb_fr_config->stripes[0].grid_cfg.height_per_slice;
	struct ipu3_uapi_awb_fr_intra_frame_operations_data *to =
	    &awb_fr_config->operations_data;
	unsigned int image_height =
			css->rect[IPU3_CSS_RECT_BDS].height;
	unsigned short block_height =
	    1 << awb_fr_config->config.grid_cfg.block_height_log2;
	unsigned short grid_height = awb_fr_config->config.grid_cfg.height;
	unsigned short y_start =
	    awb_fr_config->config.grid_cfg.y_start & IPU3_UAPI_GRID_START_MASK;
	unsigned short grid_last_line = y_start + grid_height * block_height;
	unsigned short num_of_sets = 0;

	unsigned short process_lines;
	unsigned short first_process_lines;
	unsigned short last_process_lines_in_grid;
	unsigned int process_lines_after_grid;
	unsigned short num_of_process_lines;
	struct ipu3_uapi_acc_operation *p_op = to->ops;
	unsigned short op_idx;
	struct ipu3_uapi_acc_process_lines_cmd_data *p_pl;
	struct imgu_fw_info *bi = &css->fwp->binary_header[css->current_binary];
	unsigned short pl_idx;
	unsigned short tr_idx;

	if (grid_height_per_slice == 0)
		return -EINVAL;

	num_of_sets = grid_height / grid_height_per_slice;
	if (num_of_sets * grid_height_per_slice < grid_height)
		num_of_sets++;

	if (bi->info.isp.sp.enable.awb_fr_acc && grid_last_line > image_height)
		return -EINVAL;

	process_lines = grid_height_per_slice * block_height;

	/* account for two line delay inside the FF */
	first_process_lines = process_lines + y_start;

	last_process_lines_in_grid = (grid_last_line - first_process_lines) -
	    ((num_of_sets - 2) * process_lines);

	process_lines_after_grid = image_height - grid_last_line;

	num_of_process_lines = num_of_sets;
	if (process_lines_after_grid > 0)
		num_of_process_lines++;

	op_idx = 0;
	p_pl = to->process_lines_data;
	pl_idx = 0;
	tr_idx = 0;

	while (tr_idx < num_of_sets || pl_idx < num_of_process_lines) {
		/* read-meta-data */
		if (pl_idx >= 2 || (num_of_sets == 1 && pl_idx == 1)) {
			if (op_idx >= IPU3_UAPI_AWB_FR_MAX_OPERATIONS ||
			    tr_idx >= IPU3_UAPI_AWB_FR_MAX_TRANSFERS)
				return -EINVAL;

			p_op[op_idx].op_type =
			    IMGU_ABI_ACC_OPTYPE_TRANSFER_DATA;

			if (tr_idx == num_of_sets - 1)
				/* the last operation is always a tr */
				p_op[op_idx].op_indicator =
				    IMGU_ABI_ACC_OP_END_OF_OPS;
			else if (tr_idx == num_of_sets - 2)
				if (process_lines_after_grid == 0)
					/* no additional pl op left -
					 * this op is left as lats of cycle
					 */
					p_op[op_idx].op_indicator =
					    IMGU_ABI_ACC_OP_END_OF_ACK;
				else
					/* we still have to process-lines after
					 * the grid so have one more pl op
					 */
					p_op[op_idx].op_indicator =
					    IMGU_ABI_ACC_OP_IDLE;
			else
				/* default - usually there's a pl after a tr */
				p_op[op_idx].op_indicator =
				    IMGU_ABI_ACC_OP_IDLE;

			op_idx++;
			tr_idx++;
		}

		/* process_lines */
		if (pl_idx < num_of_process_lines) {
			if (op_idx >= IPU3_UAPI_AWB_FR_MAX_OPERATIONS ||
			    pl_idx >= IPU3_UAPI_AWB_FR_MAX_PROCESS_LINES)
				return -EINVAL;

			p_op[op_idx].op_type =
			    IMGU_ABI_ACC_OPTYPE_PROCESS_LINES;
			if (pl_idx == 0)
				if (num_of_process_lines == 1)
					/* only one pl op */
					p_op[op_idx].op_indicator =
					    IMGU_ABI_ACC_OP_END_OF_ACK;
				else
					/* on init - do two pl ops */
					p_op[op_idx].op_indicator =
					    IMGU_ABI_ACC_OP_IDLE;
			else
				/* usually pl is the end of the ack cycle */
				p_op[op_idx].op_indicator =
				    IMGU_ABI_ACC_OP_END_OF_ACK;

			op_idx++;

			if (pl_idx == 0)
				/* first */
				p_pl[pl_idx].lines = first_process_lines;
			else if (pl_idx == num_of_sets - 1)
				/* last in grid */
				p_pl[pl_idx].lines = last_process_lines_in_grid;
			else if (pl_idx == num_of_process_lines - 1)
				/* after the grid */
				p_pl[pl_idx].lines = process_lines_after_grid;
			else
				/* inside the grid */
				p_pl[pl_idx].lines = process_lines;

			pl_idx++;
		} /* if (pl_idx<num_of_sets-2) */
	} /* while ( op_idx < 2*num_of_sets ) */

	return 0;
}

/* for n sets of meta-data, the flow is:
 *
 * --> init
 * process-lines  (0)
 * process-lines  (1)   eoc
 * --> ack (0)
 * read-meta-data (0)
 * process-lines  (2)   eoc
 * --> ack (1)
 * read-meta-data (1)
 * process-lines  (3)   eoc
 * ...
 *
 * --> ack (n-3)
 * read-meta-data (n-3)
 * process-lines  (n-1) eoc
 * --> ack (n-2)
 * read-meta-data (n-2) eoc
 * --> ack (n-1)
 * read-meta-data (n-1) eof
 *
 * for 2 sets we get:
 * --> init
 * pl (0)
 * pl (1) eoc
 * --> ack (0)
 * (pl (2) - rest of image, if applicable)
 * rmd (0) eoc
 * --> ack (1)
 * rmd (1) eof
 * --> (ack (2))
 *  do nothing
 *
 * for only one set:
 *
 * --> init
 * pl(0)   eoc
 * --> ack (0)
 * rmd (0) eof
 *
 * grid smaller than image case
 * for example 128x128 grid (block size 8x8, 16x16 num of blocks)
 * start at (0,0)
 * 1st set holds 160 cells - 10 blocks vertical, 16 horizontal
 * => 1st process lines = 80
 * we're left with 128-80=48 lines (6 blocks vertical)
 * => 2nd process lines = 48
 * last process lines to cover the image - image_height - 128
 *
 * --> init
 * pl (0) first
 * pl (1) last-in-grid
 * --> ack (0)
 * rmd (0)
 * pl (2) after-grid
 * --> ack (1)
 * rmd (1) eof
 * --> ack (2)
 * do nothing
 */
static int ipu3_css_awb_ops_calc(struct ipu3_css *css,
				 struct ipu3_uapi_awb_config *awb_config)
{
	struct ipu3_uapi_awb_intra_frame_operations_data *to =
	    &awb_config->operations_data;
	const unsigned char grid_height_per_slice =
	    awb_config->stripes[0].grid.height_per_slice;
	unsigned int image_height = css->rect[IPU3_CSS_RECT_BDS].height;
	unsigned short block_height =
	    1 << awb_config->config.grid.block_height_log2;
	unsigned short grid_height = awb_config->config.grid.height;
	unsigned short y_start = awb_config->config.grid.y_start;

	unsigned short grid_last_line = y_start + grid_height * block_height;
	unsigned short num_of_sets = 0;

	unsigned short process_lines;
	unsigned short first_process_lines;
	unsigned short last_process_lines_in_grid;
	unsigned int process_lines_after_grid;
	unsigned short num_of_process_lines;

	struct ipu3_uapi_acc_operation *p_op;
	unsigned short op_idx;
	struct ipu3_uapi_acc_process_lines_cmd_data *p_pl;
	unsigned short pl_idx;
	struct ipu3_uapi_acc_transfer_op_data *p_tr;
	unsigned short tr_idx;

	unsigned char tr_set_num;
	unsigned char pl_cfg_set;
	struct imgu_fw_info *bi = &css->fwp->binary_header[css->current_binary];

	/* avoid division by 0 */
	if (grid_height_per_slice == 0)
		return -EINVAL;

	num_of_sets = grid_height / grid_height_per_slice;

	if (num_of_sets * grid_height_per_slice < grid_height)
		num_of_sets++;

	if (bi->info.isp.sp.enable.awb_acc && grid_last_line > image_height)
		return -EINVAL;

	process_lines = grid_height_per_slice * block_height;
	first_process_lines = process_lines + y_start;
	last_process_lines_in_grid = (grid_last_line - first_process_lines) -
	    ((num_of_sets - 2) * process_lines);
	process_lines_after_grid = image_height - grid_last_line;

	num_of_process_lines = num_of_sets;
	if (process_lines_after_grid > 0)
		num_of_process_lines++;

	p_op = to->ops;
	op_idx = 0;
	p_pl = to->process_lines_data;
	pl_idx = 0;
	p_tr = to->transfer_data;
	tr_idx = 0;

	tr_set_num = 0;
	pl_cfg_set = 0;

	while (tr_idx < num_of_sets || pl_idx < num_of_process_lines) {
		/* read-meta-data */
		if (pl_idx >= 2 || (num_of_sets == 1 && pl_idx == 1)) {
			if (op_idx >= IPU3_UAPI_AWB_MAX_OPERATIONS ||
			    tr_idx >= IPU3_UAPI_AWB_MAX_TRANSFERS)
				return -EINVAL;

			p_op[op_idx].op_type =
			    IMGU_ABI_ACC_OPTYPE_TRANSFER_DATA;

			if (tr_idx == num_of_sets - 1)
				/* the last operation is always a tr */
				p_op[op_idx].op_indicator =
				    IMGU_ABI_ACC_OP_END_OF_OPS;
			else if (tr_idx == num_of_sets - 2)
				if (process_lines_after_grid == 0)
					/* no additional pl op left
					 * this op is left as lats of cycle
					 */
					p_op[op_idx].op_indicator =
					    IMGU_ABI_ACC_OP_END_OF_ACK;
				else
					/* we still have to process-lines */
					/* after the grid, so one more pl op */
					p_op[op_idx].op_indicator =
					    IMGU_ABI_ACC_OP_IDLE;
			else
				/* default - usually there's a pl after a tr */
				p_op[op_idx].op_indicator =
				    IMGU_ABI_ACC_OP_IDLE;

			op_idx++;

			p_tr[tr_idx].set_number = tr_set_num;
			tr_set_num = 1 - tr_set_num;
			tr_idx++;
		}

		/* process_lines */
		if (pl_idx < num_of_process_lines) {

			if (op_idx >= IPU3_UAPI_AWB_MAX_OPERATIONS ||
			    pl_idx >= IPU3_UAPI_AWB_MAX_PROCESS_LINES)
				return -EINVAL;

			p_op[op_idx].op_type =
			    IMGU_ABI_ACC_OPTYPE_PROCESS_LINES;
			if (pl_idx == 0)
				if (num_of_process_lines == 1)
					/* only one pl op */
					p_op[op_idx].op_indicator =
					    IMGU_ABI_ACC_OP_END_OF_ACK;
				else
					/* on init - do two pl ops */
					p_op[op_idx].op_indicator =
					    IMGU_ABI_ACC_OP_IDLE;
			else
				/* usually pl is the end of the ack cycle */
				p_op[op_idx].op_indicator =
				    IMGU_ABI_ACC_OP_END_OF_ACK;

			op_idx++;

			if (pl_idx == 0)
				/* first */
				p_pl[pl_idx].lines = first_process_lines;
			else if (pl_idx == num_of_sets - 1)
				/* last in grid */
				p_pl[pl_idx].lines = last_process_lines_in_grid;
			else if (pl_idx == num_of_process_lines - 1)
				/* after the grid */
				p_pl[pl_idx].lines = process_lines_after_grid;
			else
				/* inside the grid */
				p_pl[pl_idx].lines = process_lines;

			p_pl[pl_idx].cfg_set = pl_cfg_set;
			pl_cfg_set = 1 - pl_cfg_set;
			pl_idx++;
		}		/* if (pl_idx<num_of_sets-2) */
	}			/* while ( op_idx < 2*num_of_sets ) */

	return 0;
}

static u16 ipu3_css_grid_end(u16 start, u8 width, u8 block_width_log2)
{
	return (start & IPU3_UAPI_GRID_START_MASK) +
	    (width << block_width_log2) - 1;
}

static void ipu3_css_grid_end_calc(struct ipu3_uapi_grid_config *grid_cfg)
{
	grid_cfg->x_end = ipu3_css_grid_end(grid_cfg->x_start, grid_cfg->width,
					    grid_cfg->block_width_log2);
	grid_cfg->y_end = ipu3_css_grid_end(grid_cfg->y_start, grid_cfg->height,
					    grid_cfg->block_height_log2);
}

static void *ipu3_css_pipeline_params(struct ipu3_css *css,
				      enum imgu_abi_param_class c,
				      enum imgu_abi_memories m,
				      struct imgu_fw_isp_parameter *par,
				      size_t par_size, void *binary_params)
{
	struct imgu_fw_info *bi = &css->fwp->binary_header[css->current_binary];

	if (par->offset + par->size >
	    bi->info.isp.sp.mem_initializers.params[c][m].size)
		return NULL;

	if (par->size != par_size)
		dev_warn(css->dev,
			 "parameter size doesn't match defined size\n");

	if (par->size < par_size)
		return NULL;

	return binary_params + par->offset;
}

static void ipu3_css_pipeline_cleanup(struct ipu3_css *css)
{
	struct imgu_fw_info *bi = &css->fwp->binary_header[css->current_binary];
	int pipe = 0;
	int i;

	if (css->current_binary < 0)
		return;

	ipu3_css_pool_cleanup(css, &css->pool.parameter_set_info);
	ipu3_css_pool_cleanup(css, &css->pool.acc);
	ipu3_css_pool_cleanup(css, &css->pool.gdc);
	ipu3_css_pool_cleanup(css, &css->pool.obgrid);
	for (i = 0; i < IMGU_ABI_NUM_MEMORIES; i++)
		ipu3_css_pool_cleanup(css, &css->pool.binary_params_p[i]);

	for (i = 0; i < bi->info.isp.sp.iterator.num_stripes; i++)
		ipu3_css_dma_free(css->dev, &css->dvs_meta_data[pipe][i]);
}

/*
 * This function initializes various stages of the
 * IPU3 CSS ISP pipeline
 */
static int ipu3_css_pipeline_init(struct ipu3_css *css)
{
	static const unsigned int PIPE_ID = IPU3_CSS_PIPE_ID_VIDEO;
	static const int BYPC = 2;	/* Bytes per component */

	static const struct imgu_abi_buffer_sp buffer_sp_init = {
		.buf_src = {.queue_id = IMGU_ABI_QUEUE_EVENT_ID},
		.buf_type = IMGU_ABI_BUFFER_TYPE_INVALID,
	};

	struct imgu_abi_isp_iterator_config *cfg_iter;
	struct imgu_abi_isp_ref_config *cfg_ref;
	struct imgu_abi_isp_dvs_config *cfg_dvs;
	struct imgu_abi_isp_tnr3_config *cfg_tnr;
	struct imgu_abi_isp_ref_dmem_state *cfg_ref_state;
	struct imgu_abi_isp_tnr3_dmem_state *cfg_tnr_state;

	const int pipe = 0, stage = 0, thread = 0;
	int i;

	const struct imgu_fw_info *bi =
	    &css->fwp->binary_header[css->current_binary];
	const unsigned int stripes = bi->info.isp.sp.iterator.num_stripes;

	struct imgu_fw_config_memory_offsets *cofs = (void *)css->fwp +
	    bi->blob.memory_offsets.offsets[IMGU_ABI_PARAM_CLASS_CONFIG];
	struct imgu_fw_state_memory_offsets *sofs = (void *)css->fwp +
	    bi->blob.memory_offsets.offsets[IMGU_ABI_PARAM_CLASS_STATE];

	struct imgu_abi_isp_stage *isp_stage;
	struct imgu_abi_sp_stage *sp_stage;
	struct imgu_abi_sp_group *sp_group;

	const unsigned int bds_width_pad =
		ALIGN(css->rect[IPU3_CSS_RECT_BDS].width, 2 * ISP_VEC_NELEMS);

	enum imgu_abi_param_class c = IMGU_ABI_PARAM_CLASS_CONFIG;
	enum imgu_abi_memories m = IMGU_ABI_MEM_ISP_DMEM0;

	if (css->current_binary == -1)
		return -EAGAIN;

	/* Configure iterator */

	cfg_iter = ipu3_css_pipeline_params(css, c, m, &cofs->dmem.iterator,
					    sizeof(*cfg_iter),
					    css->binary_params_cs[c -
								  1][m].vaddr);
	if (!cfg_iter)
		goto bad_firmware;

	cfg_iter->input_info.res.width =
	    css->queue[IPU3_CSS_QUEUE_IN].pix_fmt.width;
	cfg_iter->input_info.res.height =
	    css->queue[IPU3_CSS_QUEUE_IN].pix_fmt.height;
	cfg_iter->input_info.padded_width =
	    css->queue[IPU3_CSS_QUEUE_IN].width_pad;
	cfg_iter->input_info.format =
	    css->queue[IPU3_CSS_QUEUE_IN].css_fmt->frame_format;
	cfg_iter->input_info.raw_bit_depth =
	    css->queue[IPU3_CSS_QUEUE_IN].css_fmt->bit_depth;
	cfg_iter->input_info.raw_bayer_order =
	    css->queue[IPU3_CSS_QUEUE_IN].css_fmt->bayer_order;
	cfg_iter->input_info.raw_type = IMGU_ABI_RAW_TYPE_BAYER;

	cfg_iter->internal_info.res.width =
			css->rect[IPU3_CSS_RECT_BDS].width;
	cfg_iter->internal_info.res.height =
			css->rect[IPU3_CSS_RECT_BDS].height;
	cfg_iter->internal_info.padded_width = bds_width_pad;
	cfg_iter->internal_info.format =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->frame_format;
	cfg_iter->internal_info.raw_bit_depth =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->bit_depth;
	cfg_iter->internal_info.raw_bayer_order =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->bayer_order;
	cfg_iter->internal_info.raw_type = IMGU_ABI_RAW_TYPE_BAYER;

	cfg_iter->output_info.res.width =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width;
	cfg_iter->output_info.res.height =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;
	cfg_iter->output_info.padded_width =
	    css->queue[IPU3_CSS_QUEUE_OUT].width_pad;
	cfg_iter->output_info.format =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->frame_format;
	cfg_iter->output_info.raw_bit_depth =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->bit_depth;
	cfg_iter->output_info.raw_bayer_order =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->bayer_order;
	cfg_iter->output_info.raw_type = IMGU_ABI_RAW_TYPE_BAYER;

	cfg_iter->vf_info.res.width =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width;
	cfg_iter->vf_info.res.height =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;
	cfg_iter->vf_info.padded_width =
	    css->queue[IPU3_CSS_QUEUE_OUT].width_pad;
	cfg_iter->vf_info.format =
	    css->queue[IPU3_CSS_QUEUE_VF].css_fmt->frame_format;
	cfg_iter->vf_info.raw_bit_depth =
	    css->queue[IPU3_CSS_QUEUE_VF].css_fmt->bit_depth;
	cfg_iter->vf_info.raw_bayer_order =
	    css->queue[IPU3_CSS_QUEUE_VF].css_fmt->bayer_order;
	cfg_iter->vf_info.raw_type = IMGU_ABI_RAW_TYPE_BAYER;

	cfg_iter->dvs_envelope.width = css->rect[IPU3_CSS_RECT_ENVELOPE].width;
	cfg_iter->dvs_envelope.height =
		css->rect[IPU3_CSS_RECT_ENVELOPE].height;

	/* Configure reference (delay) frames */

	cfg_ref = ipu3_css_pipeline_params(css, c, m, &cofs->dmem.ref,
					   sizeof(*cfg_ref),
					   css->binary_params_cs[c -
								 1][m].vaddr);
	if (!cfg_ref)
		goto bad_firmware;

	cfg_ref->port_b.crop = 0;
	cfg_ref->port_b.elems = IMGU_ABI_ISP_DDR_WORD_BYTES / BYPC;
	cfg_ref->port_b.width  = css->rect[IPU3_CSS_RECT_BDS].width;
	cfg_ref->port_b.stride =
	    css->aux_frames[IPU3_CSS_AUX_FRAME_REF].bytesperline;
	cfg_ref->width_a_over_b =
	    IPU3_UAPI_ISP_VEC_ELEMS / cfg_ref->port_b.elems;
	cfg_ref->dvs_frame_delay = IPU3_CSS_AUX_FRAMES - 1;
	for (i = 0; i < IPU3_CSS_AUX_FRAMES; i++) {
		cfg_ref->ref_frame_addr_y[i] =
		    css->aux_frames[IPU3_CSS_AUX_FRAME_REF].mem[i].daddr;
		cfg_ref->ref_frame_addr_c[i] =
		    css->aux_frames[IPU3_CSS_AUX_FRAME_REF].mem[i].daddr +
		    css->aux_frames[IPU3_CSS_AUX_FRAME_REF].bytesperline *
		    css->aux_frames[IPU3_CSS_AUX_FRAME_REF].height;
	}
	for (; i < IMGU_ABI_FRAMES_REF; i++) {
		cfg_ref->ref_frame_addr_y[i] = 0;
		cfg_ref->ref_frame_addr_c[i] = 0;
	}

	/* Configure DVS (digital video stabilization) */

	cfg_dvs = ipu3_css_pipeline_params(css, c, m, &cofs->dmem.dvs,
					   sizeof(*cfg_dvs),
					   css->binary_params_cs[c -
								 1][m].vaddr);
	if (!cfg_dvs)
		goto bad_firmware;

	cfg_dvs->num_horizontal_blocks =
	    ALIGN(DIV_ROUND_UP(css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width,
			       IMGU_DVS_BLOCK_W), 2);
	cfg_dvs->num_vertical_blocks =
	    DIV_ROUND_UP(css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height,
			     IMGU_DVS_BLOCK_H);

	if (cfg_dvs->num_horizontal_blocks * cfg_dvs->num_vertical_blocks < 0)
		return -EPROTO;

	/* Configure TNR (temporal noise reduction) */

	if (css->pipe_id == IPU3_CSS_PIPE_ID_VIDEO) {
		cfg_tnr = ipu3_css_pipeline_params(css, c, m,
			&cofs->dmem.tnr3, sizeof(*cfg_tnr),
			css->binary_params_cs[c - 1][m].vaddr);
		if (!cfg_tnr)
			goto bad_firmware;

		cfg_tnr->port_b.crop = 0;
		cfg_tnr->port_b.elems = IMGU_ABI_ISP_DDR_WORD_BYTES;
		cfg_tnr->port_b.width =
		    css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].width;
		cfg_tnr->port_b.stride =
		    css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].bytesperline;
		cfg_tnr->width_a_over_b =
		    IPU3_UAPI_ISP_VEC_ELEMS / cfg_tnr->port_b.elems;
		cfg_tnr->frame_height =
		    css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].height;
		cfg_tnr->delay_frame = IPU3_CSS_AUX_FRAMES - 1;
		for (i = 0; i < IPU3_CSS_AUX_FRAMES; i++)
			cfg_tnr->frame_addr[i] =
			    css->aux_frames[IPU3_CSS_AUX_FRAME_TNR]
			    .mem[i].daddr;
		for (; i < IMGU_ABI_FRAMES_TNR; i++)
			cfg_tnr->frame_addr[i] = 0;

		clflush_cache_range(css->binary_params_cs[c - 1][m].vaddr,
			css->binary_params_cs[c - 1][m].size);
	}

	/* Configure ref dmem state parameters */

	c = IMGU_ABI_PARAM_CLASS_STATE;

	cfg_ref_state = ipu3_css_pipeline_params(css, c, m, &sofs->dmem.ref,
						 sizeof(*cfg_ref_state),
						 css->binary_params_cs[c -
								       1][m].
						 vaddr);
	if (!cfg_ref_state)
		goto bad_firmware;

	cfg_ref_state->ref_in_buf_idx = 0;
	cfg_ref_state->ref_out_buf_idx = 1;

	/* Configure tnr dmem state parameters */
	if (css->pipe_id == IPU3_CSS_PIPE_ID_VIDEO) {
		cfg_tnr_state = ipu3_css_pipeline_params(css, c, m,
			&sofs->dmem.tnr3, sizeof(*cfg_tnr_state),
			css->binary_params_cs[c - 1][m].vaddr);
		if (!cfg_tnr_state)
			goto bad_firmware;

		cfg_tnr_state->in_bufidx = 0;
		cfg_tnr_state->out_bufidx = 1;
		cfg_tnr_state->bypass_filter = 0;
		cfg_tnr_state->total_frame_counter = 0;
		for (i = 0; i < IMGU_ABI_BUF_SETS_TNR; i++)
			cfg_tnr_state->buffer_frame_counter[i] = 0;

		clflush_cache_range(css->binary_params_cs[c - 1][m].vaddr,
			css->binary_params_cs[c - 1][m].size);
	}

	/* Configure ISP stage */

	isp_stage = css->xmem_isp_stage_ptrs[pipe][stage].vaddr;
	memset(isp_stage, 0, sizeof(*isp_stage));
	isp_stage->blob_info = bi->blob;
	isp_stage->binary_info = bi->info.isp.sp;
	strcpy(isp_stage->binary_name,
	       (char *)css->fwp + bi->blob.prog_name_offset);
	isp_stage->mem_initializers = bi->info.isp.sp.mem_initializers;
	for (c = IMGU_ABI_PARAM_CLASS_CONFIG; c < IMGU_ABI_PARAM_CLASS_NUM; c++)
		for (m = 0; m < IMGU_ABI_NUM_MEMORIES; m++)
			isp_stage->mem_initializers.params[c][m].address =
			    css->binary_params_cs[c - 1][m].daddr;

	clflush_cache_range(isp_stage, sizeof(*isp_stage));

	/* Configure SP stage */

	sp_stage = css->xmem_sp_stage_ptrs[pipe][stage].vaddr;
	memset(sp_stage, 0, sizeof(*sp_stage));

	sp_stage->frames.in.buf_attr = buffer_sp_init;
	for (i = 0; i < IMGU_ABI_BINARY_MAX_OUTPUT_PORTS; i++)
		sp_stage->frames.out[i].buf_attr = buffer_sp_init;
	sp_stage->frames.out_vf.buf_attr = buffer_sp_init;
	sp_stage->frames.s3a_buf = buffer_sp_init;
	sp_stage->frames.dvs_buf = buffer_sp_init;
	sp_stage->frames.lace_buf = buffer_sp_init;

	sp_stage->stage_type = IMGU_ABI_STAGE_TYPE_ISP;
	sp_stage->num = stage;
	sp_stage->isp_online = 0;
	sp_stage->isp_copy_vf = 0;
	sp_stage->isp_copy_output = 0;

	/* Enable VF output only when VF or PV queue requested by user */
	sp_stage->enable.vf_output = css->vf_output_en;

	sp_stage->frames.effective_in_res.width =
		css->rect[IPU3_CSS_RECT_EFFECTIVE].width;
	sp_stage->frames.effective_in_res.height =
		css->rect[IPU3_CSS_RECT_EFFECTIVE].height;
	sp_stage->frames.in.info.res.width =
	    css->queue[IPU3_CSS_QUEUE_IN].pix_fmt.width;
	sp_stage->frames.in.info.res.height =
	    css->queue[IPU3_CSS_QUEUE_IN].pix_fmt.height;
	sp_stage->frames.in.info.padded_width =
	    css->queue[IPU3_CSS_QUEUE_IN].width_pad;
	sp_stage->frames.in.info.format =
	    css->queue[IPU3_CSS_QUEUE_IN].css_fmt->frame_format;
	sp_stage->frames.in.info.raw_bit_depth =
	    css->queue[IPU3_CSS_QUEUE_IN].css_fmt->bit_depth;
	sp_stage->frames.in.info.raw_bayer_order =
	    css->queue[IPU3_CSS_QUEUE_IN].css_fmt->bayer_order;
	sp_stage->frames.in.info.raw_type = IMGU_ABI_RAW_TYPE_BAYER;
	sp_stage->frames.in.buf_attr.buf_src.queue_id = IMGU_ABI_QUEUE_C_ID;
	sp_stage->frames.in.buf_attr.buf_type =
	    IMGU_ABI_BUFFER_TYPE_INPUT_FRAME;

	sp_stage->frames.out[0].info.res.width =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width;
	sp_stage->frames.out[0].info.res.height =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;
	sp_stage->frames.out[0].info.padded_width =
	    css->queue[IPU3_CSS_QUEUE_OUT].width_pad;
	sp_stage->frames.out[0].info.format =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->frame_format;
	sp_stage->frames.out[0].info.raw_bit_depth =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->bit_depth;
	sp_stage->frames.out[0].info.raw_bayer_order =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->bayer_order;
	sp_stage->frames.out[0].info.raw_type = IMGU_ABI_RAW_TYPE_BAYER;
	sp_stage->frames.out[0].planes.nv.uv.offset =
	    css->queue[IPU3_CSS_QUEUE_OUT].width_pad *
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;
	sp_stage->frames.out[0].buf_attr.buf_src.queue_id = IMGU_ABI_QUEUE_D_ID;
	sp_stage->frames.out[0].buf_attr.buf_type =
	    IMGU_ABI_BUFFER_TYPE_OUTPUT_FRAME;

	sp_stage->frames.out[1].buf_attr.buf_src.queue_id =
	    IMGU_ABI_QUEUE_EVENT_ID;

	sp_stage->frames.internal_frame_info.res.width =
					css->rect[IPU3_CSS_RECT_BDS].width;
	sp_stage->frames.internal_frame_info.res.height =
					css->rect[IPU3_CSS_RECT_BDS].height;
	sp_stage->frames.internal_frame_info.padded_width = bds_width_pad;

	sp_stage->frames.internal_frame_info.format =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->frame_format;
	sp_stage->frames.internal_frame_info.raw_bit_depth =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->bit_depth;
	sp_stage->frames.internal_frame_info.raw_bayer_order =
	    css->queue[IPU3_CSS_QUEUE_OUT].css_fmt->bayer_order;
	sp_stage->frames.internal_frame_info.raw_type = IMGU_ABI_RAW_TYPE_BAYER;

	sp_stage->frames.out_vf.info.res.width =
	    css->queue[IPU3_CSS_QUEUE_VF].pix_fmt.width;
	sp_stage->frames.out_vf.info.res.height =
	    css->queue[IPU3_CSS_QUEUE_VF].pix_fmt.height;
	sp_stage->frames.out_vf.info.padded_width =
	    css->queue[IPU3_CSS_QUEUE_VF].width_pad;
	sp_stage->frames.out_vf.info.format =
	    css->queue[IPU3_CSS_QUEUE_VF].css_fmt->frame_format;
	sp_stage->frames.out_vf.info.raw_bit_depth =
	    css->queue[IPU3_CSS_QUEUE_VF].css_fmt->bit_depth;
	sp_stage->frames.out_vf.info.raw_bayer_order =
	    css->queue[IPU3_CSS_QUEUE_VF].css_fmt->bayer_order;
	sp_stage->frames.out_vf.info.raw_type = IMGU_ABI_RAW_TYPE_BAYER;
	sp_stage->frames.out_vf.planes.yuv.u.offset =
	    css->queue[IPU3_CSS_QUEUE_VF].width_pad *
	    css->queue[IPU3_CSS_QUEUE_VF].pix_fmt.height;
	sp_stage->frames.out_vf.planes.yuv.v.offset =
	    css->queue[IPU3_CSS_QUEUE_VF].width_pad *
	    css->queue[IPU3_CSS_QUEUE_VF].pix_fmt.height * 5 / 4;
	sp_stage->frames.out_vf.buf_attr.buf_src.queue_id = IMGU_ABI_QUEUE_E_ID;
	sp_stage->frames.out_vf.buf_attr.buf_type =
	    IMGU_ABI_BUFFER_TYPE_VF_OUTPUT_FRAME;

	sp_stage->frames.s3a_buf.buf_src.queue_id = IMGU_ABI_QUEUE_F_ID;
	sp_stage->frames.s3a_buf.buf_type = IMGU_ABI_BUFFER_TYPE_3A_STATISTICS;

	sp_stage->frames.dvs_buf.buf_src.queue_id = IMGU_ABI_QUEUE_G_ID;
	sp_stage->frames.dvs_buf.buf_type = IMGU_ABI_BUFFER_TYPE_DIS_STATISTICS;

	sp_stage->dvs_envelope.width = css->rect[IPU3_CSS_RECT_ENVELOPE].width;
	sp_stage->dvs_envelope.height =
		css->rect[IPU3_CSS_RECT_ENVELOPE].height;

	sp_stage->isp_pipe_version =
				bi->info.isp.sp.pipeline.isp_pipe_version;
	sp_stage->isp_deci_log_factor = clamp(
		max(fls(css->rect[IPU3_CSS_RECT_BDS].width /
					IMGU_MAX_BQ_GRID_WIDTH),
		    fls(css->rect[IPU3_CSS_RECT_BDS].height /
					IMGU_MAX_BQ_GRID_HEIGHT)) - 1, 3, 5);
	sp_stage->isp_vf_downscale_bits = 0;
	sp_stage->if_config_index = 255;
	sp_stage->sp_enable_xnr = 0;
	sp_stage->num_stripes = stripes;
	sp_stage->enable.s3a = 1;
	sp_stage->enable.dvs_stats = 1;

	sp_stage->xmem_bin_addr = css->binary[css->current_binary].daddr;
	sp_stage->xmem_map_addr = css->sp_ddr_ptrs.daddr;
	sp_stage->isp_stage_addr = css->xmem_isp_stage_ptrs[pipe][stage].daddr;

	clflush_cache_range(sp_stage, sizeof(*sp_stage));

	/* Configure SP group */

	sp_group = css->xmem_sp_group_ptrs.vaddr;
	memset(sp_group, 0, sizeof(*sp_group));

	sp_group->pipe[thread].num_stages = 1;
	sp_group->pipe[thread].pipe_id = PIPE_ID;
	sp_group->pipe[thread].thread_id = thread;
	sp_group->pipe[thread].pipe_num = pipe;
	sp_group->pipe[thread].num_execs = -1;
	sp_group->pipe[thread].pipe_qos_config = -1;
	sp_group->pipe[thread].required_bds_factor = 0;
	sp_group->pipe[thread].dvs_frame_delay = IPU3_CSS_AUX_FRAMES - 1;
	sp_group->pipe[thread].inout_port_config =
	    IMGU_ABI_PORT_CONFIG_TYPE_INPUT_HOST |
	    IMGU_ABI_PORT_CONFIG_TYPE_OUTPUT_HOST;
	sp_group->pipe[thread].scaler_pp_lut = 0;
	sp_group->pipe[thread].shading.internal_frame_origin_x_bqs_on_sctbl = 0;
	sp_group->pipe[thread].shading.internal_frame_origin_y_bqs_on_sctbl = 0;
	sp_group->pipe[thread].sp_stage_addr[stage] =
	    css->xmem_sp_stage_ptrs[pipe][stage].daddr;
	sp_group->pipe[thread].pipe_config =
	    bi->info.isp.sp.enable.params ? (1 << thread) : 0;
	sp_group->pipe[thread].pipe_config |= IMGU_ABI_PIPE_CONFIG_ACQUIRE_ISP;

	clflush_cache_range(sp_group, sizeof(*sp_group));

	/* Allocate dvs statistics metadata */

	for (i = 0; i < stripes; i++)
		if (ipu3_css_dma_alloc(css->dev, &css->dvs_meta_data[pipe][i],
				       sizeof(struct imgu_abi_dvs_meta_data)))
			goto out_of_memory;

	/* Initialize parameter pools */

	if (ipu3_css_pool_init(css, &css->pool.parameter_set_info,
			       sizeof(struct imgu_abi_parameter_set_info)) ||
	    ipu3_css_pool_init(css, &css->pool.acc,
			       sizeof(struct ipu3_uapi_acc_param)) ||
	    ipu3_css_pool_init(css, &css->pool.gdc,
				sizeof(struct ipu3_uapi_gdc_warp_param) *
				3 * cfg_dvs->num_horizontal_blocks / 2 *
				cfg_dvs->num_vertical_blocks) ||
	    ipu3_css_pool_init(css, &css->pool.obgrid,
			       ipu3_css_fw_obgrid_size(&css->fwp->
							binary_header[css->
							current_binary])))
		goto out_of_memory;

	for (m = 0; m < IMGU_ABI_NUM_MEMORIES; m++)
		if (ipu3_css_pool_init(css, &css->pool.binary_params_p[m],
				       bi->info.isp.sp.mem_initializers.params
				       [IMGU_ABI_PARAM_CLASS_PARAM][m].size))
			goto out_of_memory;

	return 0;

bad_firmware:
	ipu3_css_pipeline_cleanup(css);
	return -EPROTO;

out_of_memory:
	ipu3_css_pipeline_cleanup(css);
	return -ENOMEM;
}

static u8 ipu3_css_queue_pos(struct ipu3_css *css, int queue, int thread)
{
	static const unsigned int sp;
	void __iomem *const base = css->base;
	struct imgu_fw_info *bi = &css->fwp->binary_header[css->fw_sp[sp]];
	struct imgu_abi_queues __iomem *q = base + IMGU_REG_SP_DMEM_BASE(sp) +
	    bi->info.sp.host_sp_queue;

	return queue >= 0 ? readb(&q->host2sp_bufq_info[thread][queue].end) :
	    readb(&q->host2sp_evtq_info.end);
}

/* Sent data to sp using given buffer queue, or if queue < 0, event queue. */
static int ipu3_css_queue_data(struct ipu3_css *css,
			       int queue, int thread, u32 data)
{
	static const unsigned int sp;
	void __iomem *const base = css->base;
	struct imgu_fw_info *bi = &css->fwp->binary_header[css->fw_sp[sp]];
	struct imgu_abi_queues __iomem *q = base + IMGU_REG_SP_DMEM_BASE(sp) +
	    bi->info.sp.host_sp_queue;
	u8 size, start, end, end2;

	if (queue >= 0) {
		size = readb(&q->host2sp_bufq_info[thread][queue].size);
		start = readb(&q->host2sp_bufq_info[thread][queue].start);
		end = readb(&q->host2sp_bufq_info[thread][queue].end);
	} else {
		size = readb(&q->host2sp_evtq_info.size);
		start = readb(&q->host2sp_evtq_info.start);
		end = readb(&q->host2sp_evtq_info.end);
	}

	if (size == 0)
		return -EIO;

	end2 = (end + 1) % size;
	if (end2 == start)
		return -EBUSY;	/* Queue full */

	if (queue >= 0) {
		writel(data, &q->host2sp_bufq[thread][queue][end]);
		writeb(end2, &q->host2sp_bufq_info[thread][queue].end);
	} else {
		writel(data, &q->host2sp_evtq[end]);
		writeb(end2, &q->host2sp_evtq_info.end);
	}

	return 0;
}

/* Receive data using given buffer queue, or if queue < 0, event queue. */
static int ipu3_css_dequeue_data(struct ipu3_css *css, int queue, u32 *data)
{
	static const unsigned int sp;
	void __iomem *const base = css->base;
	struct imgu_fw_info *bi = &css->fwp->binary_header[css->fw_sp[sp]];
	struct imgu_abi_queues __iomem *q = base + IMGU_REG_SP_DMEM_BASE(sp) +
	    bi->info.sp.host_sp_queue;
	u8 size, start, end, start2;

	if (queue >= 0) {
		size = readb(&q->sp2host_bufq_info[queue].size);
		start = readb(&q->sp2host_bufq_info[queue].start);
		end = readb(&q->sp2host_bufq_info[queue].end);
	} else {
		size = readb(&q->sp2host_evtq_info.size);
		start = readb(&q->sp2host_evtq_info.start);
		end = readb(&q->sp2host_evtq_info.end);
	}

	if (size == 0)
		return -EIO;

	if (end == start)
		return -EBUSY;	/* Queue empty */

	start2 = (start + 1) % size;

	if (queue >= 0) {
		*data = readl(&q->sp2host_bufq[queue][start]);
		writeb(start2, &q->sp2host_bufq_info[queue].start);
	} else {
		int r;

		*data = readl(&q->sp2host_evtq[start]);
		writeb(start2, &q->sp2host_evtq_info.start);

		/* Acknowledge events dequeued from event queue */
		r = ipu3_css_queue_data(css, queue, 0,
					IMGU_ABI_EVENT_EVENT_DEQUEUED);
		if (r < 0)
			return r;
	}

	return 0;
}

int ipu3_css_start_streaming(struct ipu3_css *css)
{
	u32 data;
	int r;

	if (css->streaming)
		return -EPROTO;

	r = ipu3_css_hw_init(css);
	if (r < 0)
		return r;

	r = ipu3_css_hw_start(css);
	if (r < 0)
		goto fail;

	r = ipu3_css_pipeline_init(css);
	if (r < 0)
		goto fail;

	css->streaming = true;
	css->frame = 0;

	/* Initialize parameters to default */
	r = ipu3_css_set_parameters(css, NULL, NULL, 0, NULL, 0);
	if (r < 0)
		goto fail;

	r = ipu3_css_dequeue_data(css, IMGU_ABI_QUEUE_A_ID, &data);
	while (!r)
		;
	if (r != -EBUSY)
		goto fail;

	r = ipu3_css_dequeue_data(css, IMGU_ABI_QUEUE_B_ID, &data);
	while (!r)
		;
	if (r != -EBUSY)
		goto fail;

	r = ipu3_css_queue_data(css, IMGU_ABI_QUEUE_EVENT_ID, 0,
				IMGU_ABI_EVENT_START_STREAM);
	if (r < 0)
		goto fail;

	return 0;

fail:
	css->streaming = false;
	ipu3_css_hw_cleanup(css);
	ipu3_css_pipeline_cleanup(css);

	return r;
}

void ipu3_css_stop_streaming(struct ipu3_css *css)
{
	struct ipu3_css_buffer *b, *b0;
	int q;

	ipu3_css_hw_cleanup(css);

	ipu3_css_pipeline_cleanup(css);

	for (q = 0; q < IPU3_CSS_QUEUES; q++)
		list_for_each_entry_safe(b, b0, &css->queue[q].bufs, list) {
			b->state = IPU3_CSS_BUFFER_FAILED;
			list_del(&b->list);
		}

	css->streaming = false;
}

static void ipu3_css_fw_cleanup(struct ipu3_css *css)
{
	if (css->binary) {
		int i;

		for (i = 0; i < css->fwp->file_header.binary_nr; i++)
			ipu3_css_dma_free(css->dev, &css->binary[i]);
		kfree(css->binary);
	}
	if (css->fw)
		release_firmware(css->fw);

	css->binary = NULL;
	css->fw = NULL;
}

static void ipu3_css_fw_show_binary(struct device *dev, struct imgu_fw_info *bi,
				    const char *name)
{
	int i;

	dev_dbg(dev, "found firmware binary type %i size %i name %s\n",
		bi->type, bi->blob.size, name);
	if (bi->type != IMGU_FW_ISP_FIRMWARE)
		return;

	dev_dbg(dev, "    id %i mode %i bds 0x%x veceven %i/%i out_pins %i\n",
		bi->info.isp.sp.id, bi->info.isp.sp.pipeline.mode,
		bi->info.isp.sp.bds.supported_bds_factors,
		bi->info.isp.sp.enable.vf_veceven,
		bi->info.isp.sp.vf_dec.is_variable,
		bi->info.isp.num_output_pins);

	dev_dbg(dev, "    input (%i,%i)-(%i,%i) formats %s%s%s\n",
		bi->info.isp.sp.input.min_width,
		bi->info.isp.sp.input.min_height,
		bi->info.isp.sp.input.max_width,
		bi->info.isp.sp.input.max_height,
		bi->info.isp.sp.enable.input_yuv ? "yuv420 " : "",
		bi->info.isp.sp.enable.input_feeder ||
		bi->info.isp.sp.enable.input_raw ? "raw8 raw10 " : "",
		bi->info.isp.sp.enable.input_raw ? "raw12" : "");

	dev_dbg(dev, "    internal (%i,%i)\n",
		bi->info.isp.sp.internal.max_width,
		bi->info.isp.sp.internal.max_height);

	dev_dbg(dev, "    output (%i,%i)-(%i,%i) formats",
		bi->info.isp.sp.output.min_width,
		bi->info.isp.sp.output.min_height,
		bi->info.isp.sp.output.max_width,
		bi->info.isp.sp.output.max_height);
	for (i = 0; i < bi->info.isp.num_output_formats; i++)
		dev_dbg(dev, " %i", bi->info.isp.output_formats[i]);
	dev_dbg(dev, " vf");
	for (i = 0; i < bi->info.isp.num_vf_formats; i++)
		dev_dbg(dev, " %i", bi->info.isp.vf_formats[i]);
	dev_dbg(dev, "\n");
}

static int ipu3_css_fw_init(struct ipu3_css *css)
{
	static const u32 BLOCK_MAX = 65536;
	struct device *dev = css->dev;
	int binary_nr = 0;
	int i, j, r;

	r = request_firmware(&css->fw, IMGU_FW_NAME, css->dev);
	if (r)
		return r;

	/* Check and display fw header info */

	css->fwp = (struct imgu_fw_header *)css->fw->data;
	if (css->fw->size < sizeof(struct imgu_fw_header *) ||
	    css->fwp->file_header.h_size != sizeof(struct imgu_fw_bi_file_h))
		goto bad_fw;
	if (sizeof(struct imgu_fw_bi_file_h) +
	    css->fwp->file_header.binary_nr * sizeof(struct imgu_fw_info) >
	    css->fw->size)
		goto bad_fw;

	dev_info(dev, "loaded firmware version %.64s, %u binaries, %u bytes\n",
		 css->fwp->file_header.version, css->fwp->file_header.binary_nr,
		 (int)css->fw->size);

	/* Validate and display info on fw binaries */

	binary_nr = css->fwp->file_header.binary_nr;

	css->fw_bl = css->fw_sp[0] = css->fw_sp[1] = -1;
	for (i = 0; i < binary_nr; i++) {
		struct imgu_fw_info *bi = &css->fwp->binary_header[i];
		const char *name = (void *)css->fwp + bi->blob.prog_name_offset;
		size_t len;

		if (bi->blob.prog_name_offset >= css->fw->size)
			goto bad_fw;
		len = strnlen(name, css->fw->size - bi->blob.prog_name_offset);
		if (len + 1 >= css->fw->size - bi->blob.prog_name_offset ||
		    len + 1 >= IMGU_ABI_MAX_BINARY_NAME)
			goto bad_fw;

		ipu3_css_fw_show_binary(dev, bi, name);

		if (bi->blob.size != bi->blob.text_size + bi->blob.icache_size
		    + bi->blob.data_size + bi->blob.padding_size)
			goto bad_fw;
		if (bi->blob.offset + bi->blob.size > css->fw->size)
			goto bad_fw;

		if (bi->type == IMGU_FW_BOOTLOADER_FIRMWARE) {
			css->fw_bl = i;
			if (bi->info.bl.sw_state >= css->igmu_iomem_length ||
			    bi->info.bl.num_dma_cmds >= css->igmu_iomem_length
			    || bi->info.bl.dma_cmd_list >=
			    css->igmu_iomem_length)
				goto bad_fw;
		}
		if (bi->type == IMGU_FW_SP_FIRMWARE ||
		    bi->type == IMGU_FW_SP1_FIRMWARE) {
			css->fw_sp[bi->type == IMGU_FW_SP_FIRMWARE ? 0 : 1] = i;
			if (bi->info.sp.per_frame_data >= css->igmu_iomem_length
			    || bi->info.sp.init_dmem_data >=
			    css->igmu_iomem_length
			    || bi->info.sp.host_sp_queue >=
			    css->igmu_iomem_length
			    || bi->info.sp.isp_started >= css->igmu_iomem_length
			    || bi->info.sp.sw_state >= css->igmu_iomem_length
			    || bi->info.sp.host_sp_queues_initialized >=
			    css->igmu_iomem_length
			    || bi->info.sp.sleep_mode >= css->igmu_iomem_length
			    || bi->info.sp.invalidate_tlb >=
			    css->igmu_iomem_length
			    || bi->info.sp.host_sp_com >= css->igmu_iomem_length
			    || bi->info.sp.output + 12 >=
			    css->igmu_iomem_length)
				goto bad_fw;
		}
		if (bi->type != IMGU_FW_ISP_FIRMWARE)
			continue;

		if (bi->info.isp.sp.pipeline.mode >= IPU3_CSS_PIPE_ID_NUM)
			goto bad_fw;

		if (bi->info.isp.sp.iterator.num_stripes >
		    IPU3_UAPI_MAX_STRIPES)
			goto bad_fw;

		if (bi->info.isp.num_output_formats > IPU3_UAPI_FRAME_FORMAT_NUM
		    || bi->info.isp.num_vf_formats > IPU3_UAPI_FRAME_FORMAT_NUM)
			goto bad_fw;

		for (j = 0; j < bi->info.isp.num_output_formats; j++)
			if (bi->info.isp.output_formats[j] < 0 ||
			    bi->info.isp.output_formats[j] >=
			    IPU3_UAPI_FRAME_FORMAT_NUM)
				goto bad_fw;
		for (j = 0; j < bi->info.isp.num_vf_formats; j++)
			if (bi->info.isp.vf_formats[j] < 0 ||
			    bi->info.isp.vf_formats[j] >=
			    IPU3_UAPI_FRAME_FORMAT_NUM)
				goto bad_fw;

		if (bi->info.isp.sp.block.block_width <= 0 ||
		    bi->info.isp.sp.block.block_width > BLOCK_MAX ||
		    bi->info.isp.sp.block.output_block_height <= 0 ||
		    bi->info.isp.sp.block.output_block_height > BLOCK_MAX)
			goto bad_fw;

		if (bi->blob.memory_offsets.offsets[IMGU_ABI_PARAM_CLASS_PARAM]
		    + sizeof(struct imgu_fw_param_memory_offsets)
		    > css->fw->size ||
		    bi->blob.memory_offsets.offsets[IMGU_ABI_PARAM_CLASS_CONFIG]
		    + sizeof(struct imgu_fw_config_memory_offsets)
		    > css->fw->size ||
		    bi->blob.memory_offsets.offsets[IMGU_ABI_PARAM_CLASS_STATE]
		    + sizeof(struct imgu_fw_state_memory_offsets)
		    > css->fw->size)
			goto bad_fw;
	}

	if (css->fw_bl == -1 || css->fw_sp[0] == -1 || css->fw_sp[1] == -1)
		goto bad_fw;

	/* Allocate and map fw binaries into IMGU */

	css->binary = kcalloc(binary_nr, sizeof(*css->binary), GFP_KERNEL);
	if (!css->binary) {
		r = -ENOMEM;
		goto error_out;
	}

	for (i = 0; i < css->fwp->file_header.binary_nr; i++) {
		struct imgu_fw_info *bi = &css->fwp->binary_header[i];
		void *blob = (void *)css->fwp + bi->blob.offset;
		size_t size = bi->blob.size;

		if (ipu3_css_dma_alloc(dev, &css->binary[i], size)) {
			r = -ENOMEM;
			goto error_out;
		}
		memcpy(css->binary[i].vaddr, blob, size);
		clflush_cache_range(css->binary[i].vaddr, size);
	}

	return 0;

bad_fw:
	dev_err(dev, "invalid firmware binary, size %u\n", (int)css->fw->size);
	r = -ENODEV;

error_out:
	ipu3_css_fw_cleanup(css);
	return r;
}

/* Free binary-specific resources which were allocated in ipu3_css_fmt_set */
static void ipu3_css_binary_cleanup(struct ipu3_css *css)
{
	int i, j;

	for (j = 0; j < IMGU_ABI_PARAM_CLASS_NUM - 1; j++)
		for (i = 0; i < IMGU_ABI_NUM_MEMORIES; i++)
			ipu3_css_dma_free(css->dev,
					  &css->binary_params_cs[j][i]);

	for (i = 0; i < IPU3_CSS_AUX_FRAMES; i++)
		ipu3_css_dma_free(css->dev,
				  &css->aux_frames[IPU3_CSS_AUX_FRAME_REF].
				  mem[i]);
	for (i = 0; i < IPU3_CSS_AUX_FRAMES; i++)
		ipu3_css_dma_free(css->dev,
				  &css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].
				  mem[i]);
	css->current_binary = -1;
}

void ipu3_css_cleanup(struct ipu3_css *css)
{
	struct device *dev = css->dev;
	int p, q, i;

	ipu3_css_stop_streaming(css);
	ipu3_css_binary_cleanup(css);

	v4l2_ctrl_handler_free(&css->ctrls.handler);

	for (q = 0; q < IPU3_CSS_QUEUES; q++)
		for (i = 0; i < ARRAY_SIZE(css->abi_buffers[q]); i++)
			ipu3_css_dma_free(dev, &css->abi_buffers[q][i]);

	for (p = 0; p < IPU3_CSS_PIPE_ID_NUM; p++)
		for (i = 0; i < IMGU_ABI_MAX_STAGES; i++) {
			ipu3_css_dma_free(dev, &css->xmem_sp_stage_ptrs[p][i]);
			ipu3_css_dma_free(dev, &css->xmem_isp_stage_ptrs[p][i]);
		}

	ipu3_css_dma_free(dev, &css->sp_ddr_ptrs);
	ipu3_css_dma_free(dev, &css->xmem_sp_group_ptrs);

	ipu3_css_fw_cleanup(css);
}

int ipu3_css_init(struct device *dev, struct ipu3_css *css,
		  void __iomem *base, dma_addr_t mmu_l1_addr)
{
	int r, p, q, i;

	/* Initialize main data structure */

	css->dev = dev;
	css->base = base;
	css->mmu_l1_addr = mmu_l1_addr;
	css->current_binary = -1;
	css->pipe_id = IPU3_CSS_PIPE_ID_NUM;

	r = ipu3_css_ctrl_init(css, &css->ctrls);
	if (r)
		return r;

	for (q = 0; q < IPU3_CSS_QUEUES; q++) {
		r = ipu3_css_queue_init(&css->queue[q], NULL, 0);
		if (r)
			return r;
	}

	r = ipu3_css_fw_init(css);
	if (r)
		return r;

	/* Allocate and map common structures with imgu hardware */

	for (p = 0; p < IPU3_CSS_PIPE_ID_NUM; p++)
		for (i = 0; i < IMGU_ABI_MAX_STAGES; i++) {
			if (ipu3_css_dma_alloc(dev,
			    &css->xmem_sp_stage_ptrs[p][i],
			    sizeof(struct imgu_abi_sp_stage)))
				goto error_no_memory;
			if (ipu3_css_dma_alloc(dev,
			    &css->xmem_isp_stage_ptrs[p][i],
			    sizeof(struct imgu_abi_isp_stage)))
				goto error_no_memory;
		}

	if (ipu3_css_dma_alloc(dev, &css->sp_ddr_ptrs,
				ALIGN(sizeof(struct imgu_abi_ddr_address_map),
				IMGU_ABI_ISP_DDR_WORD_BYTES)))
		goto error_no_memory;

	if (ipu3_css_dma_alloc(dev, &css->xmem_sp_group_ptrs,
				sizeof(struct imgu_abi_sp_group)))
		goto error_no_memory;

	for (q = 0; q < IPU3_CSS_QUEUES; q++)
		for (i = 0; i < ARRAY_SIZE(css->abi_buffers[q]); i++)
			if (ipu3_css_dma_alloc(dev, &css->abi_buffers[q][i],
						sizeof(struct imgu_abi_buffer)))
				goto error_no_memory;

	return 0;

error_no_memory:
	ipu3_css_cleanup(css);
	return -ENOMEM;
}

static u32 ipu3_css_adjust(u32 res, u32 max, u32 align)
{
	if (res < IPU3_CSS_MIN_RES)
		res = IPU3_CSS_MIN_RES;
	res = roundclosest(res, align);
	if (res > max)
		res = round_down(max, align);

	return res;
}

/* Select a binary matching the required resolutions and formats */
static int ipu3_css_find_binary(struct ipu3_css *css,
				struct ipu3_css_queue queue[IPU3_CSS_QUEUES],
				struct v4l2_rect rects[IPU3_CSS_RECTS])
{
	const int binary_nr = css->fwp->file_header.binary_nr;
	const char *name;

	const struct v4l2_pix_format *in = &queue[IPU3_CSS_QUEUE_IN].pix_fmt;
	const struct v4l2_pix_format *out = &queue[IPU3_CSS_QUEUE_OUT].pix_fmt;
	const struct v4l2_pix_format *vf = &queue[IPU3_CSS_QUEUE_VF].pix_fmt;
	unsigned int binary_mode = (css->pipe_id == IPU3_CSS_PIPE_ID_CAPTURE) ?
		IA_CSS_BINARY_MODE_PRIMARY : IA_CSS_BINARY_MODE_VIDEO;

	int i, j;
	u32 stripe_w = 0;
	u32 stripe_h = 0;

	if (!ipu3_css_queue_enabled(&queue[IPU3_CSS_QUEUE_IN]))
		return -EINVAL;

	/* Find out the strip size boundary */
	for (i = 0; i < binary_nr; i++) {
		struct imgu_fw_info *bi = &css->fwp->binary_header[i];

		u32 max_width = bi->info.isp.sp.output.max_width;
		u32 max_height = bi->info.isp.sp.output.max_height;

		if (bi->info.isp.sp.iterator.num_stripes <= 1) {
			stripe_w = stripe_w ?
				min(stripe_w, max_width) : max_width;
			stripe_h = stripe_h ?
				min(stripe_h, max_height) : max_height;
		}
	}

	for (i = 0; i < binary_nr; i++) {
		struct imgu_fw_info *bi = &css->fwp->binary_header[i];

		name = (void*)css->fwp + bi->blob.prog_name_offset;

		/* Check that binary supports memory-to-memory processing */
		if (bi->info.isp.sp.input.source !=
		    IMGU_ABI_BINARY_INPUT_SOURCE_MEMORY)
			continue;

		/* Check that binary supports raw10 input */
		if (!bi->info.isp.sp.enable.input_feeder &&
		    !bi->info.isp.sp.enable.input_raw)
			continue;

		/* Check binary mode */
		if (bi->info.isp.sp.pipeline.mode != binary_mode)
			continue;

		/* Since input is RGGB bayer, need to process colors */
		if (bi->info.isp.sp.enable.luma_only)
			continue;

		if (in->width < bi->info.isp.sp.input.min_width ||
		    in->width > bi->info.isp.sp.input.max_width ||
		    in->height < bi->info.isp.sp.input.min_height ||
		    in->height > bi->info.isp.sp.input.max_height)
			continue;

		if (ipu3_css_queue_enabled(&queue[IPU3_CSS_QUEUE_OUT])) {
			if (bi->info.isp.num_output_pins <= 0)
				continue;
			for (j = 0; j < bi->info.isp.num_output_formats; j++)
				if (bi->info.isp.output_formats[j] ==
						queue[IPU3_CSS_QUEUE_OUT].
						css_fmt->frame_format)
					break;
			if (j >= bi->info.isp.num_output_formats)
				continue;

			if (out->width < bi->info.isp.sp.output.min_width ||
			    out->width > bi->info.isp.sp.output.max_width ||
			    out->height < bi->info.isp.sp.output.min_height ||
			    out->height > bi->info.isp.sp.output.max_height)
				continue;

			if (out->width > bi->info.isp.sp.internal.max_width ||
			    out->height > bi->info.isp.sp.internal.max_height)
				continue;

			/* Skip stripe binary if not necessary. */
			if ((out->width <= stripe_w &&
			    out->height <= stripe_h) &&
			    bi->info.isp.sp.iterator.num_stripes > 1)
				continue;
		}

		if (ipu3_css_queue_enabled(&queue[IPU3_CSS_QUEUE_VF])) {
			if (bi->info.isp.num_output_pins <= 1)
				continue;
			for (j = 0; j < bi->info.isp.num_output_formats; j++)
				if (bi->info.isp.output_formats[j] ==
						queue[IPU3_CSS_QUEUE_VF].
						css_fmt->frame_format)
					break;
			if (j >= bi->info.isp.num_output_formats)
				continue;

			if (vf->width < bi->info.isp.sp.output.min_width ||
			    vf->width > bi->info.isp.sp.output.max_width ||
			    vf->height < bi->info.isp.sp.output.min_height ||
			    vf->height > bi->info.isp.sp.output.max_height)
				continue;

			/* Skip stripe binary if not necessary. */
			if (!ipu3_css_queue_enabled(
			    &queue[IPU3_CSS_QUEUE_OUT]) &&
			    (vf->width <= stripe_w &&
			    vf->height <= stripe_h) &&
			    bi->info.isp.sp.iterator.num_stripes > 1)
				continue;
		}

		/* All checks passed, select the binary */
		dev_dbg(css->dev, "using binary %s\n", name);
		return i;
	}

	/* Can not find suitable binary for these parameters */
	return -EINVAL;
}

static int ipu3_css_fmt_try_calc(u32 in1, u32 in2, u32 out1, u32 out2,
				 u32 *eff1, u32 *eff2, u32 *bds1, u32 *bds2,
				 bool hor_first)
{
	static const u32 EFF_ALIGN_W = 2;
	static const u32 BDS_ALIGN_W = 4;

	u32 sf;				/* Scale factor */
	u32 f;
	u32 g;
	u32 gran;
	u32 gsf;
	u32 n;

	f = DIV_ROUND_UP(out2, IMGU_BDS_GRANULARITY);
	sf = in2 / f;
	if (hor_first && !IS_ALIGNED(f, 2) && !IS_ALIGNED(sf, 2)) {
		/* Make either f or sf even */
		f++;
		sf = in2 / f;
	}
	*bds2 = f * IMGU_BDS_GRANULARITY;	/* For width, multiple of 4 */
	if (sf < IMGU_BDS_MIN_SF_INV) {
		/* Can not scale upwards, disable scaling */
		*eff1 = *bds1 = out1;
		*eff2 = *bds2 = out2;
	} else {
		/* Calculate effective and bds resolutions */
		*eff2 = f * sf;		/* If this is width, it will be even */

		g = gcd(IMGU_BDS_GRANULARITY, sf);
		gran = IMGU_BDS_GRANULARITY / g;
		gsf = sf / g;
		while (!hor_first &&
		       (!IS_ALIGNED(gsf, EFF_ALIGN_W) ||
		        !IS_ALIGNED(gran, BDS_ALIGN_W))) {
			gsf *= 2;
			gran *= 2;
		}
		/*
		 * Now gsf is even and gran multiple of 4. When these are used
		 * as multiplier to get effective and BDS resolution widths,
		 * respectively, the result will be also even and multiple of 4.
		 */
		n = DIV_ROUND_UP(out1, gran);
		*bds1 = n * gran;
		*eff1 = n * gsf;
	}

	return *eff1 <= in1 && *bds1 >= out1 ? 0 : -EINVAL;
}

/*
 * Check that there is a binary matching requirements. Parameters may be
 * NULL indicating disabled input/output. Return negative if given
 * parameters can not be supported or on error, zero or positive indicating
 * found binary number. May modify the given parameters if not exact match
 * is found.
 */
int ipu3_css_fmt_try(struct ipu3_css *css,
		     struct v4l2_pix_format *fmts[IPU3_CSS_QUEUES],
		     struct v4l2_rect *rects[IPU3_CSS_RECTS])
{
	static const u32 EFF_ALIGN_W = 2;
	static const u32 BDS_ALIGN_W = 4;
	static const u32 OUT_ALIGN_W = 8;
	static const u32 OUT_ALIGN_H = 4;
	static const u32 VF_ALIGN_W  = 2;
	static const unsigned int ENVELOPE_WIDTH = 8;	/* Hard coded for now */
	static const unsigned int ENVELOPE_HEIGHT = 8;
	static const char *qnames[IPU3_CSS_QUEUES] = {
		[IPU3_CSS_QUEUE_IN] = "in",
		[IPU3_CSS_QUEUE_PARAMS]    = "params",
		[IPU3_CSS_QUEUE_OUT] = "out",
		[IPU3_CSS_QUEUE_VF] = "vf",
		[IPU3_CSS_QUEUE_STAT_3A]   = "3a",
		[IPU3_CSS_QUEUE_STAT_DVS]  = "dvs",
		[IPU3_CSS_QUEUE_STAT_LACE] = "lace",
	};
	static const char *rnames[IPU3_CSS_RECTS] = {
		[IPU3_CSS_RECT_EFFECTIVE] = "effective resolution",
		[IPU3_CSS_RECT_BDS]       = "bayer-domain scaled resolution",
		[IPU3_CSS_RECT_ENVELOPE]  = "DVS envelope size",
	};
	struct ipu3_css_queue q[IPU3_CSS_QUEUES];
	struct v4l2_rect r[IPU3_CSS_RECTS] = { };
	struct v4l2_pix_format *const in  = &q[IPU3_CSS_QUEUE_IN].pix_fmt;
	struct v4l2_pix_format *const out = &q[IPU3_CSS_QUEUE_OUT].pix_fmt;
	struct v4l2_pix_format *const vf  = &q[IPU3_CSS_QUEUE_VF].pix_fmt;
	struct v4l2_rect       *const eff = &r[IPU3_CSS_RECT_EFFECTIVE];
	struct v4l2_rect       *const bds = &r[IPU3_CSS_RECT_BDS];
	struct v4l2_rect       *const env = &r[IPU3_CSS_RECT_ENVELOPE];
	int binary, i;

	/* Adjust all formats, get statistics buffer sizes and formats */
	for (i = 0; i < IPU3_CSS_QUEUES; i++) {
			if (fmts[i])
			dev_dbg(css->dev, "%s %s: (%i,%i) fmt 0x%x\n", __func__,
				qnames[i], fmts[i]->width, fmts[i]->height,
					fmts[i]->pixelformat);
			else
			dev_dbg(css->dev, "%s %s: (not set)\n",	__func__,
				qnames[i]);
		if (ipu3_css_queue_init(&q[i], fmts[i],
					IPU3_CSS_QUEUE_TO_FLAGS(i))) {
			dev_notice(css->dev, "can not initialize queue %s\n",
				   qnames[i]);
			return -EINVAL;
		}
	}
	for (i = 0; i < IPU3_CSS_RECTS; i++) {
		if (rects[i]) {
			dev_dbg(css->dev, "%s %s: (%i,%i)\n", __func__,
				rnames[i], rects[i]->width, rects[i]->height);
			r[i].width  = rects[i]->width;
			r[i].height = rects[i]->height;
		} else
			dev_dbg(css->dev, "%s %s: (not set)\n", __func__,
				rnames[i]);
	/* For now, force known good resolutions */
		r[i].left = 0;
		r[i].top  = 0;
	}

	/* Always require one input and vf only if out is also enabled */
	if (!ipu3_css_queue_enabled(&q[IPU3_CSS_QUEUE_IN]) ||
	    (ipu3_css_queue_enabled(&q[IPU3_CSS_QUEUE_VF]) &&
	     !ipu3_css_queue_enabled(&q[IPU3_CSS_QUEUE_OUT]))) {
		dev_notice(css->dev, "required queues are disabled\n");
		return -EINVAL;
	}

	if (!ipu3_css_queue_enabled(&q[IPU3_CSS_QUEUE_OUT])) {
			out->width = in->width;
			out->height = in->height;
	}
	if (eff->width <= 0 || eff->height <= 0) {
		eff->width = in->width;
		eff->height = in->height;
		}
	if (bds->width <= 0 || bds->height <= 0) {
		bds->width = out->width;
		bds->height = out->height;
	}

	env->width  = ENVELOPE_WIDTH;
	env->height = ENVELOPE_HEIGHT;

	in->width   = ipu3_css_adjust(in->width, IPU3_CSS_MAX_RES, 1);
	in->height  = ipu3_css_adjust(in->height, IPU3_CSS_MAX_RES, 1);
	eff->width  = ipu3_css_adjust(eff->width, in->width, EFF_ALIGN_W);
	eff->height = ipu3_css_adjust(eff->height, in->height, 1);
	bds->width  = ipu3_css_adjust(bds->width, eff->width, BDS_ALIGN_W);
	bds->height = ipu3_css_adjust(bds->height, eff->height, 1);
	out->width  = ipu3_css_adjust(out->width, bds->width, OUT_ALIGN_W);
	out->height = ipu3_css_adjust(out->height, bds->height, OUT_ALIGN_H);
	vf->width   = ipu3_css_adjust(vf->width, out->width, VF_ALIGN_W);
	vf->height  = ipu3_css_adjust(vf->height, out->height, 1);
	if (ipu3_css_fmt_try_calc(in->width, in->height, out->width,
		out->height, &eff->width, &eff->height, &bds->width,
		&bds->height, false))
		ipu3_css_fmt_try_calc(in->height, in->width, out->height,
			out->width, &eff->height, &eff->width,
			&bds->height, &bds->width, true);

	binary = ipu3_css_find_binary(css, q, r);

	if (binary < 0) {
		dev_dbg(css->dev, "failed to find suitable binary\n");
		return -EINVAL;
	}

	/* Final adjustment and set back the queried formats */
	for (i = 0; i < IPU3_CSS_QUEUES; i++)
		if (fmts[i]) {
			if (ipu3_css_queue_init(&q[i], &q[i].pix_fmt,
						IPU3_CSS_QUEUE_TO_FLAGS(i))) {
				dev_err(css->dev,
					"final resolution adjustment failed\n");
				return -EINVAL;
			}
			*fmts[i] = q[i].pix_fmt;
		}
	for (i = 0; i < IPU3_CSS_RECTS; i++)
		if (rects[i])
			*rects[i] = r[i];

	dev_dbg(css->dev,
		"in (%u,%u) eff (%u,%u) bds (%u,%u) out (%u,%u) vf (%u,%u)\n",
		in->width, in->height, eff->width, eff->height,
		bds->width, bds->height, out->width, out->height,
		vf->width, vf->height);
	return binary;


}

int ipu3_css_fmt_set(struct ipu3_css *css,
		     struct v4l2_pix_format *fmts[IPU3_CSS_QUEUES],
		     struct v4l2_rect *rects[IPU3_CSS_RECTS])
{
	static const int BYPC = 2;	/* Bytes per component */
	struct imgu_fw_info *bi;
	struct v4l2_rect rect_data[IPU3_CSS_RECTS];
	struct v4l2_rect *all_rects[IPU3_CSS_RECTS];
	int i, j, r;
	unsigned int w, h;
	int size;

	ipu3_css_binary_cleanup(css);
	for (i = 0; i < IPU3_CSS_RECTS; i++) {
		if (rects[i])
			rect_data[i] = *rects[i];
		else
			memset(&rect_data[i], 0, sizeof(rect_data[i]));
		all_rects[i] = &rect_data[i];
	}
	r = ipu3_css_fmt_try(css, fmts, all_rects);
	if (r < 0)
		return r;
	css->current_binary = r;
	bi = &css->fwp->binary_header[r];

	for (i = 0; i < IPU3_CSS_QUEUES; i++)
		if (ipu3_css_queue_init(&css->queue[i], fmts[i],
					IPU3_CSS_QUEUE_TO_FLAGS(i)))
			return -EINVAL;
	for (i = 0; i < IPU3_CSS_RECTS; i++) {
		css->rect[i] = rect_data[i];
		if (rects[i])
			*rects[i] = rect_data[i];
	}

	/* Allocate parameter memory blocks for this binary */

	for (j = IMGU_ABI_PARAM_CLASS_CONFIG; j < IMGU_ABI_PARAM_CLASS_NUM; j++)
		for (i = 0; i < IMGU_ABI_NUM_MEMORIES; i++)
			if (ipu3_css_dma_alloc(css->dev,
			    &css->binary_params_cs[j - 1][i],
			    bi->info.isp.sp.mem_initializers.params[j][i].size))
				goto out_of_memory;

	/* Allocate internal frame buffers */

	/* Reference frames for DVS, FRAME_FORMAT_YUV420_16 */
	css->aux_frames[IPU3_CSS_AUX_FRAME_REF].bytesperpixel = BYPC;
	css->aux_frames[IPU3_CSS_AUX_FRAME_REF].width =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width;
	css->aux_frames[IPU3_CSS_AUX_FRAME_REF].height = h =
	    ALIGN(css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height,
		  IMGU_DVS_BLOCK_H) + 2 * IMGU_GDC_BUF_Y;
	w = ALIGN(css->queue[IPU3_CSS_QUEUE_OUT].width_pad,
		  2 * IPU3_UAPI_ISP_VEC_ELEMS) + 2 * IMGU_GDC_BUF_X;
	css->aux_frames[IPU3_CSS_AUX_FRAME_REF].bytesperline =
	    css->aux_frames[IPU3_CSS_AUX_FRAME_REF].bytesperpixel * w;
	size = w * h * BYPC + (w / 2) * (h / 2) * BYPC * 2;
	for (i = 0; i < IPU3_CSS_AUX_FRAMES; i++)
		if (ipu3_css_dma_alloc(css->dev,
			&css->aux_frames[IPU3_CSS_AUX_FRAME_REF].mem[i], size))
			goto out_of_memory;

	/* TNR frames for temporal noise reduction, FRAME_FORMAT_YUV_LINE */
	css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].bytesperpixel = 1;
	css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].width = w =
	    roundup(css->queue[IPU3_CSS_QUEUE_OUT].width_pad,
		    bi->info.isp.sp.block.block_width *
		    IPU3_UAPI_ISP_VEC_ELEMS);
	css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].height = h =
	    roundup(css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height,
		    bi->info.isp.sp.block.output_block_height);
	css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].bytesperline = w;
	size = w * ALIGN(h * 3 / 2 + 3, 2);	/* +3 for vf_pp prefetch */
	for (i = 0; i < IPU3_CSS_AUX_FRAMES; i++)
		if (ipu3_css_dma_alloc(css->dev,
			&css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].mem[i], size))
			goto out_of_memory;

	return 0;

out_of_memory:
	ipu3_css_binary_cleanup(css);
	return -ENOMEM;
}

/*
 * Queue given buffer to CSS. ipu3_css_buf_prepare() must have been first
 * called for the buffer. May be called from interrupt context.
 * Returns 0 on success, -EBUSY if the buffer queue is full, or some other
 * code on error conditions.
 */
int ipu3_css_buf_queue(struct ipu3_css *css, struct ipu3_css_buffer *b)
{
	static const int thread;
	struct imgu_abi_buffer *abi_buf;
	int r;

	if (!css->streaming)
		return -EPROTO;	/* CSS or buffer in wrong state */

	if (b->queue >= IPU3_CSS_QUEUES || !ipu3_css_queues[b->queue].qid)
		return -EINVAL;

	b->queue_pos =
	    ipu3_css_queue_pos(css, ipu3_css_queues[b->queue].qid, thread);
	if (b->queue_pos >= ARRAY_SIZE(css->abi_buffers[b->queue]))
		return -EIO;
	abi_buf = css->abi_buffers[b->queue][b->queue_pos].vaddr;

	/* Fill struct abi_buffer for firmware */
	memset(abi_buf, 0, sizeof(*abi_buf));

	*((imgu_addr_t *) ((void *)abi_buf +
			   ipu3_css_queues[b->queue].ptr_ofs)) = b->daddr;

	if (b->queue == IPU3_CSS_QUEUE_STAT_3A)
		abi_buf->payload.s3a.data.dmem.s3a_tbl = b->daddr;

	if (b->queue == IPU3_CSS_QUEUE_OUT)
		abi_buf->payload.frame.padded_width =
		    css->queue[IPU3_CSS_QUEUE_OUT].width_pad;

	if (b->queue == IPU3_CSS_QUEUE_VF)
		abi_buf->payload.frame.padded_width =
		    css->queue[IPU3_CSS_QUEUE_VF].width_pad;

	clflush_cache_range(abi_buf, sizeof(*abi_buf));

	list_add_tail(&b->list, &css->queue[b->queue].bufs);
	b->state = IPU3_CSS_BUFFER_QUEUED;

	r = ipu3_css_queue_data(css, ipu3_css_queues[b->queue].qid, thread,
				css->abi_buffers[b->queue][b->queue_pos].daddr);
	if (r < 0)
		goto queueing_failed;

	r = ipu3_css_queue_data(css, IMGU_ABI_QUEUE_EVENT_ID, 0,
				IMGU_ABI_EVENT_BUFFER_ENQUEUED(thread,
							       ipu3_css_queues
							       [b->queue].qid));
	if (r < 0)
		goto queueing_failed;

	dev_info(css->dev, "queued buffer %p to queue %i\n", b, b->queue);

	return 0;

queueing_failed:
	b->state = (r == -EBUSY || r == -EAGAIN) ?
	    IPU3_CSS_BUFFER_NEW : IPU3_CSS_BUFFER_FAILED;
	list_del(&b->list);

	return r;
}

/*
 * Get next ready CSS buffer. Returns -EAGAIN in which case the function
 * should be called again, or -EBUSY which means that there are no more
 * buffers available. May be called from interrupt context.
 */
struct ipu3_css_buffer *ipu3_css_buf_dequeue(struct ipu3_css *css)
{
	static const int thread;
	static const unsigned char evtype_to_queue[] = {
		[IMGU_ABI_EVTTYPE_INPUT_FRAME_DONE] = IPU3_CSS_QUEUE_IN,
		[IMGU_ABI_EVTTYPE_OUT_FRAME_DONE] = IPU3_CSS_QUEUE_OUT,
		[IMGU_ABI_EVTTYPE_VF_OUT_FRAME_DONE] = IPU3_CSS_QUEUE_VF,
		[IMGU_ABI_EVTTYPE_3A_STATS_DONE] = IPU3_CSS_QUEUE_STAT_3A,
		[IMGU_ABI_EVTTYPE_DIS_STATS_DONE] = IPU3_CSS_QUEUE_STAT_DVS,
		[IMGU_ABI_EVTTYPE_LACE_STATS_DONE] = IPU3_CSS_QUEUE_STAT_LACE,
	};
	struct ipu3_css_buffer *b = ERR_PTR(-EAGAIN);
	u32 event, daddr;
	int evtype, pipe, pipeid, queue, qid, r;

	if (!css->streaming)
		return ERR_PTR(-EPROTO);

	r = ipu3_css_dequeue_data(css, IMGU_ABI_QUEUE_EVENT_ID, &event);
	if (r < 0)
		return ERR_PTR(r);

	evtype = (event & IMGU_ABI_EVTTYPE_EVENT_MASK) >>
	    IMGU_ABI_EVTTYPE_EVENT_SHIFT;

	switch (evtype) {
	case IMGU_ABI_EVTTYPE_OUT_FRAME_DONE:
	case IMGU_ABI_EVTTYPE_VF_OUT_FRAME_DONE:
	case IMGU_ABI_EVTTYPE_3A_STATS_DONE:
	case IMGU_ABI_EVTTYPE_DIS_STATS_DONE:
	case IMGU_ABI_EVTTYPE_INPUT_FRAME_DONE:
	case IMGU_ABI_EVTTYPE_LACE_STATS_DONE:
		pipe = (event & IMGU_ABI_EVTTYPE_PIPE_MASK) >>
		    IMGU_ABI_EVTTYPE_PIPE_SHIFT;
		pipeid = (event & IMGU_ABI_EVTTYPE_PIPEID_MASK) >>
		    IMGU_ABI_EVTTYPE_PIPEID_SHIFT;
		queue = evtype_to_queue[evtype];
		qid = ipu3_css_queues[queue].qid;

		if (qid >= IMGU_ABI_QUEUE_NUM) {
			dev_err(css->dev, "Invalid qid: %i\n", qid);
			return ERR_PTR(-EIO);
		}

		dev_info(css->dev,
			 "event: buffer done 0x%x queue %i pipe %i pipeid %i\n",
			 event, queue, pipe, pipeid);

		r = ipu3_css_dequeue_data(css, qid, &daddr);
		if (r < 0) {
			dev_err(css->dev, "failed to dequeue buffer\n");
			/* Force real error, not -EBUSY */
			return ERR_PTR(-EIO);
		}

		r = ipu3_css_queue_data(css, IMGU_ABI_QUEUE_EVENT_ID, thread,
					IMGU_ABI_EVENT_BUFFER_DEQUEUED(qid));
		if (r < 0) {
			dev_err(css->dev, "failed to queue event\n");
			return ERR_PTR(-EIO);
		}

		if (list_empty(&css->queue[queue].bufs)) {
			dev_err(css->dev, "event on empty queue\n");
			return ERR_PTR(-EIO);
		}
		b = list_first_entry(&css->queue[queue].bufs,
				     struct ipu3_css_buffer, list);
		if (queue != b->queue ||
		    daddr != css->abi_buffers[b->queue][b->queue_pos].daddr) {
			dev_err(css->dev, "dequeued bad buffer 0x%x\n", daddr);
			return ERR_PTR(-EIO);
		}
		b->state = IPU3_CSS_BUFFER_DONE;
		list_del(&b->list);
		break;
	case IMGU_ABI_EVTTYPE_PIPELINE_DONE:
		dev_info(css->dev, "event: pipeline done 0x%x for frame %lu\n",
			 event, css->frame);
		css->frame++;
		break;
	case IMGU_ABI_EVTTYPE_TIMER:
		r = ipu3_css_dequeue_data(css, IMGU_ABI_QUEUE_EVENT_ID, &event);
		if (r < 0)
			return ERR_PTR(r);

		if ((event & IMGU_ABI_EVTTYPE_EVENT_MASK) >>
		    IMGU_ABI_EVTTYPE_EVENT_SHIFT == IMGU_ABI_EVTTYPE_TIMER)
			dev_dbg(css->dev, "event: timer\n");
		else
			dev_warn(css->dev, "half of timer event missing\n");
		break;
	case IMGU_ABI_EVTTYPE_FW_WARNING:
		dev_warn(css->dev, "event: firmware warning 0x%x\n", event);
		break;
	case IMGU_ABI_EVTTYPE_FW_ASSERT:
		dev_err(css->dev,
			"event: firmware assert 0x%x module_id %i line_no %i\n",
			event,
			(event & IMGU_ABI_EVTTYPE_MODULEID_MASK) >>
			IMGU_ABI_EVTTYPE_MODULEID_SHIFT,
			swab16((event & IMGU_ABI_EVTTYPE_LINENO_MASK) >>
			       IMGU_ABI_EVTTYPE_LINENO_SHIFT));
		break;
	default:
		dev_warn(css->dev, "received unknown event 0x%x\n", event);
	}

	return b;
}

/*
 * Configure `acc' parameters. `acc_old' contains the old values (or is NULL)
 * and `acc_user' contains new prospective values. `use' contains flags
 * telling which fields to take from the old values (or generate if it is NULL)
 * and which to take from the new user values.
 */
static int ipu3_css_cfg_acc(struct ipu3_css *css, struct ipu3_uapi_flags *use,
			    struct ipu3_uapi_acc_param *acc,
			    struct ipu3_uapi_acc_param *acc_old,
			    struct ipu3_uapi_acc_param *acc_user)
{
	const struct imgu_fw_info *bi =
	    &css->fwp->binary_header[css->current_binary];
	const unsigned int stripes = bi->info.isp.sp.iterator.num_stripes;
	const int pipe = 0;
	struct ipu3_css_scaler_info scaler_luma;
	struct ipu3_css_scaler_info scaler_chroma;
	const unsigned int tnr_frame_width =
	    css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].bytesperline /
	    css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].bytesperpixel;
	const struct ipu3_css_bds_config *cfg_bds;
	unsigned int bds_ds;
	unsigned int ofs_x, ofs_y;
	int min_overlap;
	int i, s, f;

	memset(acc, 0, sizeof(*acc));

	/* acc_param: osys_config */

	if (ipu3_css_osys_calc(css, stripes, &acc->osys,
			       &scaler_luma, &scaler_chroma,
			       acc->stripe.block_stripes))
		return -EINVAL;

	/* acc_param: stripe data */

	/*
	 * for the striped case the approach is as follows:
	 * 1. down-scaled stripes are calculated - with 128 overlap
	 *    (this is the main limiter therefore it's first)
	 * 2. input stripes are derived by up-scaling the down-scaled stripes
	 *    (there are no alignment requirements on input stripes)
	 * 3. output stripes are derived from down-scaled stripes too
	 */

	f = IPU3_UAPI_ISP_VEC_ELEMS * 2;

	acc->stripe.num_of_stripes = stripes;
	acc->stripe.input_frame.width =
	    css->queue[IPU3_CSS_QUEUE_IN].pix_fmt.width;
	acc->stripe.input_frame.height =
	    css->queue[IPU3_CSS_QUEUE_IN].pix_fmt.height;
	acc->stripe.input_frame.bayer_order =
	    css->queue[IPU3_CSS_QUEUE_IN].css_fmt->bayer_order;

	for (s = 0; s < stripes; s++)
		acc->stripe.bds_out_stripes[s].height =
					css->rect[IPU3_CSS_RECT_BDS].height;
	acc->stripe.bds_out_stripes[0].offset = 0;
	if (stripes <= 1) {
		acc->stripe.bds_out_stripes[0].width =
		    ALIGN(css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width, f);
	} else {
		/* Image processing is divided into two stripes */
		acc->stripe.bds_out_stripes[0].width =
		    acc->stripe.bds_out_stripes[1].width =
		    (css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width
		     / 2 & ~(f - 1)) + f;
		if ((css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width / f & 1) !=
		    !!(css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width & (f - 1)))
			acc->stripe.bds_out_stripes[0].width += f;
		/* Overlap between stripes is IPU3_UAPI_ISP_VEC_ELEMS * 4 */
		acc->stripe.bds_out_stripes[1].offset =
		    acc->stripe.bds_out_stripes[0].width - 2 * f;
	}

	acc->stripe.effective_stripes[0].height =
				css->rect[IPU3_CSS_RECT_EFFECTIVE].height;
	acc->stripe.effective_stripes[0].offset = 0;
	acc->stripe.bds_out_stripes_no_overlap[0].height =
				css->rect[IPU3_CSS_RECT_BDS].height;
	acc->stripe.bds_out_stripes_no_overlap[0].offset = 0;
	acc->stripe.output_stripes[0].height =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;
	acc->stripe.output_stripes[0].offset = 0;
	if (stripes <= 1) {
		acc->stripe.down_scaled_stripes[0].width =
				css->rect[IPU3_CSS_RECT_BDS].width;
		acc->stripe.down_scaled_stripes[0].height =
				css->rect[IPU3_CSS_RECT_BDS].height;
		acc->stripe.down_scaled_stripes[0].offset = 0;

		acc->stripe.effective_stripes[0].width =
				css->rect[IPU3_CSS_RECT_EFFECTIVE].width;
		acc->stripe.bds_out_stripes_no_overlap[0].width =
			ALIGN(css->rect[IPU3_CSS_RECT_BDS].width, f);

		acc->stripe.output_stripes[0].width =
		    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width;
	} else { /* Two stripes */
		bds_ds = css->rect[IPU3_CSS_RECT_EFFECTIVE].width *
		    IMGU_BDS_GRANULARITY /
			 css->rect[IPU3_CSS_RECT_BDS].width;

		acc->stripe.down_scaled_stripes[0] =
		    acc->stripe.bds_out_stripes[0];
		acc->stripe.down_scaled_stripes[1] =
		    acc->stripe.bds_out_stripes[1];
		if (!IS_ALIGNED(css->rect[IPU3_CSS_RECT_BDS].width, f))
			acc->stripe.down_scaled_stripes[1].width +=
				(css->rect[IPU3_CSS_RECT_BDS].width
			     & (f - 1)) - f;

		acc->stripe.effective_stripes[0].width =
		    acc->stripe.down_scaled_stripes[0].width
		    * bds_ds / IMGU_BDS_GRANULARITY;
		acc->stripe.effective_stripes[1].width =
		    acc->stripe.down_scaled_stripes[1].width
		    * bds_ds / IMGU_BDS_GRANULARITY;
		acc->stripe.effective_stripes[1].height =
			css->rect[IPU3_CSS_RECT_EFFECTIVE].height;
		acc->stripe.effective_stripes[1].offset =
		    acc->stripe.down_scaled_stripes[1].offset
		    * bds_ds / IMGU_BDS_GRANULARITY;

		acc->stripe.bds_out_stripes_no_overlap[0].width =
		    acc->stripe.bds_out_stripes_no_overlap[1].offset =
			ALIGN(css->rect[IPU3_CSS_RECT_BDS].width, 2 * f) / 2;
		acc->stripe.bds_out_stripes_no_overlap[1].width =
			DIV_ROUND_UP(css->rect[IPU3_CSS_RECT_BDS].width, f)
			/ 2 * f;
		acc->stripe.bds_out_stripes_no_overlap[1].height =
			css->rect[IPU3_CSS_RECT_BDS].height;

		acc->stripe.output_stripes[0].width =
		    acc->stripe.down_scaled_stripes[0].width - f;
		acc->stripe.output_stripes[1].width =
		    acc->stripe.down_scaled_stripes[1].width - f;
		acc->stripe.output_stripes[1].height =
		    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;
		acc->stripe.output_stripes[1].offset =
		    acc->stripe.output_stripes[0].width;
	}

	acc->stripe.output_system_in_frame_width =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width;
	acc->stripe.output_system_in_frame_height =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;

	acc->stripe.effective_frame_width =
				css->rect[IPU3_CSS_RECT_EFFECTIVE].width;
	acc->stripe.bds_frame_width = css->rect[IPU3_CSS_RECT_BDS].width;
	acc->stripe.out_frame_width =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width;
	acc->stripe.out_frame_height =
	    css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height;
	acc->stripe.gdc_in_buffer_width =
	    css->aux_frames[IPU3_CSS_AUX_FRAME_REF].bytesperline /
	    css->aux_frames[IPU3_CSS_AUX_FRAME_REF].bytesperpixel;
	acc->stripe.gdc_in_buffer_height =
	    css->aux_frames[IPU3_CSS_AUX_FRAME_REF].height;
	acc->stripe.gdc_in_buffer_offset_x = IMGU_GDC_BUF_X;
	acc->stripe.gdc_in_buffer_offset_y = IMGU_GDC_BUF_Y;
	acc->stripe.display_frame_width =
	    css->queue[IPU3_CSS_QUEUE_VF].pix_fmt.width;
	acc->stripe.display_frame_height =
	    css->queue[IPU3_CSS_QUEUE_VF].pix_fmt.height;
	acc->stripe.bds_aligned_frame_width =
	    css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].bytesperline /
	    css->aux_frames[IPU3_CSS_AUX_FRAME_TNR].bytesperpixel;
	acc->stripe.half_overlap_vectors = IMGU_STRIPE_FIXED_HALF_OVERLAP;

	/* acc_param: input_feeder_config */

	ofs_x = ((css->queue[IPU3_CSS_QUEUE_IN].pix_fmt.width -
		  css->rect[IPU3_CSS_RECT_EFFECTIVE].width) >> 1) & ~1;
	ofs_x += css->queue[IPU3_CSS_QUEUE_IN].css_fmt->bayer_order ==
	    IPU3_UAPI_BAYER_ORDER_RGGB ||
	    css->queue[IPU3_CSS_QUEUE_IN].css_fmt->bayer_order ==
	    IPU3_UAPI_BAYER_ORDER_GBRG ? 1 : 0;
	ofs_y = ((css->queue[IPU3_CSS_QUEUE_IN].pix_fmt.height -
		  css->rect[IPU3_CSS_RECT_EFFECTIVE].height) >> 1) & ~1;
	ofs_y += css->queue[IPU3_CSS_QUEUE_IN].css_fmt->bayer_order ==
	    IPU3_UAPI_BAYER_ORDER_BGGR ||
	    css->queue[IPU3_CSS_QUEUE_IN].css_fmt->bayer_order ==
	    IPU3_UAPI_BAYER_ORDER_GBRG ? 1 : 0;
	acc->input_feeder.data.row_stride =
	    css->queue[IPU3_CSS_QUEUE_IN].pix_fmt.bytesperline;
	acc->input_feeder.data.start_row_address =
	    ofs_x / IMGU_PIXELS_PER_WORD * IMGU_BYTES_PER_WORD +
	    ofs_y * acc->input_feeder.data.row_stride;
	acc->input_feeder.data.start_pixel = ofs_x % IMGU_PIXELS_PER_WORD;

	acc->input_feeder.data_per_stripe.input_feeder_data[0].data =
	    acc->input_feeder.data;

	ofs_x += acc->stripe.effective_stripes[1].offset;
	acc->input_feeder.data_per_stripe.input_feeder_data[1].data.row_stride =
	    acc->input_feeder.data.row_stride;
	acc->input_feeder.data_per_stripe.input_feeder_data[1].data.
	    start_row_address =
	    ofs_x / IMGU_PIXELS_PER_WORD * IMGU_BYTES_PER_WORD +
	    ofs_y * acc->input_feeder.data.row_stride;
	acc->input_feeder.data_per_stripe.input_feeder_data[1].data.
	    start_pixel = ofs_x % IMGU_PIXELS_PER_WORD;

	/* acc_param: bnr_static_config */

	if (use && use->acc_bnr) {
		/* Take values from user */
		acc->bnr = acc_user->bnr;
	} else if (acc_old) {
		/* Use old value */
		acc->bnr = acc_old->bnr;
	} else {
		/* Calculate from scratch */
		acc->bnr = ipu3_css_bnr_defaults;
	}

	acc->bnr.column_size = tnr_frame_width;
	acc->bnr.opt_center_sqr.x_sqr_reset = sqr(acc->bnr.opt_center.x_reset);
	acc->bnr.opt_center_sqr.y_sqr_reset = sqr(acc->bnr.opt_center.y_reset);

	/* acc_param: bnr_static_config_green_disparity */

	if (use && use->acc_green_disparity) {
		/* Take values from user */
		acc->green_disparity = acc_user->green_disparity;
	} else if (acc_old) {
		/* Use old value */
		acc->green_disparity = acc_old->green_disparity;
	} else {
		/* Calculate from scratch */
		memset(&acc->green_disparity, 0, sizeof(acc->green_disparity));
	}

	/* acc_param: dm_config */

	if (use && use->acc_dm) {
		/* Take values from user */
		acc->dm = acc_user->dm;
	} else if (acc_old) {
		/* Use old value */
		acc->dm = acc_old->dm;
	} else {
		/* Calculate from scratch */
		acc->dm = ipu3_css_dm_defaults;
	}

	acc->dm.frame_width = tnr_frame_width;

	/* acc_param: ccm_mat_config */

	if (use && use->acc_ccm) {
		/* Take values from user */
		acc->ccm = acc_user->ccm;
	} else if (acc_old) {
		/* Use old value */
		acc->ccm = acc_old->ccm;
	} else {
		/* Calculate from scratch */
		acc->ccm = ipu3_css_ccm_defaults;
	}

	/* acc_param: gamma_config */

	if (use && use->acc_gamma) {
		/* Take values from user */
		acc->gamma = acc_user->gamma;
	} else if (acc_old) {
		/* Use old value */
		acc->gamma = acc_old->gamma;
	} else {
		/* Calculate from scratch */
		acc->gamma.gc_ctrl.enable = 1;
		acc->gamma.gc_lut = ipu3_css_gamma_lut;
	}

	/* acc_param: csc_mat_config */

	if (use && use->acc_csc) {
		/* Take values from user */
		acc->csc = acc_user->csc;
	} else if (acc_old) {
		/* Use old value */
		acc->csc = acc_old->csc;
	} else {
		/* Calculate from scratch */
		acc->csc = ipu3_css_csc_defaults;
	}

	/* acc_param: cds_params */

	if (use && use->acc_cds) {
		/* Take values from user */
		acc->cds = acc_user->cds;
	} else if (acc_old) {
		/* Use old value */
		acc->cds = acc_old->cds;
	} else {
		/* Calculate from scratch */
		acc->cds = ipu3_css_cds_defaults;
	}

	/* acc_param: shd_config */

	if (use && use->acc_shd) {
		/* Take values from user */
		acc->shd.shd = acc_user->shd.shd;
		acc->shd.shd_lut = acc_user->shd.shd_lut;
	} else if (acc_old) {
		/* Use old value */
		acc->shd.shd = acc_old->shd.shd;
		acc->shd.shd_lut = acc_old->shd.shd_lut;
	} else {
		/* Calculate from scratch */
		acc->shd.shd = ipu3_css_shd_defaults;
		memset(&acc->shd.shd_lut, 0, sizeof(acc->shd.shd_lut));
	}

	if (acc->shd.shd.grid.width <= 0)
		return -EINVAL;

	acc->shd.shd.grid.grid_height_per_slice =
	    IPU3_UAPI_SHD_MAX_CELLS_PER_SET / acc->shd.shd.grid.width;

	if (acc->shd.shd.grid.grid_height_per_slice <= 0)
		return -EINVAL;

	acc->shd.shd.general.init_set_vrt_offst_ul =
	    (-acc->shd.shd.grid.y_start >>
	     acc->shd.shd.grid.block_height_log2) %
	    acc->shd.shd.grid.grid_height_per_slice;

	if (ipu3_css_shd_ops_calc(&acc->shd.shd_ops, &acc->shd.shd.grid,
				  css->rect[IPU3_CSS_RECT_BDS].height))
		return -EINVAL;

	/* acc_param: dvs_stat_config */

	acc->dvs_stat.cfg.gbl_cfg.kappa = IMGU_DVSSTAT_DEFAULT_KAPPA;
	acc->dvs_stat.cfg.gbl_cfg.match_shift = 0;
	acc->dvs_stat.cfg.gbl_cfg.ybin_mode = 0;

	/*
	 * Find some default block parameters for each of the three levels.
	 * HW restrictions (for each level):
	 * - block_w, block_h = 16 ... 254 / 128 / 64 and even
	 * - hor_blocks <= 12 / 11 / 9
	 * - hor_blocks * ver_blocks <= 84 / 66 / 45
	 * - sum of horizontal blocks from each stripe equals total hor blocks
	 */
	for (i = 0; i < IPU3_UAPI_DVS_STAT_LEVELS; i++) {
		static const unsigned int max_block_size[] = { 254, 128, 64 };
		static const unsigned int max_hor_blocks[] = { 12, 11, 9 };
		static const unsigned int max_tot_blocks[] = { 84, 66, 45 };

		unsigned int bin = i + 1;
		unsigned int frame_w =
		    (css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width >> bin) -
		    2 * IMGU_DVSSTAT_DEFAULT_START;
		unsigned int frame_h =
		    (css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height >> bin) -
		    2 * IMGU_DVSSTAT_DEFAULT_START;
		unsigned int block_w = ALIGN(max_block_size[i] / 2, 2);
		unsigned int block_h = block_w;
		unsigned int hor_blocks =
		    clamp_t(unsigned int, frame_w / block_w, 1,
			    max_hor_blocks[i]);
		unsigned int ver_blocks =
		    max_t(unsigned int, frame_h / block_h, 1);

		if (hor_blocks * ver_blocks > max_tot_blocks[i])
			ver_blocks = max_tot_blocks[i] / hor_blocks;
		if (ver_blocks <= 0)
			return -EINVAL;

		acc->dvs_stat.cfg.grd_config[i].grid_width = hor_blocks;
		acc->dvs_stat.cfg.grd_config[i].grid_height = ver_blocks;
		acc->dvs_stat.cfg.grd_config[i].block_width = block_w;
		acc->dvs_stat.cfg.grd_config[i].block_height = block_h;
		acc->dvs_stat.cfg.grd_config[i].x_start =
		    IMGU_DVSSTAT_DEFAULT_START;
		acc->dvs_stat.cfg.grd_config[i].y_start =
		    IMGU_DVSSTAT_DEFAULT_START;
		acc->dvs_stat.cfg.grd_config[i].enable = 1;
		acc->dvs_stat.cfg.grd_config[i].x_end =
		    acc->dvs_stat.cfg.grd_config[i].x_start +
		    hor_blocks * block_w - 1;
		acc->dvs_stat.cfg.grd_config[i].y_end =
		    acc->dvs_stat.cfg.grd_config[i].y_start +
		    ver_blocks * block_h - 1;

		acc->dvs_stat.cfg.fe_roi_cfg[i].x_start =
		    IMGU_DVSSTAT_FE_ROI_START;
		acc->dvs_stat.cfg.fe_roi_cfg[i].y_start =
		    IMGU_DVSSTAT_FE_ROI_START;
		acc->dvs_stat.cfg.fe_roi_cfg[i].x_end =
		    acc->dvs_stat.cfg.grd_config[i].block_width -
		    IMGU_DVSSTAT_FE_ROI_END_MARGIN;
		acc->dvs_stat.cfg.fe_roi_cfg[i].y_end =
		    acc->dvs_stat.cfg.grd_config[i].block_height -
		    IMGU_DVSSTAT_FE_ROI_END_MARGIN;
	}

	for (s = 0; s < stripes; s++)
		acc->dvs_stat.stripe.stripe_cfg[s] = acc->dvs_stat.cfg;

	if (stripes > 1) {
		for (i = 0; i < IPU3_UAPI_DVS_STAT_LEVELS; i++) {
			unsigned int bin = i + 1;

			acc->dvs_stat.stripe.stripe_cfg[0].grd_config[i].
			    grid_width =
			    DIV_ROUND_UP(acc->dvs_stat.cfg.grd_config[i].
					 grid_width, 2);
			acc->dvs_stat.stripe.stripe_cfg[1].grd_config[i].
			    grid_width =
			    acc->dvs_stat.cfg.grd_config[i].grid_width -
			    acc->dvs_stat.stripe.stripe_cfg[0].grd_config[i].
			    grid_width;
			acc->dvs_stat.stripe.stripe_cfg[1].grd_config[i].
			    x_start +=
			    acc->dvs_stat.stripe.stripe_cfg[0].grd_config[i].
			    grid_width *
			    acc->dvs_stat.cfg.grd_config[i].block_width -
			    (acc->stripe.down_scaled_stripes[1].offset >> bin);
			for (s = 0; s < stripes; s++) {
				acc->dvs_stat.stripe.stripe_cfg[s].
				    grd_config[i].x_end =
				    acc->dvs_stat.stripe.stripe_cfg[s].
				    grd_config[i].x_start +
				    acc->dvs_stat.stripe.stripe_cfg[s].
				    grd_config[i].grid_width *
				    acc->dvs_stat.cfg.grd_config[i].
				    block_width - 1;
			}
		}
	}

	for (s = 0; s < stripes; s++)
		acc->dvs_stat.meta_data[s].p_meta_data =
		    css->dvs_meta_data[pipe][s].daddr;

	/* FIXME: calculate operations data here if DVS is enabled */

	/* Disable DVS statistics */
	acc->dvs_stat.operations_data.process_lines_data[0].lines =
				css->rect[IPU3_CSS_RECT_BDS].height;
	acc->dvs_stat.operations_data.process_lines_data[0].cfg_set = 0;
	acc->dvs_stat.operations_data.ops[0].op_type =
	    IMGU_ABI_ACC_OPTYPE_PROCESS_LINES;
	acc->dvs_stat.operations_data.ops[0].op_indicator =
	    IMGU_ABI_ACC_OP_NO_OPS;
	for (i = 0; i < IPU3_UAPI_DVS_STAT_LEVELS; i++)
		acc->dvs_stat.cfg.grd_config[i].enable = 0;

	/* acc_param: lace_stat_config */
	/* acc_param: yuvp1_iefd_config */

	if (use && use->acc_iefd) {
		/* Take values from user */
		acc->iefd = acc_user->iefd;
	} else if (acc_old) {
		/* Use old value */
		acc->iefd = acc_old->iefd;
	} else {
		/* Calculate from scratch */
		acc->iefd = ipu3_css_iefd_defaults;
	}

	/* acc_param: yuvp1_yds_config yds_c0 */

	if (use && use->acc_yds_c0) {
		/* Take values from user */
		acc->yds_c0 = acc_user->yds_c0;
	} else if (acc_old) {
		/* Use old value */
		acc->yds_c0 = acc_old->yds_c0;
	} else {
		/* Calculate from scratch */
		acc->yds_c0 = ipu3_css_yds_defaults;
	}

	/* acc_param: yuvp1_chnr_config chnr_c0 */

	if (use && use->acc_chnr_c0) {
		/* Take values from user */
		acc->chnr_c0 = acc_user->chnr_c0;
	} else if (acc_old) {
		/* Use old value */
		acc->chnr_c0 = acc_old->chnr_c0;
	} else {
		/* Calculate from scratch */
		acc->chnr_c0 = ipu3_css_chnr_defaults;
	}

	/* acc_param: yuvp1_y_ee_nr_config */

	if (use && use->acc_y_ee_nr) {
		/* Take values from user */
		acc->y_ee_nr = acc_user->y_ee_nr;
	} else if (acc_old) {
		/* Use old value */
		acc->y_ee_nr = acc_old->y_ee_nr;
	} else {
		/* Calculate from scratch */
		acc->y_ee_nr = ipu3_css_y_ee_nr_defaults;
	}

	/* acc_param: yuvp1_yds_config yds */

	if (use && use->acc_yds) {
		/* Take values from user */
		acc->yds = acc_user->yds;
	} else if (acc_old) {
		/* Use old value */
		acc->yds = acc_old->yds;
	} else {
		/* Calculate from scratch */
		acc->yds = ipu3_css_yds_defaults;
	}

	/* acc_param: yuvp1_chnr_config chnr */

	if (use && use->acc_chnr) {
		/* Take values from user */
		acc->chnr = acc_user->chnr;
	} else if (acc_old) {
		/* Use old value */
		acc->chnr = acc_old->chnr;
	} else {
		/* Calculate from scratch */
		acc->chnr = ipu3_css_chnr_defaults;
	}

	/* acc_param: yuvp2_y_tm_lut_static_config */

	for (i = 0; i < IPU3_UAPI_YUVP2_YTM_LUT_ENTRIES; i++)
		acc->ytm.entries[i] = i * 32;
	acc->ytm.enable = 0;	/* Always disabled on IPU3 */

	/* acc_param: yuvp1_yds_config yds2 */

	if (use && use->acc_yds2) {
		/* Take values from user */
		acc->yds2 = acc_user->yds2;
	} else if (acc_old) {
		/* Use old value */
		acc->yds2 = acc_old->yds2;
	} else {
		/* Calculate from scratch */
		acc->yds2 = ipu3_css_yds_defaults;
	}

	/* acc_param: yuvp2_tcc_static_config */

	if (use && use->acc_tcc) {
		/* Take values from user */
		acc->tcc = acc_user->tcc;
	} else if (acc_old) {
		/* Use old value */
		acc->tcc = acc_old->tcc;
	} else {
		/* Calculate from scratch */
		memset(&acc->tcc, 0, sizeof(acc->tcc));

		acc->tcc.gen_control.en = 1;
		acc->tcc.gen_control.blend_shift = 3;
		acc->tcc.gen_control.gain_according_to_y_only = 1;
		acc->tcc.gen_control.gamma = 8;
		acc->tcc.gen_control.delta = 0;

		for (i = 0; i < IPU3_UAPI_YUVP2_TCC_MACC_TABLE_ELEMENTS; i++) {
			acc->tcc.macc_table.entries[i].a = 1024;
			acc->tcc.macc_table.entries[i].b = 0;
			acc->tcc.macc_table.entries[i].c = 0;
			acc->tcc.macc_table.entries[i].d = 1024;
		}

		acc->tcc.inv_y_lut.entries[6] = 1023;
		for (i = 7; i < IPU3_UAPI_YUVP2_TCC_INV_Y_LUT_ELEMENTS; i++)
			acc->tcc.inv_y_lut.entries[i] = 1024 >> (i - 6);

		acc->tcc.gain_pcwl = ipu3_css_tcc_gain_pcwl_lut;
		acc->tcc.r_sqr_lut = ipu3_css_tcc_r_sqr_lut;
	}

	/* acc_param: dpc_config */

	if (use && use->acc_dpc)
		return -EINVAL;	/* Not supported yet */

	/* Just disable by default */
	memset(&acc->dpc, 0, sizeof(acc->dpc));

	/* acc_param: bds_config */

	bds_ds = (css->rect[IPU3_CSS_RECT_EFFECTIVE].height *
		  IMGU_BDS_GRANULARITY) / css->rect[IPU3_CSS_RECT_BDS].height;
	if (bds_ds < IMGU_BDS_MIN_SF_INV ||
	    bds_ds - IMGU_BDS_MIN_SF_INV >= ARRAY_SIZE(ipu3_css_bds_configs))
		return -EINVAL;

	cfg_bds = &ipu3_css_bds_configs[bds_ds - IMGU_BDS_MIN_SF_INV];
	acc->bds.hor.hor_ctrl1.hor_crop_en = 0;
	acc->bds.hor.hor_ctrl1.hor_crop_start = 0;
	acc->bds.hor.hor_ctrl1.hor_crop_end = 0;
	acc->bds.hor.hor_ctrl0.sample_patrn_length =
	    cfg_bds->sample_patrn_length;
	acc->bds.hor.hor_ctrl0.hor_ds_en = cfg_bds->hor_ds_en;
	acc->bds.hor.hor_ctrl0.min_clip_val = IMGU_BDS_MIN_CLIP_VAL;
	acc->bds.hor.hor_ctrl0.max_clip_val = IMGU_BDS_MAX_CLIP_VAL;
	acc->bds.hor.hor_ctrl0.out_frame_width =
					css->rect[IPU3_CSS_RECT_BDS].width;
	acc->bds.hor.hor_ptrn_arr = cfg_bds->ptrn_arr;
	acc->bds.hor.hor_phase_arr = cfg_bds->hor_phase_arr;
	acc->bds.hor.hor_ctrl2.input_frame_height =
				css->rect[IPU3_CSS_RECT_EFFECTIVE].height;
	acc->bds.ver.ver_ctrl0.min_clip_val = IMGU_BDS_MIN_CLIP_VAL;
	acc->bds.ver.ver_ctrl0.max_clip_val = IMGU_BDS_MAX_CLIP_VAL;
	acc->bds.ver.ver_ctrl0.sample_patrn_length =
	    cfg_bds->sample_patrn_length;
	acc->bds.ver.ver_ctrl0.ver_ds_en = cfg_bds->ver_ds_en;
	acc->bds.ver.ver_ptrn_arr = cfg_bds->ptrn_arr;
	acc->bds.ver.ver_phase_arr = cfg_bds->ver_phase_arr;
	acc->bds.ver.ver_ctrl1.out_frame_width =
					css->rect[IPU3_CSS_RECT_BDS].width;
	acc->bds.ver.ver_ctrl1.out_frame_height =
					css->rect[IPU3_CSS_RECT_BDS].height;
	for (s = 0; s < stripes; s++) {
		acc->bds.per_stripe.aligned_data[s].data.crop.hor_crop_en = 0;
		acc->bds.per_stripe.aligned_data[s].data.crop.hor_crop_start =
		    0;
		acc->bds.per_stripe.aligned_data[s].data.crop.hor_crop_end = 0;
		acc->bds.per_stripe.aligned_data[s].data.hor_ctrl0 =
		    acc->bds.hor.hor_ctrl0;
		acc->bds.per_stripe.aligned_data[s].data.hor_ctrl0.
		    out_frame_width =
		    acc->bds.per_stripe.aligned_data[s].data.ver_ctrl1.
		    out_frame_width = acc->stripe.down_scaled_stripes[s].width;
		acc->bds.per_stripe.aligned_data[s].data.ver_ctrl1.
		    out_frame_height =
			css->rect[IPU3_CSS_RECT_BDS].height;
	}
	acc->bds.enabled = cfg_bds->hor_ds_en || cfg_bds->ver_ds_en;

	/* acc_param: anr_config */

	if (use && use->acc_anr) {
		/* Take values from user */
		acc->anr = acc_user->anr;
	} else if (acc_old) {
		/* Use old value */
		acc->anr = acc_old->anr;
	} else {
		/* Calculate from scratch */
		acc->anr = ipu3_css_anr_defaults;
	}

	/* Always enabled */
	acc->anr.search.enable = acc->anr.transform.enable
				= acc->anr.tile2strm.enable = 1;

	acc->anr.search.frame_width =
	    acc->anr.stitch.frame_width =
	    acc->anr.tile2strm.frame_width =
				ALIGN(css->rect[IPU3_CSS_RECT_BDS].width,
		  IMGU_ISP_VMEM_ALIGN);
	acc->anr.search.frame_height =
	    acc->anr.stitch.frame_height =
	acc->anr.tile2strm.frame_height =
		css->rect[IPU3_CSS_RECT_BDS].height;
	if (acc->anr.transform.xreset > IPU3_UAPI_ANR_MAX_XRESET -
				ALIGN((int)css->rect[IPU3_CSS_RECT_BDS].width,
		  IMGU_ISP_VMEM_ALIGN))
		acc->anr.transform.xreset = IPU3_UAPI_ANR_MAX_XRESET -
				ALIGN(css->rect[IPU3_CSS_RECT_BDS].width,
			  IMGU_ISP_VMEM_ALIGN);

	/* acc_param: awb_fr_config */

	if (use && use->acc_awb_fr) {
		/* Take values from user */
		acc->awb_fr.config = acc_user->awb_fr.config;
	} else if (acc_old) {
		/* Use old value */
		acc->awb_fr.config = acc_old->awb_fr.config;
	} else {
		/* Set from scratch */
		acc->awb_fr.config = ipu3_css_awb_fr_defaults;
	}

	ipu3_css_grid_end_calc(&acc->awb_fr.config.grid_cfg);

	if (acc->awb_fr.config.grid_cfg.width <= 0)
		return -EINVAL;

	acc->awb_fr.config.grid_cfg.height_per_slice =
	    IPU3_ABI_AWB_FR_MAX_CELLS_PER_SET /
	    acc->awb_fr.config.grid_cfg.width;

	min_overlap = 10;

	for (s = 0; s < stripes; s++)
		acc->awb_fr.stripes[s] = acc->awb_fr.config;

	if (acc->awb_fr.config.grid_cfg.x_start >=
	    acc->stripe.down_scaled_stripes[1].offset + min_overlap) {
		/* Enable only for rightmost stripe, disable left */
		acc->awb_fr.stripes[0].grid_cfg.y_start &=
		    ~IPU3_UAPI_GRID_Y_START_EN;
	} else if (acc->awb_fr.config.grid_cfg.x_end <=
		   acc->stripe.bds_out_stripes[0].width - min_overlap) {
		/* Enable only for leftmost stripe, disable right */
		acc->awb_fr.stripes[1].grid_cfg.y_start &=
		    ~IPU3_UAPI_GRID_Y_START_EN;
	} else {
		/* Enable for both stripes */

		acc->awb_fr.stripes[0].grid_cfg.width =
		    (acc->stripe.bds_out_stripes[0].width - min_overlap
		     - acc->awb_fr.config.grid_cfg.x_start + 1) >>
		    acc->awb_fr.config.grid_cfg.block_width_log2;
		acc->awb_fr.stripes[1].grid_cfg.width =
		    acc->awb_fr.config.grid_cfg.width -
		    acc->awb_fr.stripes[0].grid_cfg.width;

		acc->awb_fr.stripes[0].grid_cfg.x_end =
		    ipu3_css_grid_end(acc->awb_fr.stripes[0].grid_cfg.x_start,
				      acc->awb_fr.stripes[0].grid_cfg.width,
				      acc->awb_fr.stripes[0].grid_cfg.
				      block_width_log2);

		acc->awb_fr.stripes[1].grid_cfg.x_start =
		    (acc->awb_fr.stripes[0].grid_cfg.x_end + 1 -
		     acc->stripe.down_scaled_stripes[1].offset) &
		    IPU3_UAPI_GRID_START_MASK;

		acc->awb_fr.stripes[1].grid_cfg.x_end =
		    ipu3_css_grid_end(acc->awb_fr.stripes[1].grid_cfg.x_start,
				      acc->awb_fr.stripes[1].grid_cfg.width,
				      acc->awb_fr.stripes[1].grid_cfg.
				      block_width_log2);

		/*
		 * To reduce complexity of debubbling and loading
		 * statistics fix grid_height_per_slice to 1 for both
		 * stripes.
		 */
		for (s = 0; s < stripes; s++)
			acc->awb_fr.stripes[s].grid_cfg.height_per_slice = 1;
	}

	if (ipu3_css_awb_fr_ops_calc(css, &acc->awb_fr))
		return -EINVAL;

	/* acc_param: ae_config */

	if (use && use->acc_ae) {
		/* Take values from user */
		acc->ae.grid_cfg = acc_user->ae.grid_cfg;
		acc->ae.ae_ccm = acc_user->ae.ae_ccm;
		for (i = 0; i < IPU3_UAPI_AE_WEIGHTS; i++)
			acc->ae.weights[i] = acc_user->ae.weights[i];
	} else if (acc_old) {
		/* Use old value */
		acc->ae.grid_cfg = acc_old->ae.grid_cfg;
		acc->ae.ae_ccm = acc_old->ae.ae_ccm;
		for (i = 0; i < IPU3_UAPI_AE_WEIGHTS; i++)
			acc->ae.weights[i] = acc_old->ae.weights[i];
	} else {
		/* Set from scratch */
		static const struct ipu3_uapi_ae_weight_elem
		    weight_def = { 1, 1, 1, 1, 1, 1, 1, 1 };

		acc->ae.grid_cfg = ipu3_css_ae_grid_defaults;
		acc->ae.ae_ccm = ipu3_css_ae_ccm_defaults;
		for (i = 0; i < IPU3_UAPI_AE_WEIGHTS; i++)
			acc->ae.weights[i] = weight_def;
	}

	acc->ae.grid_cfg.x_end = ipu3_css_grid_end(acc->ae.grid_cfg.x_start,
						   acc->ae.grid_cfg.width,
						   acc->ae.grid_cfg.
						   block_width_log2);
	acc->ae.grid_cfg.y_end =
	    ipu3_css_grid_end(acc->ae.grid_cfg.y_start, acc->ae.grid_cfg.height,
			      acc->ae.grid_cfg.block_height_log2);

	for (s = 0; s < stripes; s++)
		acc->ae.stripes[s].grid = acc->ae.grid_cfg;

	if (acc->ae.grid_cfg.x_start >=
	    acc->stripe.down_scaled_stripes[1].offset) {
		/* Enable only for rightmost stripe, disable left */
		acc->ae.stripes[0].grid.ae_en = 0;
	} else if (acc->ae.grid_cfg.x_end <=
		   acc->stripe.bds_out_stripes[0].width) {
		/* Enable only for leftmost stripe, disable right */
		acc->ae.stripes[1].grid.ae_en = 0;
	} else {
		/* Enable for both stripes */

		acc->ae.stripes[0].grid.width =
		    (acc->stripe.bds_out_stripes[0].width -
		     acc->ae.grid_cfg.x_start + 1) >>
		    acc->ae.grid_cfg.block_width_log2;

		acc->ae.stripes[1].grid.width =
		    acc->ae.grid_cfg.width - acc->ae.stripes[0].grid.width;

		acc->ae.stripes[0].grid.x_end =
		    ipu3_css_grid_end(acc->ae.stripes[0].grid.x_start,
				      acc->ae.stripes[0].grid.width,
				      acc->ae.stripes[0].grid.block_width_log2);

		acc->ae.stripes[1].grid.x_start =
		    (acc->ae.stripes[0].grid.x_end + 1 -
		     acc->stripe.down_scaled_stripes[1].offset) &
		    IPU3_UAPI_GRID_START_MASK;

		acc->ae.stripes[1].grid.x_end =
		    ipu3_css_grid_end(acc->ae.stripes[1].grid.x_start,
				      acc->ae.stripes[1].grid.width,
				      acc->ae.stripes[1].grid.block_width_log2);
	}

	/* acc_param: af_config */

	if (use && use->acc_af) {
		/* Take values from user */
		acc->af.config = acc_user->af.config;
	} else if (acc_old) {
		/* Use old value */
		acc->af.config = acc_old->af.config;
	} else {
		/* Set from scratch */
		acc->af.config = ipu3_css_af_defaults;
	}

	ipu3_css_grid_end_calc(&acc->af.config.grid_cfg);

	if (acc->af.config.grid_cfg.width <= 0)
		return -EINVAL;

	acc->af.config.grid_cfg.height_per_slice =
	    IPU3_ABI_AF_MAX_CELLS_PER_SET / acc->af.config.grid_cfg.width;

	min_overlap = 10;
	acc->af.config.frame_size.width =
		ALIGN(css->rect[IPU3_CSS_RECT_BDS].width,
		IMGU_ISP_VMEM_ALIGN);
	acc->af.config.frame_size.height =
		css->rect[IPU3_CSS_RECT_BDS].height;

	if (acc->stripe.bds_out_stripes[0].width <= min_overlap)
		return -EINVAL;

	for (s = 0; s < stripes; s++) {
		acc->af.stripes[s].grid_cfg = acc->af.config.grid_cfg;
		acc->af.stripes[s].frame_size.height =
				css->rect[IPU3_CSS_RECT_BDS].height;
		acc->af.stripes[s].frame_size.width =
		    acc->stripe.bds_out_stripes[s].width;
	}

	if (acc->af.config.grid_cfg.x_start >=
	    acc->stripe.down_scaled_stripes[1].offset + min_overlap) {
		/* Enable only for rightmost stripe, disable left */
		acc->af.stripes[0].grid_cfg.y_start &=
		    ~IPU3_UAPI_GRID_Y_START_EN;
	} else if (acc->af.config.grid_cfg.x_end <=
		   acc->stripe.bds_out_stripes[0].width - min_overlap) {
		/* Enable only for leftmost stripe, disable right */
		acc->af.stripes[1].grid_cfg.y_start &=
		    ~IPU3_UAPI_GRID_Y_START_EN;
	} else {
		/* Enable for both stripes */

		acc->af.stripes[0].grid_cfg.width =
		    (acc->stripe.bds_out_stripes[0].width - min_overlap
		     - acc->af.config.grid_cfg.x_start + 1) >>
		    acc->af.config.grid_cfg.block_width_log2;
		acc->af.stripes[1].grid_cfg.width =
		    acc->af.config.grid_cfg.width -
		    acc->af.stripes[0].grid_cfg.width;

		acc->af.stripes[0].grid_cfg.x_end =
		    ipu3_css_grid_end(acc->af.stripes[0].grid_cfg.x_start,
				      acc->af.stripes[0].grid_cfg.width,
				      acc->af.stripes[0].grid_cfg.
				      block_width_log2);

		acc->af.stripes[1].grid_cfg.x_start =
		    (acc->af.stripes[0].grid_cfg.x_end + 1 -
		     acc->stripe.down_scaled_stripes[1].offset) &
		    IPU3_UAPI_GRID_START_MASK;

		acc->af.stripes[1].grid_cfg.x_end =
		    ipu3_css_grid_end(acc->af.stripes[1].grid_cfg.x_start,
				      acc->af.stripes[1].grid_cfg.width,
				      acc->af.stripes[1].grid_cfg.
				      block_width_log2);

		/*
		 * To reduce complexity of debubbling and loading statistics
		 * fix grid_height_per_slice to 1 for both stripes
		 */
		for (s = 0; s < stripes; s++)
			acc->af.stripes[s].grid_cfg.height_per_slice = 1;
	}

	if (ipu3_css_af_ops_calc(css, &acc->af))
		return -EINVAL;

	/* acc_param: awb_config */

	if (use && use->acc_awb) {
		/* Take values from user */
		acc->awb.config = acc_user->awb.config;
	} else if (acc_old) {
		/* Use old value */
		acc->awb.config = acc_old->awb.config;
	} else {
		/* Set from scratch */
		acc->awb.config = ipu3_css_awb_defaults;
	}

	if (acc->awb.config.grid.width <= 0)
		return -EINVAL;

	acc->awb.config.grid.height_per_slice =
	    IPU3_ABI_AWB_MAX_CELLS_PER_SET / acc->awb.config.grid.width,
	    ipu3_css_grid_end_calc(&acc->awb.config.grid);

	for (s = 0; s < stripes; s++)
		acc->awb.stripes[s] = acc->awb.config;

	if (acc->awb.config.grid.x_start >=
	    acc->stripe.down_scaled_stripes[1].offset + min_overlap) {
		/* Enable only for rightmost stripe, disable left */
		acc->awb.stripes[0].rgbs_thr_b &= ~IPU3_UAPI_AWB_RGBS_THR_B_EN;
	} else if (acc->awb.config.grid.x_end <=
		   acc->stripe.bds_out_stripes[0].width - min_overlap) {
		/* Enable only for leftmost stripe, disable right */
		acc->awb.stripes[1].rgbs_thr_b &= ~IPU3_UAPI_AWB_RGBS_THR_B_EN;
	} else {
		/* Enable for both stripes */

		acc->awb.stripes[0].grid.width =
		    (acc->stripe.bds_out_stripes[0].width -
		     acc->awb.config.grid.x_start + 1) >>
		    acc->awb.config.grid.block_width_log2;
		acc->awb.stripes[1].grid.width =
		    acc->awb.config.grid.width - acc->awb.stripes[0].grid.width;

		acc->awb.stripes[0].grid.x_end =
		    ipu3_css_grid_end(acc->awb.stripes[0].grid.x_start,
				      acc->awb.stripes[0].grid.width,
				      acc->awb.stripes[0].grid.
				      block_width_log2);

		acc->awb.stripes[1].grid.x_start =
		    (acc->awb.stripes[0].grid.x_end + 1 -
		     acc->stripe.down_scaled_stripes[1].offset) &
		    IPU3_UAPI_GRID_START_MASK;

		acc->awb.stripes[1].grid.x_end =
		    ipu3_css_grid_end(acc->awb.stripes[1].grid.x_start,
				      acc->awb.stripes[1].grid.width,
				      acc->awb.stripes[1].grid.
				      block_width_log2);

		/*
		 * To reduce complexity of debubbling and loading statistics
		 * fix grid_height_per_slice to 1 for both stripes
		 */
		for (s = 0; s < stripes; s++)
			acc->awb.stripes[s].grid.height_per_slice = 1;
	}

	if (ipu3_css_awb_ops_calc(css, &acc->awb))
		return -EINVAL;

	clflush_cache_range(acc, sizeof(*acc));

	return 0;
}

/*
 * Fill the indicated structure in `new_binary_params' from the possible
 * sources based on `use_user' flag: if the flag is false, copy from
 * `old_binary_params', or if the flag is true, copy from `user_setting'
 * and return NULL (or error pointer on error).
 * If the flag is false and `old_binary_params' is NULL, return pointer
 * to the structure inside `new_binary_params'. In that case the caller
 * should calculate and fill the structure from scratch.
 */
static void *ipu3_css_cfg_copy(struct ipu3_css *css, bool use_user,
			       void *user_setting, void *old_binary_params,
			       void *new_binary_params,
			       enum imgu_abi_memories m,
			       struct imgu_fw_isp_parameter *par,
			       size_t par_size)
{
	const enum imgu_abi_param_class c = IMGU_ABI_PARAM_CLASS_PARAM;
	void *new_setting = ipu3_css_pipeline_params(css, c, m,
						     par, par_size,
						     new_binary_params);
	void *old_setting;

	if (!new_setting)
		return ERR_PTR(-EPROTO);	/* Corrupted firmware */

	if (use_user) {
		/* Take new user parameters */
		memcpy(new_setting, user_setting, par_size);
	} else if (old_binary_params) {
		/* Take previous value */
		old_setting = ipu3_css_pipeline_params(css, c, m,
						       par, par_size,
						       old_binary_params);
		if (!old_setting)
			return ERR_PTR(-EPROTO);
		memcpy(new_setting, old_setting, par_size);
	} else
		return new_setting;	/* Need to calculate */

	return NULL;		/* Copied from other value */
}

/*
 * Configure VMEM0 parameters (late binding parameters).
 */
static int ipu3_css_cfg_vmem0(struct ipu3_css *css, struct ipu3_uapi_flags *use,
			      void *vmem0, void *vmem0_old,
			      struct ipu3_uapi_params *user)
{
	const struct imgu_fw_info *bi =
	    &css->fwp->binary_header[css->current_binary];
	struct imgu_fw_param_memory_offsets *pofs = (void *)css->fwp +
	    bi->blob.memory_offsets.offsets[IMGU_ABI_PARAM_CLASS_PARAM];

	struct ipu3_uapi_isp_lin_vmem_params *lin_vmem;
	struct ipu3_uapi_isp_tnr3_vmem_params *tnr_vmem;
	struct ipu3_uapi_isp_xnr3_vmem_params *xnr_vmem;

	const enum imgu_abi_param_class c = IMGU_ABI_PARAM_CLASS_PARAM;
	const enum imgu_abi_memories m = IMGU_ABI_MEM_ISP_VMEM0;

	int i;

	/* Configure VMEM0 */

	memset(vmem0, 0, bi->info.isp.sp.mem_initializers.params[c][m].size);

	/* Configure Linearization VMEM0 parameters */

	lin_vmem = ipu3_css_cfg_copy(css, use && use->lin_vmem_params,
				     &user->lin_vmem_params, vmem0_old, vmem0,
				     m, &pofs->vmem.lin, sizeof(*lin_vmem));
	if (!IS_ERR_OR_NULL(lin_vmem)) {
		/* Generate parameter from scratch */
		for (i = 0; i < IPU3_UAPI_LIN_LUT_SIZE; i++) {
			lin_vmem->lin_lutlow_gr[i] = 32 * i;
			lin_vmem->lin_lutlow_r[i] = 32 * i;
			lin_vmem->lin_lutlow_b[i] = 32 * i;
			lin_vmem->lin_lutlow_gb[i] = 32 * i;

			lin_vmem->lin_lutdif_gr[i] = 32;
			lin_vmem->lin_lutdif_r[i] = 32;
			lin_vmem->lin_lutdif_b[i] = 32;
			lin_vmem->lin_lutdif_gb[i] = 32;
		}
	}

	/* Configure TNR3 VMEM parameters */
	if (css->pipe_id == IPU3_CSS_PIPE_ID_VIDEO) {
		tnr_vmem = ipu3_css_cfg_copy(css,
			use && use->tnr3_vmem_params,
			&user->tnr3_vmem_params, vmem0_old, vmem0,
			m, &pofs->vmem.tnr3, sizeof(*tnr_vmem));
		if (!IS_ERR_OR_NULL(tnr_vmem)) {
			/* Generate parameter from scratch */
			for (i = 0; i < IPU3_UAPI_ISP_TNR3_VMEM_LEN; i++)
				tnr_vmem->sigma[i] = 256;
		}
	}
	i = IPU3_UAPI_ISP_TNR3_VMEM_LEN;

	/* Configure XNR3 VMEM parameters */

	xnr_vmem = ipu3_css_cfg_copy(css, use && use->xnr3_vmem_params,
				     &user->xnr3_vmem_params, vmem0_old, vmem0,
				     m, &pofs->vmem.xnr3, sizeof(*xnr_vmem));
	if (!IS_ERR_OR_NULL(xnr_vmem)) {
		xnr_vmem->x[i] = ipu3_css_xnr3_vmem_defaults.x
		    [i % IMGU_XNR3_VMEM_LUT_LEN];
		xnr_vmem->a[i] = ipu3_css_xnr3_vmem_defaults.a
		    [i % IMGU_XNR3_VMEM_LUT_LEN];
		xnr_vmem->b[i] = ipu3_css_xnr3_vmem_defaults.b
		    [i % IMGU_XNR3_VMEM_LUT_LEN];
		xnr_vmem->c[i] = ipu3_css_xnr3_vmem_defaults.c
		    [i % IMGU_XNR3_VMEM_LUT_LEN];
	}

	clflush_cache_range(vmem0,
			    bi->info.isp.sp.mem_initializers.params[c][m].size);

	return IS_ERR(lin_vmem) || IS_ERR(tnr_vmem) || IS_ERR(xnr_vmem) ?
	    -EPROTO : 0;
}

/*
 * Configure DMEM0 parameters (late binding parameters).
 */
static int ipu3_css_cfg_dmem0(struct ipu3_css *css, struct ipu3_uapi_flags *use,
			      void *dmem0, void *dmem0_old,
			      struct ipu3_uapi_params *user)
{
	const struct imgu_fw_info *bi =
	    &css->fwp->binary_header[css->current_binary];
	struct imgu_fw_param_memory_offsets *pofs = (void *)css->fwp +
	    bi->blob.memory_offsets.offsets[IMGU_ABI_PARAM_CLASS_PARAM];

	struct ipu3_uapi_isp_tnr3_params *tnr_dmem = NULL;
	struct ipu3_uapi_isp_xnr3_params *xnr_dmem;

	const enum imgu_abi_param_class c = IMGU_ABI_PARAM_CLASS_PARAM;
	const enum imgu_abi_memories m = IMGU_ABI_MEM_ISP_DMEM0;

	/* Configure DMEM0 */

	memset(dmem0, 0, bi->info.isp.sp.mem_initializers.params[c][m].size);

	/* Configure TNR3 DMEM0 parameters */
	if (css->pipe_id == IPU3_CSS_PIPE_ID_VIDEO) {
		tnr_dmem = ipu3_css_cfg_copy(css,
			use && use->tnr3_dmem_params,
			&user->tnr3_dmem_params, dmem0_old, dmem0,
			m, &pofs->dmem.tnr3, sizeof(*tnr_dmem));
		if (!IS_ERR_OR_NULL(tnr_dmem)) {
			/* Generate parameter from scratch */
			tnr_dmem->knee_y1 = 768;
			tnr_dmem->knee_y2 = 1280;
		}
	}

	/* Configure XNR3 DMEM0 parameters */

	xnr_dmem = ipu3_css_cfg_copy(css, use && use->xnr3_dmem_params,
				     &user->xnr3_dmem_params, dmem0_old, dmem0,
				     m, &pofs->dmem.xnr3, sizeof(*xnr_dmem));
	if (!IS_ERR_OR_NULL(xnr_dmem)) {
		/* Generate parameter from scratch */
		xnr_dmem->alpha.y0 = 2047;
		xnr_dmem->alpha.u0 = 2047;
		xnr_dmem->alpha.v0 = 2047;
	}

	clflush_cache_range(dmem0,
			    bi->info.isp.sp.mem_initializers.params[c][m].size);

	return IS_ERR(tnr_dmem) || IS_ERR(xnr_dmem) ? -EPROTO : 0;
}

/*
 * Get a new set of parameters from pool and initialize them based on
 * the parameters params, gdc, and obgrid. Any of these may be NULL,
 * in which case the previously set parameters are used.
 * If parameters haven't been set previously, initialize from scratch.
 *
 * Return index to css->parameter_set_info which has the newly created
 * parameters or negative value on error.
 */
int ipu3_css_set_parameters(struct ipu3_css *css,
			    struct ipu3_uapi_params *set_params,
			    struct ipu3_uapi_gdc_warp_param *set_gdc,
			    unsigned int gdc_bytes,
			    struct ipu3_uapi_obgrid_param *set_obgrid,
			    unsigned int obgrid_bytes)
{
	static const unsigned int queue_id = IMGU_ABI_QUEUE_A_ID;
	const int stage = 0, thread = 0;
	const struct imgu_fw_info *bi =
	    &css->fwp->binary_header[css->current_binary];
	const int obgrid_size = ipu3_css_fw_obgrid_size(bi);
	const unsigned int stripes = bi->info.isp.sp.iterator.num_stripes ? : 1;
	struct ipu3_uapi_flags *use = set_params ? &set_params->use : NULL;

	/* Destination buffers which are filled here */
	struct imgu_abi_parameter_set_info *param_set;
	struct ipu3_uapi_acc_param *acc = NULL;
	struct ipu3_uapi_gdc_warp_param *gdc = NULL;
	struct ipu3_uapi_obgrid_param *obgrid = NULL;
	void *vmem0 = NULL;
	void *dmem0 = NULL;

	enum imgu_abi_memories m;
	int r = -EBUSY;
	int s;

	if (!css->streaming)
		return -EPROTO;

	if (set_params &&
	    (set_params->fourcc != V4L2_PIX_FMT_IPU3_PARAMS ||
	     set_params->version != cpu_to_le32(0x100)))
		return -EINVAL;

	/*
	 * Check that we can get a new parameter_set_info from the pool.
	 * If this succeeds, then all of the other pool_get() calls below
	 * should also succeed.
	 */
	if (ipu3_css_pool_get(&css->pool.parameter_set_info, css->frame) < 0)
		goto fail_no_put;
	param_set = ipu3_css_pool_last(&css->pool.parameter_set_info, 0)->vaddr;

	/* Get a new acc only if new parameters given, or none yet */
	if (set_params || !ipu3_css_pool_last(&css->pool.acc, 0)->vaddr) {
		if (ipu3_css_pool_get(&css->pool.acc, css->frame) < 0)
			goto fail;
		acc = ipu3_css_pool_last(&css->pool.acc, 0)->vaddr;
	}

	/* Get a new gdc only if a new gdc is given, or none yet */
	if (bi->info.isp.sp.enable.dvs_6axis) {
		if (set_params && !set_params->use.gdc)
			set_gdc = NULL;
		if (set_gdc || !ipu3_css_pool_last(&css->pool.gdc, 0)->vaddr) {
			if (ipu3_css_pool_get(&css->pool.gdc, css->frame) < 0)
				goto fail;
			gdc = ipu3_css_pool_last(&css->pool.gdc, 0)->vaddr;
		}
	}

	/* Get a new obgrid only if a new obgrid is given, or none yet */
	if (set_params && !set_params->use.obgrid)
		set_obgrid = NULL;
	if (set_obgrid && obgrid_bytes < obgrid_size / stripes)
		goto fail;
	if (set_obgrid || (set_params && set_params->use.obgrid_param) ||
	    !ipu3_css_pool_last(&css->pool.obgrid, 0)->vaddr) {
		if (ipu3_css_pool_get(&css->pool.obgrid, css->frame) < 0)
			goto fail;
		obgrid = ipu3_css_pool_last(&css->pool.obgrid, 0)->vaddr;
	}

	/* Get new VMEM0 only if needed, or none yet */
	m = IMGU_ABI_MEM_ISP_VMEM0;
	if (!ipu3_css_pool_last(&css->pool.binary_params_p[m], 0)->vaddr ||
	    (set_params && (set_params->use.lin_vmem_params ||
			    set_params->use.tnr3_vmem_params ||
			    set_params->use.xnr3_vmem_params))) {
		if (ipu3_css_pool_get(&css->pool.binary_params_p[m],
				      css->frame) < 0)
			goto fail;
		vmem0 = ipu3_css_pool_last(&css->pool.binary_params_p[m], 0)
		    ->vaddr;
	}

	/* Get new DMEM0 only if needed, or none yet */
	m = IMGU_ABI_MEM_ISP_DMEM0;
	if (!ipu3_css_pool_last(&css->pool.binary_params_p[m], 0)->vaddr ||
	    (set_params && (set_params->use.tnr3_dmem_params ||
			    set_params->use.xnr3_dmem_params))) {
		if (ipu3_css_pool_get(&css->pool.binary_params_p[m],
				      css->frame) < 0)
			goto fail;
		dmem0 = ipu3_css_pool_last(&css->pool.binary_params_p[m], 0)
		    ->vaddr;
	}

	/* Configure acc parameter cluster */

	if (acc) {
		r = ipu3_css_cfg_acc(css, use, acc,
				     ipu3_css_pool_last(&css->pool.acc,
							1)->vaddr,
				     set_params ? &set_params->
				     acc_param : NULL);
		if (r < 0)
			goto fail;
	}

	/* Configure late binding parameters */

	if (vmem0) {
		m = IMGU_ABI_MEM_ISP_VMEM0;
		r = ipu3_css_cfg_vmem0(css, use, vmem0,
				       ipu3_css_pool_last(&css->pool.
							  binary_params_p[m], 1)
				       ->vaddr, set_params);
		if (r < 0)
			goto fail;
	}

	if (dmem0) {
		m = IMGU_ABI_MEM_ISP_DMEM0;
		r = ipu3_css_cfg_dmem0(css, use, dmem0,
				       ipu3_css_pool_last(&css->pool.
							  binary_params_p[m], 1)
				       ->vaddr, set_params);
		if (r < 0)
			goto fail;
	}

	/* Configure geometric distortion correction table (gdc) */

	if (gdc) {
		ipu3_css_cfg_gdc_table(gdc,
			css->aux_frames[IPU3_CSS_AUX_FRAME_REF].bytesperline /
			css->aux_frames[IPU3_CSS_AUX_FRAME_REF].bytesperpixel,
			css->aux_frames[IPU3_CSS_AUX_FRAME_REF].height,
			css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.width,
			css->queue[IPU3_CSS_QUEUE_OUT].pix_fmt.height);
		clflush_cache_range(gdc, css->pool.gdc.entry[0].param.size);
	}

	/* Configure optical black level grid (obgrid) */

	if (obgrid) {
		if (set_obgrid) {
			for (s = 0; s < stripes; s++)
				memcpy((void *)obgrid +
				       (obgrid_size / stripes) * s, set_obgrid,
				       obgrid_size / stripes);
		} else if (set_params && set_params->use.obgrid_param) {
			for (s = 0; s < obgrid_size / sizeof(*obgrid); s++)
				obgrid[s] = set_params->obgrid_param;
		} else {
			memset(obgrid, 0, obgrid_size);
		}
		clflush_cache_range(obgrid, obgrid_size);
	}

	/* Configure parameter set info, queued to `queue_id' */

	memset(param_set, 0, sizeof(*param_set));

	param_set->mem_map.acc_cluster_params_for_sp =
	    ipu3_css_pool_last(&css->pool.acc, 0)->daddr;

	param_set->mem_map.dvs_6axis_params_y =
	    ipu3_css_pool_last(&css->pool.gdc, 0)->daddr;

	for (s = 0; s < stripes; s++)
		param_set->mem_map.obgrid_tbl[s] =
		    ipu3_css_pool_last(&css->pool.obgrid, 0)->daddr +
		    (obgrid_size / stripes) * s;

	for (m = 0; m < IMGU_ABI_NUM_MEMORIES; m++)
		param_set->mem_map.isp_mem_param[stage][m] =
		    ipu3_css_pool_last(&css->pool.binary_params_p[m], 0)
		    ->daddr;

	clflush_cache_range(param_set, sizeof(*param_set));

	/* Then queue the new parameter buffer */

	r = ipu3_css_queue_data(css, queue_id, thread,
				ipu3_css_pool_last(&css->pool.
						   parameter_set_info,
						   0)->daddr);
	if (r < 0)
		goto fail;

	r = ipu3_css_queue_data(css, IMGU_ABI_QUEUE_EVENT_ID, 0,
				IMGU_ABI_EVENT_BUFFER_ENQUEUED(thread,
							       queue_id));
	if (r < 0)
		goto fail_no_put;

	/* Finally dequeue all old parameter buffers */

	do {
		u32 daddr;

		r = ipu3_css_dequeue_data(css, queue_id, &daddr);
		if (r == -EBUSY)
			break;
		if (r)
			goto fail_no_put;
		r = ipu3_css_queue_data(css, IMGU_ABI_QUEUE_EVENT_ID, thread,
					IMGU_ABI_EVENT_BUFFER_DEQUEUED
					(queue_id));
		if (r < 0) {
			dev_err(css->dev, "failed to queue parameter event\n");
			goto fail_no_put;
		}
	} while (1);

	return 0;

fail:
	/*
	 * A failure, most likely the parameter queue was full.
	 * Return error but continue streaming. User can try submitting new
	 * parameters again later.
	 */

	ipu3_css_pool_put(&css->pool.parameter_set_info);
	if (acc)
		ipu3_css_pool_put(&css->pool.acc);
	if (gdc)
		ipu3_css_pool_put(&css->pool.gdc);
	if (obgrid)
		ipu3_css_pool_put(&css->pool.obgrid);
	if (vmem0)
		ipu3_css_pool_put(&css->pool.
				  binary_params_p[IMGU_ABI_MEM_ISP_VMEM0]);
	if (dmem0)
		ipu3_css_pool_put(&css->pool.
				  binary_params_p[IMGU_ABI_MEM_ISP_DMEM0]);

fail_no_put:
	return r;
}

int ipu3_css_irq_ack(struct ipu3_css *css)
{
	static const int NUM_SWIRQS = 3;
	struct imgu_fw_info *bi = &css->fwp->binary_header[css->fw_sp[0]];
	void __iomem *const base = css->base;
	u32 irq_status[IMGU_IRQCTRL_NUM];
	int i;

	u32 imgu_status = readl(base + IMGU_REG_INT_STATUS);

	for (i = 0; i < IMGU_IRQCTRL_NUM; i++)
		irq_status[i] = readl(base + IMGU_REG_IRQCTRL_STATUS(i));

	for (i = 0; i < NUM_SWIRQS; i++) {
		if (irq_status[IMGU_IRQCTRL_SP0] & IMGU_IRQCTRL_IRQ_SW_PIN(i)) {
			/* SP SW interrupt */
			u32 cnt = readl(base + IMGU_REG_SP_DMEM_BASE(0) +
					bi->info.sp.output);
			u32 val = readl(base + IMGU_REG_SP_DMEM_BASE(0) +
					bi->info.sp.output + 4 + 4 * i);

			dev_info(css->dev, "%s: swirq %i cnt %i val 0x%x\n",
				 __func__, i, cnt, val);
		}
	}

	for (i = IMGU_IRQCTRL_NUM - 1; i >= 0; i--)
		if (irq_status[i]) {
			writel(irq_status[i], base + IMGU_REG_IRQCTRL_CLEAR(i));
			/* Wait for write to complete */
			readl(base + IMGU_REG_IRQCTRL_ENABLE(i));
		}
	writel(imgu_status, base + IMGU_REG_INT_STATUS);

	dev_info(css->dev, "%s: imgu 0x%x main 0x%x sp0 0x%x sp1 0x%x\n",
		 __func__,
		 imgu_status, irq_status[IMGU_IRQCTRL_MAIN],
		 irq_status[IMGU_IRQCTRL_SP0], irq_status[IMGU_IRQCTRL_SP1]);

	if (!imgu_status && !irq_status[IMGU_IRQCTRL_MAIN])
		return -ENOMSG;

	return 0;
}
