/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright (c) 2018, The Linux Foundation. All rights reserved. */

#include "msm_gem.h"
#include "a6xx_gpu.h"
#include "a6xx_gmu.xml.h"

/* Write the most recent wptr for the given ring into the hardware */
static inline void update_wptr(struct msm_gpu *gpu, struct msm_ringbuffer *ring)
{
	unsigned long flags;
	uint32_t wptr;

	if (!ring)
		return;

	spin_lock_irqsave(&ring->lock, flags);
	wptr = get_wptr(ring);
	spin_unlock_irqrestore(&ring->lock, flags);

	gpu_write(gpu, REG_A6XX_CP_RB_WPTR, wptr);
}

/* Return the highest priority ringbuffer with something in it */
static struct msm_ringbuffer *get_next_ring(struct msm_gpu *gpu)
{
	unsigned long flags;
	int i;

	for (i = 0; i < gpu->nr_rings; i++) {
		bool empty;
		struct msm_ringbuffer *ring = gpu->rb[i];

		spin_lock_irqsave(&ring->lock, flags);
		empty = (get_wptr(ring) == ring->memptrs->rptr);
		spin_unlock_irqrestore(&ring->lock, flags);

		if (!empty)
			return ring;
	}

	return NULL;
}

static void a6xx_preempt_timer(unsigned long data)
{
	struct a6xx_gpu *a6xx_gpu = (struct a6xx_gpu *) data;
	struct msm_gpu *gpu = &a6xx_gpu->base.base;
	struct drm_device *dev = gpu->dev;
	struct msm_drm_private *priv = dev->dev_private;

	if (!adreno_try_preempt_state(&a6xx_gpu->preempt_state,
				PREEMPT_TRIGGERED, PREEMPT_FAULTED))
		return;

	dev_err(dev->dev, "%s: preemption timed out\n", gpu->name);
	queue_work(priv->wq, &gpu->recover_work);
}

void a6xx_preempt_irq(struct msm_gpu *gpu)
{
	uint32_t status;
	struct adreno_gpu *adreno_gpu = to_adreno_gpu(gpu);
	struct a6xx_gpu *a6xx_gpu = to_a6xx_gpu(adreno_gpu);
	struct drm_device *dev = gpu->dev;
	struct msm_drm_private *priv = dev->dev_private;

	if (!adreno_try_preempt_state(&a6xx_gpu->preempt_state,
				PREEMPT_TRIGGERED, PREEMPT_PENDING))
		return;

	/* Delete the preemption watchdog timer */
	del_timer(&a6xx_gpu->preempt_timer);

	/*
	 * The hardware should be setting the stop bit of CP_CONTEXT_SWITCH_CNTL
	 * to zero before firing the interrupt, but there is a non zero chance
	 * of a hardware condition or a software race that could set it again
	 * before we have a chance to finish. If that happens, log and go for
	 * recovery
	 */
	status = gpu_read(gpu, REG_A6XX_CP_CONTEXT_SWITCH_CNTL);
	if (unlikely(status & 0x1)) {
		adreno_set_preempt_state(&a6xx_gpu->preempt_state,
				PREEMPT_FAULTED);
		dev_err(dev->dev, "%s: Preemption failed to complete\n",
			gpu->name);
		queue_work(priv->wq, &gpu->recover_work);
		return;
	}

	a6xx_gpu->cur_ring = a6xx_gpu->next_ring;
	a6xx_gpu->next_ring = NULL;

	update_wptr(gpu, a6xx_gpu->cur_ring);

	adreno_set_preempt_state(&a6xx_gpu->preempt_state, PREEMPT_NONE);
}

void a6xx_preempt_hw_init(struct msm_gpu *gpu)
{
	struct adreno_gpu *adreno_gpu = to_adreno_gpu(gpu);
	struct a6xx_gpu *a6xx_gpu = to_a6xx_gpu(adreno_gpu);
	int i;

	/* No preemption if we only have one ring */
	if (gpu->nr_rings == 1)
		return;

	for (i = 0; i < gpu->nr_rings; i++) {
		a6xx_gpu->preempt[i]->wptr = 0;
		a6xx_gpu->preempt[i]->rptr = 0;
		a6xx_gpu->preempt[i]->info = 0;
		a6xx_gpu->preempt[i]->data = 0;
		a6xx_gpu->preempt[i]->rbase = gpu->rb[i]->iova;
	}

	/* Write a 0 to signal that we aren't switching pagetables */
	gpu_write64(gpu, REG_A6XX_CP_CONTEXT_SWITCH_SMMU_INFO_LO,
		REG_A6XX_CP_CONTEXT_SWITCH_SMMU_INFO_HI, 0);

	/* Enable the GMEM save/restore feature for preemption */
	gpu_write(gpu, REG_A6XX_RB_CONTEXT_SWITCH_GMEM_SAVE_RESTORE, 0x1);

	/* Reset the preemption state */
	adreno_set_preempt_state(&a6xx_gpu->preempt_state, PREEMPT_NONE);

	/* Always come up on rb 0 */
	a6xx_gpu->cur_ring = gpu->rb[0];
}

