// SPDX-License-Identifier: GPL-2.0
/*
* Copyright (c) 2016 MediaTek Inc.
* Author: PC Chen <pc.chen@mediatek.com>
*	Tiffany Lin <tiffany.lin@mediatek.com>
*/

#include <linux/dma-heap.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <uapi/linux/dma-heap.h>

#include "mtk_vcodec_dec_hw.h"
#include "mtk_vcodec_drv.h"
#include "mtk_vcodec_util.h"

void __iomem *mtk_vcodec_get_reg_addr(struct mtk_vcodec_ctx *data,
					unsigned int reg_idx)
{
	struct mtk_vcodec_ctx *ctx = (struct mtk_vcodec_ctx *)data;

	if (!data || reg_idx >= NUM_MAX_VCODEC_REG_BASE) {
		mtk_v4l2_err("Invalid arguments, reg_idx=%d", reg_idx);
		return NULL;
	}
	return ctx->dev->reg_base[reg_idx];
}
EXPORT_SYMBOL(mtk_vcodec_get_reg_addr);

static int mtk_vcodec_mem_alloc_nor(struct mtk_vcodec_ctx *ctx,
				    struct mtk_vcodec_mem *mem)
{
	struct device *dev = &ctx->dev->plat_dev->dev;
	unsigned long size = mem->size;

	mem->va = dma_alloc_coherent(dev, size, &mem->dma_addr, GFP_KERNEL);
	if (!mem->va) {
		mtk_v4l2_err("%s dma_alloc size=%ld failed!", dev_name(dev),
			     size);
		return -ENOMEM;
	}

	return 0;
}

static int mtk_vcodec_mem_alloc_sec(struct mtk_vcodec_ctx *ctx,
				    struct mtk_vcodec_mem *mem)
{
	struct device *dev = &ctx->dev->plat_dev->dev;
	struct dma_buf *dma_buffer;
	struct dma_heap *vdec_heap;
	struct dma_buf_attachment *attach;
	struct sg_table *sgt;
	int size = mem->size;
	int ret = 0;

	if (!size)
		return -EINVAL;

	vdec_heap = dma_heap_find("mtk_svp");
	if (!vdec_heap) {
		mtk_v4l2_err("dma heap find failed!");
		return -EPERM;
	}

	dma_buffer = dma_heap_buffer_alloc(vdec_heap, size, DMA_HEAP_VALID_FD_FLAGS,
					   DMA_HEAP_VALID_HEAP_FLAGS);
	if (IS_ERR_OR_NULL(dma_buffer)) {
		mtk_v4l2_err("dma heap alloc size=%ld failed!", size);
		return PTR_ERR(dma_buffer);
	}

	attach = dma_buf_attach(dma_buffer, dev);
	if (IS_ERR_OR_NULL(attach)) {
		mtk_v4l2_err("dma attach size=%ld failed!", size);
		ret = PTR_ERR(attach);
		goto err_attach;
	}

	sgt = dma_buf_map_attachment(attach, DMA_BIDIRECTIONAL);
	if (IS_ERR_OR_NULL(sgt)) {
		mtk_v4l2_err("dma map attach size=%ld failed!", size);
		ret = PTR_ERR(sgt);
		goto err_sgt;
	}

	mem->va = (u64)dma_buffer;
	mem->dma_addr = (dma_addr_t)sg_dma_address((sgt)->sgl);

	if (!mem->va || !mem->dma_addr) {
		mtk_v4l2_err("dma buffer size=%ld failed!", size);
		ret = -EPERM;
		goto err_addr;
	}

	mem->attach = attach;
	mem->sgt= sgt;

	return 0;
err_addr:
	dma_buf_unmap_attachment(attach, sgt, DMA_BIDIRECTIONAL);
err_sgt:
	dma_buf_detach(dma_buffer, attach);
err_attach:
	dma_heap_buffer_free(dma_buffer);

	return ret;
}

static void mtk_vcodec_mem_free_nor(struct mtk_vcodec_ctx *ctx,
				    struct mtk_vcodec_mem *mem)
{
	struct device *dev = &ctx->dev->plat_dev->dev;

	dma_free_coherent(dev, mem->size, mem->va, mem->dma_addr);

	mem->va = NULL;
	mem->dma_addr = 0;
	mem->size = 0;
}

static void mtk_vcodec_mem_free_sec(struct mtk_vcodec_mem *mem)
{
	dma_buf_unmap_attachment(mem->attach, mem->sgt, DMA_BIDIRECTIONAL);
	dma_buf_detach((struct dma_buf *)mem->va, mem->attach);
	dma_heap_buffer_free((struct dma_buf *)mem->va);

	mem->attach = NULL;
	mem->sgt = NULL;
	mem->va = NULL;
	mem->dma_addr = 0;
	mem->size = 0;
}

