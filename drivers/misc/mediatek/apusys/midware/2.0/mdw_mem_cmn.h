/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#ifndef __APUSYS_MDW_MEM_CMN_H__
#define __APUSYS_MDW_MEM_CMN_H__

#include "mdw_mem.h"

/* memory operations */
struct mdw_mem_ops {
	int (*init)(void);
	void (*exit)(void);
	int (*alloc)(struct apusys_kmem *mem);
	int (*free)(struct apusys_kmem *mem);
	int (*flush)(struct apusys_kmem *mem);
	int (*invalidate)(struct apusys_kmem *mem);
	int (*map_kva)(struct apusys_kmem *mem);
	int (*unmap_kva)(struct apusys_kmem *mem);
	int (*map_iova)(struct apusys_kmem *mem);
	int (*unmap_iova)(struct apusys_kmem *mem);
};

#define APU_MEM_DBG(func, m) \
	func("mem(%d/0x%llx/0x%x/0x%x/%d/0x%x/0x%llx/0x%llx/%p/%p)\n", \
	m->fd, m->uva, m->iova, \
	m->iova_size ? (m->iova + m->iova_size - 1) : 0, \
	m->size, m->iova_size, m->d, m->kva, m->attach, m->sgt)

#define apu_mem_dbg(m) APU_MEM_DBG(mdw_mem_debug, m)
#define apu_mem_err(m) APU_MEM_DBG(mdw_drv_err, m)

/* ion allocator */
//struct mdw_mem_ops *mdw_mem_ion_init(void);
/* dma allocator */
struct mdw_mem_ops *mdw_mops_dma(void);

#endif
