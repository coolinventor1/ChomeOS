/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright © 2020-2022 Intel Corporation
 */

#ifndef __VPU_MMU_CONTEXT_H__
#define __VPU_MMU_CONTEXT_H__

#include <drm/drm_mm.h>

struct vpu_device;
struct vpu_file_priv;
struct vpu_addr_range;

#define VPU_MMU_PGTABLE_ENTRIES	512

struct vpu_mmu_pgtable {
	u64             **pgd_cpu_entries[VPU_MMU_PGTABLE_ENTRIES];
	u64		*pgd_entries[VPU_MMU_PGTABLE_ENTRIES];
	u64		*pgd;
	dma_addr_t	pgd_dma;
};

struct vpu_mmu_context {
	struct mutex lock; /* protects: mm, pgtable, bo_list */
	struct drm_mm mm;
	struct vpu_mmu_pgtable pgtable;
	struct list_head bo_list;
	u32 id;
};

int vpu_mmu_global_context_init(struct vpu_device *vdev);
void vpu_mmu_global_context_fini(struct vpu_device *vdev);

int vpu_mmu_user_context_init(struct vpu_file_priv *file_priv);
void vpu_mmu_user_context_fini(struct vpu_file_priv *file_priv);

int vpu_mmu_context_insert_node_locked(struct vpu_mmu_context *ctx,
				       const struct vpu_addr_range *range,
				       u64 size, struct drm_mm_node *node);
void vpu_mmu_context_remove_node_locked(struct vpu_mmu_context *ctx,
					struct drm_mm_node *node);

int vpu_mmu_context_map_sgt(struct vpu_device *vdev, struct vpu_mmu_context *ctx,
			    u64 vpu_addr, struct sg_table *sgt, bool llc_coherent);
void vpu_mmu_context_unmap_sgt(struct vpu_device *vdev, struct vpu_mmu_context *ctx,
			       u64 vpu_addr, struct sg_table *sgt);

#endif /* __VPU_MMU_CONTEXT_H__ */
