/*
 * Copyright (c) 2023, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __MTK_APU_MEM_H__
#define __MTK_APU_MEM_H__

#include <drm/drm_file.h>
#include <drm/drm_gem.h>

struct mdw_mem {
	/* in */
//	enum mdw_mem_type type;
	unsigned int size;
	unsigned int align;
	uint64_t flags;

	/* out */
	void *vaddr;
	struct device *mdev;
	struct dma_buf *dbuf;
	void *priv;
	int (*bind)(void *session, struct mdw_mem *m);
	void (*unbind)(void *session, struct mdw_mem *m);

	/* map */
	uint64_t device_va;
	uint32_t dva_size;
	struct mdw_mem_map *map;

	/* control */
//	int handle;
//	bool belong_apu;
//	bool need_handle;
//	struct list_head maps;
//	struct mdw_fpriv *mpriv;
//	struct mdw_mem_pool *pool;
//	struct list_head u_item; //to mpriv
//	struct list_head d_node; //to mdev
//	struct list_head p_chunk; //to mem pool
//	struct mutex mtx;
//	void (*release)(struct mdw_mem *m);

/* Eric Add */
	struct drm_gem_object obj;
};

int mtk_apu_ceate_bo(struct drm_device *dev, void *data, struct drm_file *file_priv);

#endif /* __MTK_APU_MEM_H__ */
