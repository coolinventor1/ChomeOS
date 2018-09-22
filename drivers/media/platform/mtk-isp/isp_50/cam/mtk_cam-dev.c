// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2018 Mediatek Corporation.
 * Copyright (c) 2017 Intel Corporation.
 * Copyright (C) 2017 Google, Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version
 * 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * MTK_CAM-dev is highly based on Intel IPU3 ImgU driver.
 *
 */

#include <linux/module.h>
#include <linux/device.h>
#include <linux/pm_runtime.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <media/videobuf2-dma-contig.h>
#include "mtk_cam.h"
#include "mtk_cam-dev.h"
#include "mtk_cam-ctrl.h"
#include "mtk_cam-smem.h"

static struct mtk_cam_ctx_format meta_fmts[] = {
	{
		.fmt.meta = {
			.dataformat = V4L2_META_FMT_MTISP_PARAMS,
			.buffersize = 128 * PAGE_SIZE,
		},
	},
	{
		.fmt.meta = {
			.dataformat = V4L2_META_FMT_MTISP_3A,
			.buffersize = 300 * PAGE_SIZE,
		},
	},
	{
		.fmt.meta = {
			.dataformat = V4L2_META_FMT_MTISP_AF,
			.buffersize = 160 * PAGE_SIZE,
		},
	},
	{
		.fmt.meta = {
			.dataformat = V4L2_META_FMT_MTISP_LCS,
			.buffersize = 80 * PAGE_SIZE,
		},
	},
	{
		.fmt.meta = {
			.dataformat = V4L2_META_FMT_MTISP_LMV,
			.buffersize = 128 * PAGE_SIZE,
		},
	},
};

static struct mtk_cam_ctx_format out_fmts[] = {
	{
		.fmt.img = {
			.width = IMG_MAX_WIDTH,
			.height = IMG_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_B8,
			.num_planes	= 1,
		},
	},
	{
		.fmt.img = {
			.width = IMG_MAX_WIDTH,
			.height = IMG_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_B10,
			.num_planes	= 1,
		},
	},
	{
		.fmt.img = {
			.width = IMG_MAX_WIDTH,
			.height = IMG_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_B12,
			.num_planes	= 1,
		},
	},
	{
		.fmt.img = {
			.width = IMG_MAX_WIDTH,
			.height = IMG_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_B14,
			.num_planes	= 1,
		},
	},
	{
		.fmt.img = {
			.width = RRZ_MAX_WIDTH,
			.height = RRZ_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_F8,
			.num_planes	= 1,
		},
	},
	{
		.fmt.img = {
			.width = RRZ_MAX_WIDTH,
			.height = RRZ_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_F10,
			.num_planes = 1,
		},
	},
	{
		.fmt.img = {
			.width = RRZ_MAX_WIDTH,
			.height = RRZ_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_F12,
			.num_planes	= 1,
		},
	},
	{
		.fmt.img = {
			.width = RRZ_MAX_WIDTH,
			.height = RRZ_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_F14,
			.num_planes = 1,
		},
	},
};

static struct mtk_cam_ctx_queue_desc
	output_queues[MTK_CAM_CTX_P1_TOTAL_OUTPUT] = {
	{
		.id = MTK_CAM_CTX_P1_META_IN_0,
		.name = "meta intput",
		.capture = 0,
		.image = 0,
		.smem_alloc = 1,
		.fmts = meta_fmts,
		.num_fmts = ARRAY_SIZE(meta_fmts),
		.default_fmt_idx = 0,
		.max_buf_count = 10,
	},
};

