/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright © 2020-2022 Intel Corporation
 */

#ifndef __VPU_MMU_H__
#define __VPU_MMU_H__

#include <linux/irqreturn.h>

struct vpu_device;

struct vpu_mmu_cdtab {
	void *base;
	dma_addr_t dma;
};

struct vpu_mmu_strtab {
	void *base;
	dma_addr_t dma;
	u64 dma_q;
	u32 base_cfg;
};

struct vpu_mmu_queue {
	void *base;
	dma_addr_t dma;
	u64 dma_q;
	u32 prod;
	u32 cons;
};

struct vpu_mmu_info {
	struct mutex lock; /* Protects cdtab, strtab, cmdq, on */
	struct vpu_mmu_cdtab cdtab;
	struct vpu_mmu_strtab strtab;
	struct vpu_mmu_queue cmdq;
	struct vpu_mmu_queue evtq;
	bool on;
};

int vpu_mmu_init(struct vpu_device *vdev);
void vpu_mmu_fini(struct vpu_device *vdev);
void vpu_mmu_disable(struct vpu_device *vdev);
int vpu_mmu_enable(struct vpu_device *vdev);
int vpu_mmu_set_pgtable(struct vpu_device *vdev, int ssid, struct vpu_mmu_pgtable *pgtable);
void vpu_mmu_clear_pgtable(struct vpu_device *vdev, int ssid);
int vpu_mmu_invalidate_tlb(struct vpu_device *vdev, u16 ssid);

irqreturn_t vpu_mmu_irq_evtq_handler(struct vpu_device *vdev);
irqreturn_t vpu_mmu_irq_gerr_handler(struct vpu_device *vdev);

#endif /* __VPU_MMU_H__ */