int mtk_vcodec_mem_alloc(struct mtk_vcodec_ctx *data,
			struct mtk_vcodec_mem *mem)
{
	struct mtk_vcodec_ctx *ctx = (struct mtk_vcodec_ctx *)data;
	int ret;

	if (ctx->is_svp_mode)
		ret = mtk_vcodec_mem_alloc_sec(ctx, mem);
	else
		ret = mtk_vcodec_mem_alloc_nor(ctx, mem);
	if (ret)
		return ret;

	mtk_v4l2_debug(3, "[%d]  - va      = %p", ctx->id, mem->va);
	mtk_v4l2_debug(3, "[%d]  - dma     = 0x%lx", ctx->id,
		       (unsigned long)mem->dma_addr);
	mtk_v4l2_debug(3, "[%d]    size = 0x%lx", ctx->id, mem->size);

	return 0;
}
EXPORT_SYMBOL(mtk_vcodec_mem_alloc);

void mtk_vcodec_mem_free(struct mtk_vcodec_ctx *data,
			struct mtk_vcodec_mem *mem)
{
	struct mtk_vcodec_ctx *ctx = (struct mtk_vcodec_ctx *)data;
	struct device *dev = &ctx->dev->plat_dev->dev;

	if (!mem->va) {
		mtk_v4l2_err("%s dma_free size=%ld failed!", dev_name(dev),
			     mem->size);
		return;
	}

	mtk_v4l2_debug(3, "[%d]  - va      = %p", ctx->id, mem->va);
	mtk_v4l2_debug(3, "[%d]  - dma     = 0x%lx", ctx->id,
		       (unsigned long)mem->dma_addr);
	mtk_v4l2_debug(3, "[%d]    size = 0x%lx", ctx->id, mem->size);

	if (ctx->is_svp_mode)
		mtk_vcodec_mem_free_sec(mem);
	else
		mtk_vcodec_mem_free_nor(ctx, mem);
}
EXPORT_SYMBOL(mtk_vcodec_mem_free);

void *mtk_vcodec_get_hw_dev(struct mtk_vcodec_dev *dev, int hw_idx)
{
	if (hw_idx >= MTK_VDEC_HW_MAX || hw_idx < 0 || !dev->subdev_dev[hw_idx]) {
		mtk_v4l2_err("hw idx is out of range:%d", hw_idx);
		return NULL;
	}

	return dev->subdev_dev[hw_idx];
}
EXPORT_SYMBOL(mtk_vcodec_get_hw_dev);

void mtk_vcodec_set_curr_ctx(struct mtk_vcodec_dev *vdec_dev,
			     struct mtk_vcodec_ctx *ctx, int hw_idx)
{
	unsigned long flags;
	struct mtk_vdec_hw_dev *subdev_dev;

	spin_lock_irqsave(&vdec_dev->irqlock, flags);
	if (vdec_dev->vdec_pdata->is_subdev_supported) {
		subdev_dev = mtk_vcodec_get_hw_dev(vdec_dev, hw_idx);
		if (!subdev_dev) {
			mtk_v4l2_err("Failed to get hw dev");
			spin_unlock_irqrestore(&vdec_dev->irqlock, flags);
			return;
		}
		subdev_dev->curr_ctx = ctx;
	} else {
		vdec_dev->curr_ctx = ctx;
	}
	spin_unlock_irqrestore(&vdec_dev->irqlock, flags);
}
EXPORT_SYMBOL(mtk_vcodec_set_curr_ctx);

struct mtk_vcodec_ctx *mtk_vcodec_get_curr_ctx(struct mtk_vcodec_dev *vdec_dev,
					       unsigned int hw_idx)
{
	unsigned long flags;
	struct mtk_vcodec_ctx *ctx;
	struct mtk_vdec_hw_dev *subdev_dev;

	spin_lock_irqsave(&vdec_dev->irqlock, flags);
	if (vdec_dev->vdec_pdata->is_subdev_supported) {
		subdev_dev = mtk_vcodec_get_hw_dev(vdec_dev, hw_idx);
		if (!subdev_dev) {
			mtk_v4l2_err("Failed to get hw dev");
			spin_unlock_irqrestore(&vdec_dev->irqlock, flags);
			return NULL;
		}
		ctx = subdev_dev->curr_ctx;
	} else {
		ctx = vdec_dev->curr_ctx;
	}
	spin_unlock_irqrestore(&vdec_dev->irqlock, flags);
	return ctx;
}
EXPORT_SYMBOL(mtk_vcodec_get_curr_ctx);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Mediatek video codec driver");
