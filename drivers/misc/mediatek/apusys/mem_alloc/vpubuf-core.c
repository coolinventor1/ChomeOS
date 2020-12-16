/*
 * Copyright (c) 2020 MediaTek Inc.
 * Author: JB Tsai <jb.tsai@mediatek.com>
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

#include <linux/err.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mm.h>
#include <linux/poll.h>
#include <linux/slab.h>
#include <linux/sched.h>
#include <linux/freezer.h>
#include <linux/kthread.h>
#include <linux/firmware.h>
#include <linux/iommu.h>

#include "mem_alloc_ioctl.h"
#include "vpubuf-core.h"
#include "vpubuf-dma-contig.h"

struct vpu_manage *vbuf_mng;

static int __vpu_buf_mmap_alloc(struct vpu_kbuffer *vpub)
{
	enum dma_data_direction dma_dir = DMA_BIDIRECTIONAL;
	void *mem_priv;

	/*
	 * Allocate memory for all planes in this buffer
	 * NOTE: mmapped areas should be page aligned
	 */
	unsigned long size = PAGE_ALIGN(vpub->length);

	vpub->length = size;

    //LOG_INF("[%s] mng->alloc_ctx = 0x%x, size = %d\n", __FUNCTION__, mng->alloc_ctx, size);
	mem_priv = vpu_dc_alloc(vpub->dev, size, dma_dir, 0, vpub->is_cached);
	if (IS_ERR_OR_NULL(mem_priv))
		goto free;

	/* Associate allocator private data with this plane */
	vpub->mem_priv = mem_priv;
	vpub->dma_addr = *(int *)vpu_dc_cookie(mem_priv);
	vpub->vaddr = vpu_dc_vaddr(mem_priv);

	return 0;
free:
	vpub->mem_priv = NULL;

	return -ENOMEM;
}

static void __vpu_buf_mmap_free(struct vpu_kbuffer *vpub)
{
	if (!vpub->mem_priv)
		return;

	vpu_dc_put(vpub->mem_priv);
	vpub->mem_priv = NULL;
}

static void __vpu_buf_dmabuf_put(struct vpu_kbuffer *vpub)
{
	if (!vpub->mem_priv)
		return;

	if (vpub->dbuf_mapped)
		vpu_dc_unmap_dmabuf(vpub->mem_priv);

	vpu_dc_detach_dmabuf(vpub->mem_priv);
	dma_buf_put(vpub->dbuf);
	vpub->mem_priv = NULL;
	vpub->dbuf = NULL;
	vpub->dbuf_mapped = 0;
}

static int __vpu_buf_mem_import(struct vpu_kbuffer *vpub,
				unsigned int dma_fd)
{
	void *mem_priv;
	int ret;
	enum dma_data_direction dma_dir = DMA_BIDIRECTIONAL;
	struct dma_buf *dbuf = dma_buf_get(dma_fd);

	if (IS_ERR_OR_NULL(dbuf)) {
		LOG_ERR("invalid dmabuf fd\n");
		ret = -EINVAL;
		goto err;
	}

	/* use DMABUF size if length is not provided */
	vpub->length = dbuf->size;

	/* Acquire each plane's memory */
	mem_priv =
	    vpu_dc_attach_dmabuf(vpub->dev, dbuf, vpub->length,
					dma_dir);
	if (IS_ERR(mem_priv)) {
		LOG_ERR("failed to attach dmabuf\n");
		ret = PTR_ERR(mem_priv);
		dma_buf_put(dbuf);
		goto err;
	}

	vpub->dbuf = dbuf;
	vpub->mem_priv = mem_priv;

	/* TODO: This pins the buffer(s) with  dma_buf_map_attachment()).. but
	 * really we want to do this just before the DMA, not while queueing
	 * the buffer(s)..
	 */
	ret = vpu_dc_map_dmabuf(vpub->mem_priv);
	if (ret) {
		LOG_ERR("failed to map dmabuf\n");
		goto err;
	}
	vpub->dbuf_mapped = 1;

	/*
	 * Now that everything is in order, copy relevant information
	 * provided by userspace.
	 */
	vpub->dma_fd = dma_fd;
	vpub->dma_addr = *(int *)vpu_dc_cookie(mem_priv);
	vpub->vaddr = vpu_dc_vaddr(mem_priv);

	return 0;
err:
	/* In case of errors, release planes that were already acquired */
	__vpu_buf_dmabuf_put(vpub);

	return ret;
}

struct device *vbuf_std_get_dev()
{
	return vbuf_mng->dev;
}



/** @ingroup IP_group_vpu_internal_function
 * @par Description
 *     To create buffer.
 * @param[out]
 *     mng: pointer to the vpu memory manage.
 * @param[out]
 *     alloc_ctx: pointer to the alloc buffer contex.
 * @return
 *     0, successful to creat buffer. \n
 *     -ENOMEM, out of memory.
 * @par Boundary case and Limitation
 *     none.
 * @par Error case and Error handling
 *     If allocating buffer memory fails, return -ENOMEM.
 * @par Call graph and Caller graph (refer to the graph below)
 * @par Refer to the source code
 */
