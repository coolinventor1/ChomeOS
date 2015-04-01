#ifndef __GK20A_MMU_PRIV__
#define __GK20A_MMU_PRIV__

#include <subdev/fb.h>
#include <subdev/mmu.h>

#include "gf100.h"

#ifdef __KERNEL__
#include <linux/radix-tree.h>
#endif

struct gk20a_mmu_priv {
	struct nvkm_mmu base;

	/*
	 * Data structures for big page management
	 *
	 * This tree is intended to be used to track all the buffers from all
	 * the clients. One buffer might be shared between clients, and the
	 * clients would map the buffer on their own virtual memory address.
	 * To prevent assigning different IOMMU addresses to the same buffer
	 * which is imported by different clients, we return the existing IOMMU
	 * entries which is maintained by this tree.
	 *
	 * The MMU lock should be held when accessing this tree, so we don't
	 * need a lock here.
	 */
	struct radix_tree_root page_tree;
};

int gk20a_mmu_ctor(struct nvkm_object *parent, struct nvkm_object *engine,
	       struct nvkm_oclass *oclass, void *data, u32 size,
	       struct nvkm_object **pobject);
#endif
