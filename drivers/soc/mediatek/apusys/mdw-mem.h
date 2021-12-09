/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef __MTK_APU_MDW_MEM_H__
#define __MTK_APU_MDW_MEM_H__

struct mdw_mem *mdw_mem_alloc(struct mdw_fpriv *mpriv, u32 size,
			      u32 align, u64 flags,
			      enum mdw_mem_type type);
struct mdw_mem *mdw_mem_import(struct mdw_fpriv *mpriv, u64 handle, u32 size);
struct mdw_mem *mdw_mem_get(int handle);
int mdw_mem_map(struct mdw_mem *m);
int mdw_mem_unmap(struct mdw_mem *m);
int mdw_mem_init(struct mdw_device *mdev);
void mdw_mem_deinit(struct mdw_device *mdev);
int mdw_mem_free(struct mdw_mem *mem);
int mdw_mem_dma_map(struct mdw_mem *mem);
int mdw_mem_dma_unmap(struct mdw_mem *mem);
int apusys_mem_flush_kva(void *kva, u32 size);
int apusys_mem_invalidate_kva(void *kva, u32 size);
#endif
