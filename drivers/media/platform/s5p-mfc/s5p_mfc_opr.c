/*
 * drivers/media/platform/s5p-mfc/s5p_mfc_opr.c
 *
 * Samsung MFC (Multi Function Codec - FIMV) driver
 * This file contains hw related functions.
 *
 * Kamil Debski, Copyright (c) 2012 Samsung Electronics Co., Ltd.
 * http://www.samsung.com/
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include "s5p_mfc_debug.h"
#include "s5p_mfc_opr.h"
#include "s5p_mfc_opr_v5.h"
#include "s5p_mfc_opr_v6.h"
#include "s5p_mfc_ctrl.h"
#include "s5p_mfc_intr.h"
#include "s5p_mfc_pm.h"

static void s5p_mfc_try_run(struct s5p_mfc_dev *dev);

void s5p_mfc_init_hw_ops(struct s5p_mfc_dev *dev)
{
	if (IS_MFCV6(dev))
		dev->mfc_ops = s5p_mfc_init_hw_ops_v6();
	else
		dev->mfc_ops = s5p_mfc_init_hw_ops_v5();
	dev->mfc_ops->try_run = s5p_mfc_try_run;
}

void s5p_mfc_init_regs(struct s5p_mfc_dev *dev)
{
	if (IS_MFCV6(dev))
		dev->mfc_regs = s5p_mfc_init_regs_v6_plus(dev);
}

void s5p_mfc_init_hw_ctrls(struct s5p_mfc_dev *dev)
{
	if (IS_MFCV6(dev))
		dev->mfc_ctrl_ops = s5p_mfc_init_hw_ctrl_ops_v6_plus();
	else
		dev->mfc_ctrl_ops = s5p_mfc_init_hw_ctrl_ops_v5();
}

int s5p_mfc_alloc_priv_buf(struct device *dev, struct s5p_mfc_priv_buf *b,
				size_t size, bool needs_cpu_access)
{
	void *token;
	dma_addr_t dma;
	DEFINE_DMA_ATTRS(attrs);

	mfc_debug(3, "Allocating priv buffer of size: %d\n", size);

	/* We shouldn't normally allocate on top of previously-allocated buffer,
	 * but if we happen to, at least free it first. */
	WARN_ON(b->token);
	s5p_mfc_release_priv_buf(dev, b);

	if (!needs_cpu_access)
		dma_set_attr(DMA_ATTR_NO_KERNEL_MAPPING, &attrs);

	token = dma_alloc_attrs(dev, size, &dma, GFP_KERNEL, &attrs);
	if (!token) {
		mfc_err("Allocating private buffer of size %d failed\n", size);
		return -ENOMEM;
	}

	if (needs_cpu_access)
		b->virt = token;

	b->dma = dma;
	b->size = size;
	b->attrs = attrs;
	b->token = token;

	mfc_debug(3, "Allocated dma_addr %08x mapped to %p\n", b->dma, b->virt);
	return 0;
}

void s5p_mfc_release_priv_buf(struct device *dev, struct s5p_mfc_priv_buf *b)
{
	if (b->token)
		dma_free_attrs(dev, b->size, b->token, b->dma, &b->attrs);

	memset(b, 0, sizeof(*b));
}

static inline int s5p_mfc_get_new_ctx(u64 work_bits, int curr_ctx)
{
	int new_ctx;

	work_bits = ror64(work_bits, curr_ctx + 1);
	new_ctx = fls64(work_bits) + curr_ctx;
	return new_ctx >= 64 ? new_ctx - 64 : new_ctx;
}

/* Try running an operation on hardware */
static void s5p_mfc_try_run(struct s5p_mfc_dev *dev)
{
	struct s5p_mfc_ctx *ctx;
	unsigned long flags;
	u64 work_bits;

	mfc_debug(1, "Try run dev: %p\n", dev);

	for (;;) {
		spin_lock_irqsave(&dev->condlock, flags);
		work_bits = dev->ctx_work_bits;
		spin_unlock_irqrestore(&dev->condlock, flags);

		/* Others may request the the work_bit and call try_run, it
		 * will fail if someone already take the hw_lock. To ensure no
		 * request is missed, the hw_lock's owner is responsible to
		 * check the condition again after release the hw_lock. */
		if (work_bits == 0) {
			mfc_debug(1, "No ctx is scheduled to be run.\n");
			break;
		}

		if (test_bit(0, &dev->enter_suspend)) {
			mfc_debug(1, "Entering suspend so do not "
				     "schedule any jobs\n");
			break;
		}

		/* Check whether hardware is not running */
		if (s5p_mfc_hw_trylock(dev)) {
			/* This is perfectly ok, the scheduled ctx should
			 * wait */
			mfc_debug(1, "Couldn't lock HW.\n");
			return;
		}

		if (test_and_set_bit(0, &dev->clk_flag) == 0)
			s5p_mfc_clock_on(dev);

		/* Choose the context to run */
		mfc_debug(2, "Previos context: %d (bits %08lx)\n",
			dev->curr_ctx, (unsigned long) work_bits);
		dev->curr_ctx = s5p_mfc_get_new_ctx(work_bits, dev->curr_ctx);

		mfc_debug(1, "New context: %d\n", dev->curr_ctx);
		ctx = dev->ctx[dev->curr_ctx];
		mfc_debug(1, "Seting new context to %p\n", ctx);
		/* Got context to run in ctx */
		mfc_debug(1, "ctx->dst_queue_cnt=%d ctx->dpb_count=%d "
			"ctx->src_queue_cnt=%d\n",
			ctx->dst_queue_cnt, ctx->dpb_count, ctx->src_queue_cnt);
		mfc_debug(1, "ctx->state=%d\n", ctx->state);

		s5p_mfc_clean_ctx_int_flags(ctx);

		if (!s5p_mfc_hw_call(dev->mfc_ops, try_run_internal, ctx))
			return;

		/* Command fail, clear the work bit and try next ctx. */
		clear_work_bit_irqsave(ctx);
		s5p_mfc_hw_unlock(dev);
	}

	/* If no one is using the hw, turn the clock off. */
	if (!s5p_mfc_hw_trylock(dev)) {
		if (test_and_clear_bit(0, &dev->clk_flag))
			s5p_mfc_clock_off(dev);
		s5p_mfc_hw_unlock(dev);
	}
}