static struct mtk_cam_ctx_queue_desc
	capture_queues[MTK_CAM_CTX_P1_TOTAL_CAPTURE] = {
	{
		.id = MTK_CAM_CTX_P1_MAIN_STREAM_OUT,
		.name = "main stream",
		.capture = 1,
		.image = 1,
		.smem_alloc = 0,
		.dma_port = R_IMGO,
		.fmts = out_fmts,
		.num_fmts = ARRAY_SIZE(out_fmts),
		.default_fmt_idx = 0,
	},
	{
		.id = MTK_CAM_CTX_P1_PACKED_BIN_OUT,
		.name = "packed out",
		.capture = 1,
		.image = 1,
		.smem_alloc = 0,
		.dma_port = R_RRZO,
		.fmts = out_fmts,
		.num_fmts = ARRAY_SIZE(out_fmts),
		.default_fmt_idx = 1,
	},
	{
		.id = MTK_CAM_CTX_P1_META_OUT_0,
		.name = "partial meta 0",
		.capture = 1,
		.image = 0,
		.smem_alloc = 0,
		.dma_port = R_AAO | R_FLKO | R_PSO,
		.fmts = meta_fmts,
		.num_fmts = ARRAY_SIZE(meta_fmts),
		.default_fmt_idx = 1,
		.max_buf_count = 5,
	},
	{
		.id = MTK_CAM_CTX_P1_META_OUT_1,
		.name = "partial meta 1",
		.capture = 1,
		.image = 0,
		.smem_alloc = 0,
		.dma_port = R_AFO,
		.fmts = meta_fmts,
		.num_fmts = ARRAY_SIZE(meta_fmts),
		.default_fmt_idx = 2,
		.max_buf_count = 5,
	},
	{
		.id = MTK_CAM_CTX_P1_META_OUT_2,
		.name = "partial meta 2",
		.capture = 1,
		.image = 0,
		.smem_alloc = 0,
		.dma_port = R_LCSO,
		.fmts = meta_fmts,
		.num_fmts = ARRAY_SIZE(meta_fmts),
		.default_fmt_idx = 3,
		.max_buf_count = 10,
	},
	{
		.id = MTK_CAM_CTX_P1_META_OUT_3,
		.name = "partial meta 3",
		.capture = 1,
		.image = 0,
		.smem_alloc = 0,
		.dma_port = R_LMVO,
		.fmts = meta_fmts,
		.num_fmts = ARRAY_SIZE(meta_fmts),
		.default_fmt_idx = 4,
		.max_buf_count = 10,
	},
};

static struct mtk_cam_ctx_queues_setting queues_setting = {
	.output_queue_descs = output_queues,
	.total_output_queues = MTK_CAM_CTX_P1_TOTAL_OUTPUT,
	.capture_queue_descs = capture_queues,
	.total_capture_queues = MTK_CAM_CTX_P1_TOTAL_CAPTURE,
};

static struct platform_device *
mtk_cam_dev_of_find_smem_dev(struct platform_device *pdev)
{
	struct device_node *smem_dev_node;

	smem_dev_node = of_parse_phandle(pdev->dev.of_node,
					 "smem_device", 0);

	if (!smem_dev_node) {
		dev_err(&pdev->dev,
			"failed to find isp smem device for (%s)\n",
			pdev->name);
		return NULL;
	}

	dev_dbg(&pdev->dev, "smem of node found, try to discovery device\n");
	return of_find_device_by_node(smem_dev_node);
}

/* Initliaze a mtk_cam_dev representing a completed HW ISP device. */
int mtk_cam_dev_init(struct mtk_cam_dev *isp_dev,
		     struct platform_device *pdev)
{
	int ret;

	isp_dev->pdev = pdev;

	ret = mtk_cam_ctrl_init(&isp_dev->ctx);
	if (ret) {
		dev_err(&isp_dev->pdev->dev,
			"failed to initialize ctrls (%d)\n", ret);
		goto failed_ctrl;
	}

	/* v4l2 sub-device registration */
	dev_info(&isp_dev->pdev->dev, "mem2mem2.name: %s\n",
		 MTK_CAM_DEV_P1_NAME);
	isp_dev->mem2mem2.nodes = isp_dev->mem2mem2_nodes;
	ret = mtk_cam_mem2mem2_v4l2_register(isp_dev);
	if (ret) {
		dev_err(&isp_dev->pdev->dev,
			"failed to create V4L2 devices (%d)\n", ret);
		goto failed_mem2mem2;
	}

	ret = mtk_cam_v4l2_async_register(isp_dev);
	if (ret) {
		dev_err(&isp_dev->pdev->dev, "v4l2 async init failed\n");
		goto failed_async;
	}

	return 0;

failed_ctrl:
failed_mem2mem2:
failed_async:
	return ret;
}

