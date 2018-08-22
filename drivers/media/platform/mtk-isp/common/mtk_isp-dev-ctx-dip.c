/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Frederic Chen <frederic.chen@mediatek.com>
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


#include <linux/device.h>
#include <linux/platform_device.h>
#include "mtk_isp-ctx.h"
#include "mtk_isp-dev-ctx-dip.h"
#include "camera_dip.h"
#include "mtk-img-ipi.h"

#define MTK_ISP_DEV_DIP_NAME			"MTK-ISP-DIP-V4L2"

static int mtk_isp_ctx_dip_start(struct platform_device *pdev,
	struct mtk_isp_ctx_start_param *param);

static int mtk_isp_ctx_dip_open(struct platform_device *pdev,
	struct mtk_isp_ctx_open_param *param);

static int mtk_isp_ctx_dip_release(struct platform_device *pdev);

static int mtk_isp_ctx_dip_register_finished_cb
	(struct platform_device *pdev,
	struct platform_device *v4l2_pdev,
	void (*func)(void*, struct platform_device*));

static int mtk_isp_ctx_dip_streamon(struct platform_device *pdev,
	unsigned short ctx_id);

static int mtk_isp_ctx_dip_streamoff(struct platform_device *pdev,
	unsigned short ctx_id);

/* The implementation of DIP device context operation */
struct mtk_isp_ctx_ops mtk_isp_ctx_dip_ops = {
	.open = mtk_isp_ctx_dip_open,
	.release = mtk_isp_ctx_dip_release,
	.start = mtk_isp_ctx_dip_start,
	.register_finished_cb = mtk_isp_ctx_dip_register_finished_cb,
	.streamon = mtk_isp_ctx_dip_streamon,
	.streamoff = mtk_isp_ctx_dip_streamoff,
};

/* The setting for the quick conifgurtion provided */
/* by mtk_isp_ctx_core_steup */
struct mtk_isp_ctx_setting mtk_isp_ctx_dip_setting = {
	.device_name = MTK_ISP_DEV_DIP_NAME,
	.ops = &mtk_isp_ctx_dip_ops,
};

static struct mtk_isp_ctx_format fw_param_fmts[] = {
	{
		.fmt.meta = {
			.dataformat = V4L2_META_FMT_MTISP_PARAMS,
			.max_buffer_size = 1024 * 30,
		},
	},
};


static struct mtk_isp_ctx_format in_fmts[] = {
	{
		.fmt.img = {
			.pixelformat = V4L2_PIX_FMT_MTISP_B10,
			.depth = { 10 },
			.row_depth = { 10 },
			.num_planes = 1,
		},
	},
	{
		.fmt.img = {
			.pixelformat = V4L2_PIX_FMT_MTISP_F10,
			.depth = { 15 },
			.row_depth = { 15 },
			.num_planes = 1,
		},
	},
};

static struct mtk_isp_ctx_format out_fmts[] = {
	{
		.fmt.img = {
			.pixelformat = V4L2_PIX_FMT_VYUY,
			.depth = { 16 },
			.row_depth = { 16 },
			.num_planes = 1,
		},
	},
	{
		.fmt.img = {
			.pixelformat = V4L2_PIX_FMT_YUYV,
			.depth = { 16 },
			.row_depth = { 16 },
			.num_planes = 1,
		},
	},
	{
		.fmt.img = {
			.pixelformat = V4L2_PIX_FMT_YVYU,
			.depth = { 16 },
			.row_depth = { 16 },
			.num_planes = 1,
		},
	},
};

static struct mtk_isp_ctx_queue_desc
	output_queues[MTK_ISP_CTX_P2_TOTAL_OUTPUT] = {
	{
		.id = MTK_ISP_CTX_P2_RAW_QUEUE_IN,
		.name = "Raw Input",
		.capture = 0,
		.image = 1,
		.fmts = in_fmts,
		.num_fmts = ARRAY_SIZE(in_fmts),
		.default_fmt_idx = 1,
	},
	{
		.id = MTK_ISP_CTX_P2_TUNING_QUEUE_IN,
		.name = "Tuning",
		.capture = 0,
		.image = 0,
		.fmts = fw_param_fmts,
		.num_fmts = 1,
		.default_fmt_idx = 0,
	},
};

static struct mtk_isp_ctx_queue_desc
	capture_queues[MTK_ISP_CTX_P2_TOTAL_CAPTURE] = {
	{
		.id = MTK_ISP_CTX_P2_MDP0_QUEUE_OUT,
		.name = "MDP0",
		.capture = 1,
		.image = 1,
		.fmts = out_fmts,
		.num_fmts = ARRAY_SIZE(out_fmts),
		.default_fmt_idx = 1,
	},
	{
		.id = MTK_ISP_CTX_P2_MDP1_QUEUE_OUT,
		.name = "MDP1",
		.capture = 1,
		.image = 1,
		.fmts = out_fmts,
		.num_fmts = ARRAY_SIZE(out_fmts),
		.default_fmt_idx = 1,
	},
};

static struct mtk_isp_ctx_queues_setting queues_setting = {
	.master = MTK_ISP_CTX_P2_RAW_QUEUE_IN,
	.output_queue_descs = output_queues,
	.total_output_queues = MTK_ISP_CTX_P2_TOTAL_OUTPUT,
	.capture_queue_descs = capture_queues,
	.total_capture_queues = MTK_ISP_CTX_P2_TOTAL_CAPTURE,
};

static int mtk_isp_ctx_dip_open(struct platform_device *pdev,
		struct mtk_isp_ctx_open_param *param)
{
	dev_dbg(&pdev->dev,
		"mtk_isp_dip_open: pdev(%llx), enabled DMA port %x\n",
		(long long)pdev, param->enabled_dma_ports);
	return mtk_dip_open(pdev);

}

