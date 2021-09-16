// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/delay.h>
#include <linux/netdevice.h>
#include <linux/sched.h>
#include <linux/wait.h>

#include "t7xx_skb_util.h"

#define CCCI_NET_MTU        1500
#define SKB_POOL_SIZE_64K   50
#define SKB_POOL_SIZE_4K    256
#define SKB_POOL_SIZE_16    64

/* reload pool if pool size dropped below 1/RELOAD_TH */
#define RELOAD_TH           3

static struct ccci_skb_queue skb_pool_64k;
static struct ccci_skb_queue skb_pool_4k;
static struct ccci_skb_queue skb_pool_16;
static struct workqueue_struct *pool_reload_work_queue;

static struct sk_buff *alloc_skb_from_pool(size_t size)
{
	struct sk_buff *skb = NULL;

	if (size > SKB_4K)
		skb = ccci_skb_dequeue(&skb_pool_64k);
	else if (size > SKB_16)
		skb = ccci_skb_dequeue(&skb_pool_4k);
	else if (size > 0)
		skb = ccci_skb_dequeue(&skb_pool_16);

	return skb;
}

static struct sk_buff *alloc_skb_from_kernel(size_t size, gfp_t gfp_mask)
{
	struct sk_buff *skb = NULL;

	if (size > SKB_4K)
		skb = __dev_alloc_skb(SKB_64K, gfp_mask);
	else if (size > SKB_1_5K)
		skb = __dev_alloc_skb(SKB_4K, gfp_mask);
	else if (size > SKB_16)
		skb = __dev_alloc_skb(SKB_1_5K, gfp_mask);
	else if (size > 0)
		skb = __dev_alloc_skb(SKB_16, gfp_mask);

	return skb;
}

struct sk_buff *ccci_skb_dequeue(struct ccci_skb_queue *queue)
{
	struct sk_buff *skb;
	unsigned long flags;

	spin_lock_irqsave(&queue->skb_list.lock, flags);
	skb = __skb_dequeue(&queue->skb_list);
	if (queue->max_occupied < queue->max_len - queue->skb_list.qlen)
		queue->max_occupied = queue->max_len - queue->skb_list.qlen;

	queue->deq_count++;
	if (queue->pre_filled && queue->skb_list.qlen <
		queue->max_len / RELOAD_TH)
		queue_work(pool_reload_work_queue, &queue->reload_work);

	spin_unlock_irqrestore(&queue->skb_list.lock, flags);

	return skb;
}

void ccci_skb_enqueue(struct ccci_skb_queue *queue, struct sk_buff *skb)
{
	unsigned long flags;

	spin_lock_irqsave(&queue->skb_list.lock, flags);
	if (queue->skb_list.qlen < queue->max_len) {
		queue->enq_count++;
		__skb_queue_tail(&queue->skb_list, skb);
		if (queue->skb_list.qlen > queue->max_history)
			queue->max_history = queue->skb_list.qlen;
	} else {
		dev_kfree_skb_any(skb);
	}
	spin_unlock_irqrestore(&queue->skb_list.lock, flags);
}

int ccci_skb_queue_alloc(struct ccci_skb_queue *queue,
			 size_t skb_size, size_t max_len, bool fill)
{
	int i;

	skb_queue_head_init(&queue->skb_list);
	queue->max_len = max_len;
	if (fill) {
		for (i = 0; i < queue->max_len; i++) {
			struct sk_buff *skb = alloc_skb_from_kernel(skb_size, GFP_KERNEL);

			if (!skb) {
				while ((skb = skb_dequeue(&queue->skb_list)))
					dev_kfree_skb_any(skb);
				return -ENOMEM;
			}

			skb_queue_tail(&queue->skb_list, skb);
		}
		queue->pre_filled = 1;
	} else {
		queue->pre_filled = 0;
	}
	queue->max_history = 0;

	return 0;
}

/**
 * __ccci_alloc_skb() - allocate memory for skb.
 * @size: allocation size
 * @from_pool: true to allocate from pool, false from kernel
 * @blocking : true for blocking operation
 *
 * Returns pointer to skb on success, NULL on failure.
 */
static struct sk_buff *__ccci_alloc_skb(size_t size, bool from_pool, bool blocking)
{
	struct ccci_buffer_ctrl *buf_ctrl;
	struct sk_buff *skb;
	int count = 0;

	if (!size || size > SKB_64K)
		return NULL;

	if (from_pool) {
 slow_retry:
		skb = alloc_skb_from_pool(size);
		if (!skb && blocking) {
			pr_err("from %ps skb pool is empty! size=%zu retry count=%d\n",
			       __builtin_return_address(0), size, count++);
			msleep(100);
			goto slow_retry;
		}
		if (skb && skb_headroom(skb) == NET_SKB_PAD) {
			buf_ctrl = skb_push(skb, sizeof(*buf_ctrl));
			buf_ctrl->head_magic = CCCI_BUF_MAGIC;
			buf_ctrl->policy = RECYCLE;
			buf_ctrl->ioc_override = 0;
			skb_pull(skb, sizeof(struct ccci_buffer_ctrl));
		} else {
			pr_err("skb %p: fill headroom fail!\n", skb);
		}
	} else {
		if (blocking) {
			skb = alloc_skb_from_kernel(size, GFP_KERNEL);
		} else {
			for (count = 0; count < 20; count++) {
				skb = alloc_skb_from_kernel(size, GFP_ATOMIC);
				if (skb)
					return skb;
			}
		}
	}

