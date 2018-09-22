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
 * MTK_CAM-dev is highly based on Intel IPU 3 chrome driver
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
#include "mtk_cam-v4l2.h"
#include "mtk_cam-smem.h"

char *mtk_cam_dev_get_node_name
	(struct mtk_cam_dev *isp_dev, int node)
{
	struct mtk_cam_ctx_queue_desc *mapped_queue_desc =
		&isp_dev->ctx.queue[node].desc;

	return mapped_queue_desc->name;
}

static struct platform_device *mtk_cam_dev_of_find_smem_dev
	(struct platform_device *pdev)
{
	struct device_node *smem_dev_node = NULL;

	if (!pdev) {
		pr_err("Find_smem_dev failed, pdev can't be NULL\n");
		return NULL;
	}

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

static int mtk_cam_dev_io_init(struct mtk_cam_dev *isp_dev)
{
	struct mtk_cam_io_connection *cio = &isp_dev->cio;

	cio->pdev = isp_dev->pdev;
	dev_info(&cio->pdev->dev, "init cam-io\n");

	return 0;
}

/* Initliaze a mtk_cam_dev representing a completed HW ISP device. */
int mtk_cam_dev_init(struct mtk_cam_dev *isp_dev,
		     struct platform_device *pdev,
		     struct media_device *media_dev,
		     struct v4l2_device *v4l2_dev)
{
	int ret;

	isp_dev->pdev = pdev;
	mutex_init(&isp_dev->lock);
	ret = mtk_cam_dev_io_init(isp_dev);

	if (ret) {
		dev_err(&isp_dev->pdev->dev,
			"failed to init cam-io: (%d)\n", ret);
		goto failed_camio;
	}

	ret = mtk_cam_ctrl_init(&isp_dev->ctx);

	if (ret) {
		dev_err(&isp_dev->pdev->dev,
			"failed to initialize ctrls (%d)\n", ret);
		goto failed_ctrl;
	}

	/* v4l2 sub-device registration */
	ret = mtk_cam_dev_mem2mem2_init(isp_dev, media_dev, v4l2_dev);

	if (ret) {
		dev_err(&isp_dev->pdev->dev,
			"failed to create V4L2 devices (%d)\n", ret);
		goto failed_mem2mem2;
	}

	return 0;

failed_camio:
failed_ctrl:
failed_mem2mem2:
	mutex_destroy(&isp_dev->lock);
	return ret;
}

int mtk_cam_dev_mem2mem2_init(struct mtk_cam_dev *isp_dev,
			      struct media_device *media_dev,
			      struct v4l2_device *v4l2_dev)
{
	int ret, i;
	struct device *dev = &isp_dev->pdev->dev;

	dev_info(dev, "mem2mem2.name: %s\n", isp_dev->ctx.device_name);

	isp_dev->mem2mem2.name = isp_dev->ctx.device_name;
	isp_dev->mem2mem2.model = isp_dev->ctx.device_name;
	isp_dev->mem2mem2.num_nodes = isp_dev->ctx.dev_node_num;
	isp_dev->mem2mem2.vb2_mem_ops = &vb2_dma_contig_memops;

	isp_dev->mem2mem2.nodes = isp_dev->mem2mem2_nodes;
	isp_dev->mem2mem2.dev = &isp_dev->pdev->dev;

	for (i = 0; i < isp_dev->ctx.dev_node_num; i++) {
		isp_dev->mem2mem2.nodes[i].name =
			mtk_cam_dev_get_node_name(isp_dev, i);
		isp_dev->mem2mem2.nodes[i].output =
			!isp_dev->ctx.queue[i].desc.capture;
		isp_dev->mem2mem2.nodes[i].immutable = false;
		isp_dev->mem2mem2.nodes[i].enabled = false;
	}

	dev_info(dev, "register v4l2 for 0x%llx\n",
		 (unsigned long long)isp_dev);
	ret = mtk_cam_mem2mem2_v4l2_register(isp_dev, media_dev, v4l2_dev);
	if (ret) {
		dev_err(dev, "v4l2 init failed\n");
		return ret;
	}

	ret = mtk_cam_v4l2_async_register(isp_dev);
	if (ret) {
		dev_err(dev, "v4l2 async init failed\n");
		return ret;
	}

	return 0;
}

void mtk_cam_dev_mem2mem2_exit(struct mtk_cam_dev *isp_dev)
{
	mtk_cam_v4l2_unregister(isp_dev);
}

/* Get a free buffer from a video node */
static struct mtk_cam_dev_buffer *mtk_cam_dev_get_pending_buf
	(struct mtk_cam_dev *isp_dev, int node)
{
	struct mtk_cam_dev_buffer *buf;
	struct mtk_cam_dev_video_device *vdev;

	if (node > isp_dev->ctx.dev_node_num || node < 0) {
		dev_err(&isp_dev->pdev->dev, "Invalid mtk_cam_dev node.\n");
		return NULL;
	}
	vdev = &isp_dev->mem2mem2.nodes[node];

	mutex_lock(&isp_dev->mem2mem2.nodes[node].slock);
	buf = list_first_entry_or_null(&vdev->pending_list,
				       struct mtk_cam_dev_buffer,
				       list);
	if (!buf) {
		mutex_unlock(&isp_dev->mem2mem2.nodes[node].slock);
		return NULL;
	}
	list_del(&buf->list);
	mutex_unlock(&isp_dev->mem2mem2.nodes[node].slock);

	return buf;
}

int mtk_cam_dev_get_queue_id_of_dev_node(struct mtk_cam_dev *isp_dev,
					 struct mtk_cam_dev_video_device *node
)
{
	return (node - isp_dev->mem2mem2.nodes);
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
		dev_warn(dev, "%s: stream off, no enqueue\n", __func__);
		return 0;
	}

	/*
	 * To check the all buffers are queued by request APIs.
	 */
	if (isp_dev->ctx.request_count) {
		dev_warn(dev, "%s: need other buffers(count:%d)\n",
			 __func__, isp_dev->ctx.request_count);
		return 0;
	}

	/* Check all enabled nodes to collect its buffer  */
	for (node = 0; node < mtk_cam_dev_node_num; node++) {
		dev_dbg(dev, "Check node:%d, queue:%d, m2m:%d\n",
			node, isp_dev->queue_enabled[node],
			isp_dev->mem2mem2.nodes[node].enabled);

		/* Only added enabled device nodes */
		if (!isp_dev->queue_enabled[node])
			continue;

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
			isp_dev->ctx.request_fd,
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
	struct platform_device *smem_dev = NULL;

	smem_dev = mtk_cam_dev_of_find_smem_dev(pdev);

	if (!smem_dev)
		dev_err(&pdev->dev, "failed to find smem_dev\n");

	/* Device context must be initialized before device instance */
	isp_dev->ctx.smem_vb2_alloc_ctx = &smem_dev->dev;
	isp_dev->ctx.default_vb2_alloc_ctx = &pdev->dev;
	isp_dev->ctx.pdev = pdev;
	/* keep th smem pdev to use related iommu functions */
	isp_dev->ctx.smem_pdev = smem_dev;

	/* setup the core operation of the device context */
	ret = mtk_cam_ctx_p1_init(&isp_dev->ctx);

	dev_dbg(&pdev->dev, "init isp_dev: 0x%llx\n",
		(unsigned long long)isp_dev);

	/* init other device level members */
	mtk_cam_dev_init(isp_dev, pdev, NULL, NULL);

	return 0;
}

int mtk_cam_dev_core_release(struct platform_device *pdev,
			     struct mtk_cam_dev *isp_dev)
{
	mtk_cam_v4l2_async_unregister(isp_dev);
	mtk_cam_dev_mem2mem2_exit(isp_dev);
	v4l2_ctrl_handler_free(&isp_dev->ctx.ctrl_handler);
	mutex_destroy(&isp_dev->lock);
	return 0;
}