int vbuf_std_alloc(struct vbuf_alloc *alloc_ctx)
{
	struct device *dev = vbuf_mng->dev;
	struct vpu_kbuffer *vpub;
	int ret;
	struct dma_buf *dbuf;
	unsigned int flags;

	if (alloc_ctx->type == VBUF_TYPE_ALLOC) {
		/* Allocate videobuf buffer structures */
		vpub = kzalloc(sizeof(struct vpu_kbuffer), GFP_KERNEL);
		if (!vpub) 
			return -ENOMEM;

		vpub->dev = dev;
		vpub->length = alloc_ctx->req_size;
		vpub->memory = alloc_ctx->type;
		vpub->is_cached = alloc_ctx->cache_flag;

		ret = __vpu_buf_mmap_alloc(vpub);
		if (ret) {
			LOG_ERR("failed allocating memory\n");
			kfree(vpub);
			return ret;
		}

		alloc_ctx->handle = (u64)vpub;
		alloc_ctx->buf_size = vpub->length;
		alloc_ctx->iova_addr = vpub->dma_addr;
		alloc_ctx->iova_size = PAGE_ALIGN(vpub->length);
		alloc_ctx->kva = (uint64_t) vpub->vaddr;

		/* EXPORT BUF */
		if (alloc_ctx->exp_flag) {
			flags = O_RDWR | O_CLOEXEC;

			dbuf = vpu_dc_get_dmabuf(vpub->mem_priv,
							flags & O_ACCMODE);
			if (IS_ERR_OR_NULL(dbuf)) {
				LOG_ERR("failed to export buffer\n");
				__vpu_buf_mmap_free(vpub);
				kfree(vpub);
				return -EINVAL;
			}

			ret = dma_buf_fd(dbuf, flags & ~O_ACCMODE);
			if (ret < 0) {
				LOG_ERR("buffer, failed to export (%d)\n",
					 ret);
				dma_buf_put(dbuf);
				__vpu_buf_mmap_free(vpub);
				kfree(vpub);
				return ret;
			}

			alloc_ctx->exp_fd = ret;
		}
	} else {
		/* Allocate videobuf buffer structures */
		vpub = kzalloc(sizeof(struct vpu_kbuffer), GFP_KERNEL);
		if (!vpub) {
			return -EINVAL;
		}

		vpub->dev = dev;
		vpub->length = 0;
		vpub->memory = alloc_ctx->type;

		ret = __vpu_buf_mem_import(vpub, alloc_ctx->imp_fd);
		if (ret) {
			LOG_ERR("failed importing memory\n");
			kfree(vpub);
			return -EINVAL;
		}

		alloc_ctx->handle = (u64)vpub;
		alloc_ctx->buf_size = vpub->length;
		alloc_ctx->iova_addr = vpub->dma_addr;
		alloc_ctx->iova_size = vpub->length;
		alloc_ctx->exp_fd = alloc_ctx->imp_fd;
		alloc_ctx->kva = (uint64_t) vpub->vaddr;
	}

	return 0;
}

/** @ingroup IP_group_vpu_internal_function
 * @par Description
 *     To free the created buffer.
 * @param[out]
 *     mng: pointer to the vpu memory manage.
 * @param[out]
 *     free_ctx: pointer to the free buffer.
 * @return
 *     0, successful to free the created buffer. \n
 *     -EINVAL, wrong input parameter.
 * @par Boundary case and Limitation
 *     none.
 * @par Error case and Error handling
 *     If enter an wrong memory, return -EINVAL.
 * @par Call graph and Caller graph (refer to the graph below)
 * @par Refer to the source code
 */
int vbuf_std_free(struct vbuf_free *free_ctx)
{
	struct vpu_kbuffer *vpub;

	vpub = (struct vpu_kbuffer *)free_ctx->handle;

	if (vpub->memory == VBUF_TYPE_ALLOC)
		__vpu_buf_mmap_free(vpub);
	else if (vpub->memory == VBUF_TYPE_IMPORT)
		__vpu_buf_dmabuf_put(vpub);
	else
		return -EINVAL;

	return 0;
}

int vbuf_std_init(struct device *dev)
{
	int ret = 0;

	if (vbuf_mng != NULL) {
		LOG_ERR("vbuf_mng has already created\n");
		return ret;
	}

	vbuf_mng = kzalloc(sizeof(*vbuf_mng), GFP_KERNEL);
	if (IS_ERR(vbuf_mng))
		return -ENOMEM;

	vbuf_mng->dev = dev;

	return ret;
}

void vbuf_std_deinit(void)
{
	if (vbuf_mng == NULL)
		return;

	kfree(vbuf_mng);
	vbuf_mng = NULL;
}