static int mtk_isp_ctx_dip_start(struct platform_device *pdev,
		struct mtk_isp_ctx_start_param *param)
{
	int i = 0;
	int ret = 0;
	struct img_ipi_frameparam dip_param;
	int scan_queue_idx[] = {
		MTK_ISP_CTX_P2_RAW_QUEUE_IN, MTK_ISP_CTX_P2_TUNING_QUEUE_IN,
		MTK_ISP_CTX_P2_MDP0_QUEUE_OUT,	MTK_ISP_CTX_P2_MDP1_QUEUE_OUT};
	int total_buffer_scan = ARRAY_SIZE(scan_queue_idx);

	if (pdev == NULL || param == NULL) {
		dev_err(&pdev->dev,
			"pdev(%llx) and param(%llx) in start can't be NULL\n",
			(long long)pdev, (long long)param);
		return -EINVAL;
	}

	dev_dbg(&pdev->dev,
		"trigger mtk_isp_dip_start: pdev(%llx), frame(%x)\n",
		(long long)pdev, param->frame_bundle->id);

	/* Dump all information carried in this param */
	for (i = 0; i < total_buffer_scan; i++) {
		int queue_idx = scan_queue_idx[i];
		dma_addr_t daddr;
		void *vaddr = NULL;
		struct mtk_isp_ctx_buffer *buf
	 = param->frame_bundle->buffers[queue_idx];

		dev_dbg(&pdev->dev, "get buf, queue = %d, addr = 0x%llx\n",
			queue_idx, (long long)buf);

		if (buf == NULL) {
			dev_warn(&pdev->dev, "CTX buf(frame=%d, queue=%d) is NULL\n",
				param->frame_bundle->id, queue_idx);
			continue;
		}

		daddr = buf->daddr;
		vaddr = buf->vaddr;

		if (buf->image) {
			struct v4l2_pix_format *pix_fmt = &buf->fmt.pix;

			if (pix_fmt == NULL)
				dev_warn(&pdev->dev, "v4l2_pix_format is NULL,  queue=%d\n",
				queue_idx);
			else
				dev_dbg(&pdev->dev,
					"Buf from frame(%d):w(%d),h(%d),fmt(%d),color(%d),size(%d)\n",
				buf->frame_id,
				pix_fmt->width,	pix_fmt->height,
				pix_fmt->pixelformat,
				pix_fmt->colorspace, pix_fmt->sizeimage);
		} else {
			struct v4l2_meta_format *meta_fmt = &buf->fmt.meta;

			if (meta_fmt == NULL)
				dev_warn(&pdev->dev, "meta_fmt is NULL,  queue=%d\n",
				queue_idx);
			else
				dev_dbg(&pdev->dev,
					"Buf from frame(%d):metatype(%d), size(%d)\n",
				buf->frame_id, meta_fmt->dataformat,
				meta_fmt->buffersize);
		}
	}

	/* Fill ipi params for P2 driver */
	memset(&dip_param, 0, sizeof(struct img_ipi_frameparam));
	dip_param.index = param->frame_bundle->id;
	dip_param.num_outputs = param->frame_bundle->num_img_capture_bufs;
	dip_param.num_inputs = param->frame_bundle->num_img_output_bufs;
	dev_dbg(&pdev->dev,
		"Delegate job to mtk_dip_enqueue: pdev(%llx), frame(%d)\n",
		(long long)pdev, param->frame_bundle->id);
	ret = mtk_dip_enqueue(pdev, &dip_param);

	if (ret) {
		dev_warn(&pdev->dev, "mtk_dip_enqueue failed: %d\n", ret);
		return -EBUSY;
	}
	ret = mtk_dip_enqueue(pdev, &dip_param);

	return 0;
}

static int mtk_isp_ctx_dip_register_finished_cb(struct platform_device *pdev,
		struct platform_device *v4l2_pdev,
		void (*func)(void*, struct platform_device*))
{
	dev_dbg(&pdev->dev,
		"start: pdev(%llx),v4l2_pdev(%llx), func(%llx)\n",
		(long long)pdev, (long long)v4l2_pdev, (long long)func);
	return mtk_dip_register_cb(pdev, v4l2_pdev, func);
}

static int mtk_isp_ctx_dip_release(struct platform_device *pdev)
{
	dev_dbg(&pdev->dev,
		"release: pdev(%llx)\n", (long long)pdev);
	return mtk_dip_release(pdev);
}


static int mtk_isp_ctx_dip_streamon(struct platform_device *pdev,
	unsigned short ctx_id)
{
	dev_dbg(&pdev->dev,
		"streamon: pdev(%llx), ctx(%d)\n", (long long)pdev, ctx_id);
	return mtk_dip_streamon(pdev, ctx_id);
}

static int mtk_isp_ctx_dip_streamoff(struct platform_device *pdev,
	unsigned short ctx_id)
{
	dev_dbg(&pdev->dev,
		"streamoff: pdev(%llx), ctx(%d)\n", (long long)pdev, ctx_id);
	return mtk_dip_streamoff(pdev, ctx_id);
}


/* MTK ISP context initialization */
int mtk_isp_ctx_dip_init(struct mtk_isp_ctx *ctx)
{
	/* Initialize main data structure */
	mtk_isp_ctx_core_queue_setup(ctx, &queues_setting);
	return mtk_isp_ctx_core_steup(ctx, &mtk_isp_ctx_dip_setting);
}
EXPORT_SYMBOL_GPL(mtk_isp_ctx_dip_init);

