/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright © 2020-2022 Intel Corporation
 */
#ifndef __VPU_GEM_H__
#define __VPU_GEM_H__

#include <drm/drm_gem.h>
#include <drm/drm_mm.h>

struct dma_buf;
struct vpu_bo_ops;
struct vpu_file_priv;

struct vpu_bo {
	struct drm_gem_object base;
	const struct vpu_bo_ops *ops;

	struct vpu_mmu_context *ctx;
	struct list_head ctx_node;
	struct drm_mm_node mm_node;

	struct mutex lock; /* Protects: pages, sgt, mmu_mapped */
	struct sg_table *sgt;
	struct page **pages;
	bool mmu_mapped;

	void *kvaddr;
	u64 vpu_addr;
	u32 handle;
	u32 flags;
	uintptr_t user_ptr;
};

enum vpu_bo_type {
	VPU_BO_TYPE_SHMEM = 1,
	VPU_BO_TYPE_USERPTR,
	VPU_BO_TYPE_INTERNAL,
	VPU_BO_TYPE_PRIME,
};

struct vpu_bo_ops {
	enum vpu_bo_type type;
	const char *name;
	int (*alloc_pages)(struct vpu_bo *bo);
	void (*free_pages)(struct vpu_bo *bo);
	int (*map_pages)(struct vpu_bo *bo);
	void (*unmap_pages)(struct vpu_bo *bo);
};

int vpu_bo_pin(struct vpu_bo *bo);
void vpu_bo_remove_all_bos_from_context(struct vpu_mmu_context *ctx);
void vpu_bo_list(struct drm_device *dev, struct drm_printer *p);
void vpu_bo_list_print(struct drm_device *dev);

struct vpu_bo *
vpu_bo_alloc_internal(struct vpu_device *vdev, u64 vpu_addr, u64 size, bool cached);
void vpu_bo_free_internal(struct vpu_bo *bo);
int vpu_bo_vremap_internal(struct vpu_device *vdev, struct vpu_bo *bo, bool cached);
struct drm_gem_object *vpu_gem_prime_import(struct drm_device *dev, struct dma_buf *dma_buf);
void vpu_bo_unmap_sgt_and_remove_from_context(struct vpu_bo *bo);

int vpu_bo_create_ioctl(struct drm_device *dev, void *data, struct drm_file *file);
int vpu_bo_info_ioctl(struct drm_device *dev, void *data, struct drm_file *file);
int vpu_bo_userptr_ioctl(struct drm_device *dev, void *data, struct drm_file *file);
int vpu_bo_wait_ioctl(struct drm_device *dev, void *data, struct drm_file *file);

static inline struct vpu_bo *to_vpu_bo(struct drm_gem_object *obj)
{
	return container_of(obj, struct vpu_bo, base);
}

static inline struct page *vpu_bo_get_page(struct vpu_bo *bo, u64 offset)
{
	if (offset > bo->base.size || !bo->pages)
		return NULL;

	return bo->pages[offset / PAGE_SIZE];
}

static inline bool vpu_bo_is_cached(struct vpu_bo *bo)
{
	return !(bo->flags & DRM_VPU_BO_UNCACHED);
}

static inline struct vpu_device *vpu_bo_to_vdev(struct vpu_bo *bo)
{
	return bo->base.dev->dev_private;
}

static inline void *vpu_to_cpu_addr(struct vpu_bo *bo, u32 vpu_addr)
{
	if (vpu_addr < bo->vpu_addr)
		return NULL;

	if (vpu_addr >= (bo->vpu_addr + bo->base.size))
		return NULL;

	return bo->kvaddr + (vpu_addr - bo->vpu_addr);
}

static inline u32 cpu_to_vpu_addr(struct vpu_bo *bo, void *cpu_addr)
{
	if (cpu_addr < bo->kvaddr)
		return 0;

	if (cpu_addr >= (bo->kvaddr + bo->base.size))
		return 0;

	return bo->vpu_addr + (cpu_addr - bo->kvaddr);
}

#endif /* __VPU_GEM_H__ */
