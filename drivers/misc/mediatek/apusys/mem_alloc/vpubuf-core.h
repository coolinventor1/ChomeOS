/*
 * Copyright (c) 2017 MediaTek Inc.
 * Author: Fish Wu <fish.wu@mediatek.com>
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

#ifndef __VPUBUF_CORE_H__
#define __VPUBUF_CORE_H__

#include <linux/mm_types.h>
#include <linux/mutex.h>
#include <linux/poll.h>
#include <linux/dma-buf.h>

#include "mem_alloc_ioctl.h"

#define MEM_ALLOC_TAG "[mem_alloc]"
/*#define VPU_DEBUG*/
#ifdef VPU_DEBUG
#define LOG_DBG(format, args...)    pr_debug(MEM_ALLOC_TAG " " format, ##args)
#else
#define LOG_DBG(format, args...)
#endif
#define LOG_INF(format, args...)    pr_info(MEM_ALLOC_TAG " " format, ##args)
#define LOG_WRN(format, args...)    pr_info(MEM_ALLOC_TAG "[warn] " format, ##args)
#define LOG_ERR(format, args...)    pr_info(MEM_ALLOC_TAG "[error] " format, ##args)


struct vpu_manage {
	struct device *dev;
};


struct vpu_mem_ops {
	void *(*alloc)(struct device *dev, unsigned long size,
		       enum dma_data_direction dma_dir, gfp_t gfp_flags,
		       unsigned int is_cached);
	void (*put)(void *buf_priv);
	struct dma_buf *(*get_dmabuf)(void *buf_priv, unsigned long flags);

	void *(*get_userptr)(void *alloc_ctx, unsigned long vaddr,
			     unsigned long size,
			     enum dma_data_direction dma_dir);
	void (*put_userptr)(void *buf_priv);

	void (*prepare)(void *buf_priv);
	void (*finish)(void *buf_priv);

	void *(*attach_dmabuf)(struct device *dev, struct dma_buf *dbuf,
			       unsigned long size,
			       enum dma_data_direction dma_dir);
	void (*detach_dmabuf)(void *buf_priv);
	int (*map_dmabuf)(void *buf_priv);
	void (*unmap_dmabuf)(void *buf_priv);

	void *(*vaddr)(void *buf_priv);
	void *(*cookie)(void *buf_priv);

	unsigned int (*num_users)(void *buf_priv);

	int (*mmap)(void *buf_priv, struct vm_area_struct *vma);
};

struct vpu_kbuffer {
	struct device *dev;
	unsigned int memory;
	unsigned int is_cached;

	void *mem_priv;
	unsigned int dma_addr;	/* IOVA */
	void *vaddr;		/* kernel virtual address */
	struct dma_buf *dbuf;
	unsigned int dbuf_mapped;
	unsigned int length;	/* buffer size */
	int dma_fd;		/* for DMABUF */
};


int vbuf_std_init(struct device *dev);
void vbuf_std_deinit(void);
int vbuf_std_alloc(struct vbuf_alloc *alloc_ctx);
int vbuf_std_free(struct vbuf_free *free_ctx);
struct device *vbuf_std_get_dev(void);
#endif