#define FENCE_STATUS_WRITEDROPPED0_MASK 0x1
#define FENCE_STATUS_WRITEDROPPED1_MASK 0x2
void a6xx_preempt_trigger(struct msm_gpu *gpu)
{
	struct adreno_gpu *adreno_gpu = to_adreno_gpu(gpu);
	struct a6xx_gpu *a6xx_gpu = to_a6xx_gpu(adreno_gpu);
	unsigned long flags;
	struct msm_ringbuffer *ring;
	uint64_t user_ctx_iova;
	unsigned int cntl;

	if (gpu->nr_rings == 1)
		return;

	/*
	 * Try to start preemption by moving from NONE to START. If
	 * unsuccessful, a preemption is already in flight
	 */
	if (!adreno_try_preempt_state(&a6xx_gpu->preempt_state,
				PREEMPT_NONE, PREEMPT_START))
		return;

	cntl = (((a6xx_gpu->preempt_level << 6) & 0xC0) |
		((a6xx_gpu->skip_save_restore << 9) & 0x200) |
		((a6xx_gpu->uses_gmem << 8) & 0x100) | 0x1);

	/* Get the next ring to preempt to */
	ring = get_next_ring(gpu);

	/*
	 * If no ring is populated or the highest priority ring is the current
	 * one do nothing except to update the wptr to the latest and greatest
	 */
	if (!ring || (a6xx_gpu->cur_ring == ring)) {
		adreno_set_preempt_state(&a6xx_gpu->preempt_state,
				PREEMPT_ABORT);
		update_wptr(gpu, a6xx_gpu->cur_ring);
		adreno_set_preempt_state(&a6xx_gpu->preempt_state,
				PREEMPT_NONE);
		return;
	}

	spin_lock_irqsave(&ring->lock, flags);
	a6xx_gpu->preempt[ring->id]->wptr = get_wptr(ring);
	spin_unlock_irqrestore(&ring->lock, flags);

	/*
	 * The GPU power collapsing between the following preemption register
	 * writes can lead to a prolonged preemption trigger sequence, so we
	 * set a keepalive bit to make sure the GPU is not power collapsed by
	 * the GMU during this time. The first fenced write will make sure to
	 * wake up the GPU(if it was power collapsed) and from there on it is
	 * not going to be power collapsed until we close the keepalive window
	 * by resetting the keepalive bit.
	 */
	gmu_rmw(&a6xx_gpu->gmu, REG_A6XX_GMU_AO_SPARE_CNTL, 0x0, 0x2);

	a6xx_gmu_fenced_write(a6xx_gpu,
		REG_A6XX_CP_CONTEXT_SWITCH_PRIV_NON_SECURE_RESTORE_ADDR_LO,
		lower_32_bits(a6xx_gpu->preempt_iova[ring->id]),
		FENCE_STATUS_WRITEDROPPED1_MASK);

	a6xx_gmu_fenced_write(a6xx_gpu,
		REG_A6XX_CP_CONTEXT_SWITCH_PRIV_NON_SECURE_RESTORE_ADDR_HI,
		upper_32_bits(a6xx_gpu->preempt_iova[ring->id]),
		FENCE_STATUS_WRITEDROPPED1_MASK);

	/*
	 * Use the user context iova from the scratch memory that the CP may
	 * have written as part of the ring switch out.
	 */
	user_ctx_iova = *((uint64_t *)a6xx_gpu->scratch_ptr + ring->id);

	a6xx_gmu_fenced_write(a6xx_gpu,
		REG_A6XX_CP_CONTEXT_SWITCH_NON_PRIV_RESTORE_ADDR_LO,
		lower_32_bits(user_ctx_iova),
		FENCE_STATUS_WRITEDROPPED1_MASK);

	a6xx_gmu_fenced_write(a6xx_gpu,
		REG_A6XX_CP_CONTEXT_SWITCH_NON_PRIV_RESTORE_ADDR_HI,
		upper_32_bits(user_ctx_iova),
		FENCE_STATUS_WRITEDROPPED1_MASK);

	a6xx_gpu->next_ring = ring;

	/* Start a timer to catch a stuck preemption */
	mod_timer(&a6xx_gpu->preempt_timer, jiffies + msecs_to_jiffies(10000));

	/* Set the preemption state to triggered */
	adreno_set_preempt_state(&a6xx_gpu->preempt_state, PREEMPT_TRIGGERED);

	/* Make sure everything is written before hitting the button */
	wmb();

	/* Trigger the preemption */
	a6xx_gmu_fenced_write(a6xx_gpu, REG_A6XX_CP_CONTEXT_SWITCH_CNTL, cntl,
		FENCE_STATUS_WRITEDROPPED1_MASK);

	/* Close the GPU keelaplive window */
	gmu_rmw(&a6xx_gpu->gmu, REG_A6XX_GMU_AO_SPARE_CNTL, 0x2, 0x0);
}