/* Get a free buffer from a video node */
static struct mtk_cam_dev_buffer *
mtk_cam_dev_get_pending_buf(struct mtk_cam_dev *isp_dev, int node)
{
	struct mtk_cam_dev_buffer *buf;
	struct mtk_cam_video_device *vdev;

	if (node > isp_dev->ctx.dev_node_num || node < 0) {
		dev_err(&isp_dev->pdev->dev, "Invalid mtk_cam_dev node.\n");
		return NULL;
	}
	vdev = &isp_dev->mem2mem2.nodes[node];

	spin_lock(&isp_dev->mem2mem2.nodes[node].slock);
	buf = list_first_entry_or_null(&vdev->pending_list,
				       struct mtk_cam_dev_buffer,
				       list);
	if (!buf) {
		spin_unlock(&isp_dev->mem2mem2.nodes[node].slock);
		return NULL;
	}
	list_del(&buf->list);
	spin_unlock(&isp_dev->mem2mem2.nodes[node].slock);

	return buf;
}

int mtk_cam_dev_queue_buffers(struct mtk_cam_dev *isp_dev)
{
	unsigned int node;
	const int mtk_cam_dev_node_num = isp_dev->ctx.dev_node_num;
	struct device *dev = &isp_dev->pdev->dev;
	struct mtk_cam_ctx_start_param s_param;
	struct mtk_cam_dev_buffer *buf;

	memset(&s_param, 0, sizeof(struct mtk_cam_ctx_start_param));

	dev_dbg(dev, "%s\n", __func__);

	if (!isp_dev->ctx.streaming) {
		dev_dbg(dev, "%s: stream off, no enqueue\n", __func__);
		return 0;
	}

	/* Check all enabled nodes to collect its buffer  */
	for (node = 0; node < mtk_cam_dev_node_num; node++) {
		if (!isp_dev->mem2mem2_nodes[node].enabled)
			continue;

		dev_dbg(dev, "Check node:%d, queue:%d\n",
			node, isp_dev->mem2mem2_nodes[node].enabled);

		buf = mtk_cam_dev_get_pending_buf(isp_dev, node);
		if (!buf) {
			dev_warn(dev, "No available buffer of enabled node %d\n",
				 node);
			continue;
		}

		buf->daddr =
			vb2_dma_contig_plane_dma_addr(&buf->vbb.vb2_buf, 0);
		if (isp_dev->ctx.queue[node].desc.smem_alloc) {
			buf->scp_addr = mtk_cam_smem_iova_to_scp_phys
				(&isp_dev->ctx.smem_pdev->dev,
				buf->daddr);
		} else {
			buf->scp_addr = 0;
		}

		dev_dbg(dev,
			"Buf: fd:%d idx:%d state:%d daddr:0x%llx scp_addr:0x%llx",
			buf->vbb.request_fd,
			buf->vbb.vb2_buf.index,
			buf->vbb.vb2_buf.state,
			(unsigned long long)buf->daddr,
			(unsigned long long)buf->scp_addr);

		s_param.buffers[node] = buf;
		s_param.request_fd = buf->vbb.request_fd;
	}

	/* Trigger en-queued job to driver */
	mtk_isp_enqueue(dev, &s_param);

	return 0;
}

int mtk_cam_dev_core_init(struct platform_device *pdev,
			  struct mtk_cam_dev *isp_dev)
{
	int ret;
	struct platform_device *smem_dev;

	smem_dev = mtk_cam_dev_of_find_smem_dev(pdev);

	if (!smem_dev) {
		dev_err(&pdev->dev, "failed to find smem_dev\n");
		return -EINVAL;
	}

	/* Device context must be initialized before device instance */
	isp_dev->ctx.pdev = pdev;
	/* keep th smem pdev to use related iommu functions */
	isp_dev->ctx.smem_pdev = smem_dev;

	/* setup the core operation of the device context */
	mtk_cam_ctx_core_queue_setup(&isp_dev->ctx, &queues_setting);

	dev_dbg(&pdev->dev, "init isp_dev: 0x%llx\n",
		(unsigned long long)isp_dev);

	/* init other device level members */
	ret = mtk_cam_dev_init(isp_dev, pdev);

	return 0;
}

int mtk_cam_dev_core_release(struct platform_device *pdev,
			     struct mtk_cam_dev *isp_dev)
{
	mtk_cam_v4l2_async_unregister(isp_dev);
	mtk_cam_v4l2_unregister(isp_dev);
	v4l2_ctrl_handler_free(&isp_dev->ctx.ctrl_handler);
	return 0;
}