	return skb;
}

struct sk_buff *ccci_alloc_skb_from_pool(size_t size, bool blocking)
{
	return __ccci_alloc_skb(size, true, blocking);
}

struct sk_buff *ccci_alloc_skb(size_t size, bool blocking)
{
	return __ccci_alloc_skb(size, false, blocking);
}

void ccci_free_skb(struct sk_buff *skb)
{
	struct ccci_buffer_ctrl *buf_ctrl;
	enum data_policy policy = FREE;
	int offset;

	if (!skb)
		return;

	offset = NET_SKB_PAD - sizeof(*buf_ctrl);
	buf_ctrl = (struct ccci_buffer_ctrl *)(skb->head + offset);

	if (buf_ctrl->head_magic == CCCI_BUF_MAGIC) {
		policy = buf_ctrl->policy;
		memset(buf_ctrl, 0, sizeof(*buf_ctrl));
	}

	if (policy != RECYCLE || skb->dev ||
	    skb_size(skb) < NET_SKB_PAD + SKB_16)
		policy = FREE;

	switch (policy) {
	case RECYCLE:
		/* reset sk_buff (take __alloc_skb as ref.) */
		skb->data = skb->head;
		skb->len = 0;
		skb_reset_tail_pointer(skb);
		/* reserve memory as netdev_alloc_skb */
		skb_reserve(skb, NET_SKB_PAD);
		/* enqueue */
		if (skb_size(skb) < SKB_4K)
			ccci_skb_enqueue(&skb_pool_16, skb);
		else if (skb_size(skb) < SKB_64K)
			ccci_skb_enqueue(&skb_pool_4k, skb);
		else
			ccci_skb_enqueue(&skb_pool_64k, skb);
		break;
	case FREE:
		dev_kfree_skb_any(skb);
		break;
	}
}

static void reload_work_64k(struct work_struct *work)
{
	struct sk_buff *skb;

	while (skb_pool_64k.skb_list.qlen < SKB_POOL_SIZE_64K) {
		skb = alloc_skb_from_kernel(SKB_64K, GFP_KERNEL);
		if (skb)
			skb_queue_tail(&skb_pool_64k.skb_list, skb);
	}
}

static void reload_work_4k(struct work_struct *work)
{
	struct sk_buff *skb;

	while (skb_pool_4k.skb_list.qlen < SKB_POOL_SIZE_4K) {
		skb = alloc_skb_from_kernel(SKB_4K, GFP_KERNEL);
		if (skb)
			skb_queue_tail(&skb_pool_4k.skb_list, skb);
	}
}

static void reload_work_16(struct work_struct *work)
{
	struct sk_buff *skb;

	while (skb_pool_16.skb_list.qlen < SKB_POOL_SIZE_16) {
		skb = alloc_skb_from_kernel(SKB_16, GFP_KERNEL);
		if (skb)
			skb_queue_tail(&skb_pool_16.skb_list, skb);
	}
}

int ccci_skb_pool_alloc(void)
{
	struct sk_buff *skb;
	int ret;

	ret = ccci_skb_queue_alloc(&skb_pool_64k, SKB_64K, SKB_POOL_SIZE_64K, true);
	if (ret)
		return ret;
	ret = ccci_skb_queue_alloc(&skb_pool_4k, SKB_4K, SKB_POOL_SIZE_4K, true);
	if (ret)
		goto err_pool_4k;
	ret = ccci_skb_queue_alloc(&skb_pool_16, SKB_16, SKB_POOL_SIZE_16, true);
	if (ret)
		goto err_pool_16k;

	pool_reload_work_queue = alloc_workqueue("pool_reload_work",
						 WQ_UNBOUND | WQ_MEM_RECLAIM | WQ_HIGHPRI, 1);
	if (!pool_reload_work_queue) {
		ret = -ENOMEM;
		goto err_wq;
	}
	INIT_WORK(&skb_pool_64k.reload_work, reload_work_64k);
	INIT_WORK(&skb_pool_4k.reload_work, reload_work_4k);
	INIT_WORK(&skb_pool_16.reload_work, reload_work_16);

	return ret;

err_wq:
	while ((skb = skb_dequeue(&skb_pool_16.skb_list)))
		dev_kfree_skb_any(skb);
err_pool_16k:
	while ((skb = skb_dequeue(&skb_pool_4k.skb_list)))
		dev_kfree_skb_any(skb);
err_pool_4k:
	while ((skb = skb_dequeue(&skb_pool_64k.skb_list)))
		dev_kfree_skb_any(skb);

	return ret;
}

void ccci_skb_pool_free(void)
{
	struct ccci_skb_queue *queue;
	struct sk_buff *newsk;

	flush_work(&skb_pool_64k.reload_work);
	flush_work(&skb_pool_4k.reload_work);
	flush_work(&skb_pool_16.reload_work);

	if (pool_reload_work_queue) {
		flush_workqueue(pool_reload_work_queue);
		destroy_workqueue(pool_reload_work_queue);
	}
	queue = &skb_pool_64k;
	while ((newsk = skb_dequeue(&queue->skb_list)) != NULL)
		dev_kfree_skb_any(newsk);

	queue = &skb_pool_4k;
	while ((newsk = skb_dequeue(&queue->skb_list)) != NULL)
		dev_kfree_skb_any(newsk);

	queue = &skb_pool_16;

	while ((newsk = skb_dequeue(&queue->skb_list)) != NULL)
		dev_kfree_skb_any(newsk);
}