static int preempt_init_ring(struct a6xx_gpu *a6xx_gpu,
		struct msm_ringbuffer *ring)
{
	struct adreno_gpu *adreno_gpu = &a6xx_gpu->base;
	struct msm_gpu *gpu = &adreno_gpu->base;
	struct a6xx_preempt_record *ptr;
	struct drm_gem_object *bo = NULL;
	u64 iova = 0;

	ptr = msm_gem_kernel_new(gpu->dev,
		A6XX_PREEMPT_RECORD_SIZE + A6XX_PREEMPT_COUNTER_SIZE,
		MSM_BO_UNCACHED, gpu->aspace, &bo, &iova);

	if (IS_ERR(ptr))
		return PTR_ERR(ptr);

	a6xx_gpu->preempt_bo[ring->id] = bo;
	a6xx_gpu->preempt_iova[ring->id] = iova;
	a6xx_gpu->preempt[ring->id] = ptr;

	/* Set up the defaults on the preemption record */
	ptr->magic = A6XX_PREEMPT_RECORD_MAGIC;
	ptr->info = 0;
	ptr->data = 0;
	ptr->rptr = 0;
	ptr->wptr = 0;
	ptr->cntl = MSM_GPU_RB_CNTL_DEFAULT;
	ptr->rptr_addr = rbmemptr(ring, rptr);
	ptr->rbase = ring->iova;
	ptr->counter = iova + A6XX_PREEMPT_RECORD_SIZE;

	return 0;
}

void a6xx_preempt_fini(struct msm_gpu *gpu)
{
	struct adreno_gpu *adreno_gpu = to_adreno_gpu(gpu);
	struct a6xx_gpu *a6xx_gpu = to_a6xx_gpu(adreno_gpu);
	int i;

	for (i = 0; i < gpu->nr_rings; i++) {
		if (!a6xx_gpu->preempt_bo[i])
			continue;

		msm_gem_put_vaddr(a6xx_gpu->preempt_bo[i]);

		if (a6xx_gpu->preempt_iova[i])
			msm_gem_put_iova(a6xx_gpu->preempt_bo[i], gpu->aspace);

		drm_gem_object_unreference(a6xx_gpu->preempt_bo[i]);
		a6xx_gpu->preempt_bo[i] = NULL;
	}
}

void a6xx_preempt_init(struct msm_gpu *gpu)
{
	struct adreno_gpu *adreno_gpu = to_adreno_gpu(gpu);
	struct a6xx_gpu *a6xx_gpu = to_a6xx_gpu(adreno_gpu);
	int i;

	/* No preemption if we only have one ring */
	if (gpu->nr_rings <= 1)
		return;

	for (i = 0; i < gpu->nr_rings; i++) {
		if (preempt_init_ring(a6xx_gpu, gpu->rb[i]))
			goto fail;
	}

	/* TODO: make this configurable? */
	/*
	 * Use L1 preemption level which is preemption at either the draw call
	 * level or the bin boundary level
	 */
	a6xx_gpu->preempt_level = 1;
	a6xx_gpu->uses_gmem = 1;
	/*
	 * Skip CP save and restore when preempting between bins, use
	 * this only when the preemption level is 1
	 */
	a6xx_gpu->skip_save_restore = 1;

	a6xx_gpu->scratch_ptr  = msm_gem_kernel_new(gpu->dev,
			gpu->nr_rings * sizeof(uint64_t), MSM_BO_WC,
			gpu->aspace, &a6xx_gpu->scratch_bo, &a6xx_gpu->scratch_iova);

	if (IS_ERR(a6xx_gpu->scratch_ptr))
		goto fail;

	setup_timer(&a6xx_gpu->preempt_timer, a6xx_preempt_timer,
			(unsigned long) a6xx_gpu);

	return;
fail:
	/*
	 * On any failure our adventure is over. Clean up and
	 * set nr_rings to 1 to force preemption off
	 */
	a6xx_preempt_fini(gpu);
	gpu->nr_rings = 1;

	return;
}

void a6xx_preempt_submitqueue_close(struct msm_gpu *gpu,
		struct msm_gpu_submitqueue *queue)
{
	if (!queue->bo)
		return;

	msm_gem_put_iova(queue->bo, gpu->aspace);
	msm_gem_put_vaddr(queue->bo);
	drm_gem_object_unreference_unlocked(queue->bo);
}

int a6xx_preempt_submitqueue_setup(struct msm_gpu *gpu,
		struct msm_gpu_submitqueue *queue)
{
	void *ptr;

	/*
	 * Create a per submitqueue buffer for the CP to save and restore user
	 * specific information such as the VPC streamout data.
	 */
	ptr = msm_gem_kernel_new(gpu->dev, A6XX_PREEMPT_USER_RECORD_SIZE,
			MSM_BO_WC, gpu->aspace, &queue->bo, &queue->bo_iova);

	if (IS_ERR(ptr))
		return PTR_ERR(ptr);

	return 0;
}
