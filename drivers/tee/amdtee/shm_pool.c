// SPDX-License-Identifier: MIT
/*
 * Copyright 2019 Advanced Micro Devices, Inc.
 */

#include <linux/slab.h>
#include <linux/tee_drv.h>
#include <linux/psp-sev.h>
#include "amdtee_private.h"

DEFINE_MUTEX(wm_mutex);

static int pool_op_alloc(struct tee_shm_pool_mgr *poolm, struct tee_shm *shm,
			 size_t size)
{
	unsigned int order = get_order(size);
	unsigned long va = 0;
	int rc;
	int a = -1;

	mutex_lock(&wm_mutex);
	if (order == 8 || order == 9) {
		/* Find the first valid entry */
		for (a = 0; a < BUFER_ENTRY_CNT; a++) {
			if (poolm->bufs[a].valid && poolm->bufs[a].va) {
				poolm->bufs[a].valid = 0;
				va = poolm->bufs[a].va;
				memset(va, 0, 2*1024*1024);
				break;
			}
		}
		if (a == BUFER_ENTRY_CNT)
			printk("ERROR: pool cache empty\n");
	} else {
		va = __get_free_pages(GFP_KERNEL | __GFP_ZERO | __GFP_RETRY_MAYFAIL, order);
	}
	mutex_unlock(&wm_mutex);
	if (!va)
		return -ENOMEM;

	shm->kaddr = (void *)va;
	shm->paddr = __psp_pa((void *)va);
	shm->size = PAGE_SIZE << order;

	/* Map the allocated memory in to TEE */
	rc = amdtee_map_shmem(shm);
	if (rc) {
		printk("ERROR: failed map shmem\n");
		if (a == -1 || a == BUFER_ENTRY_CNT) {
			free_pages(va, order);
		} else {
			poolm->bufs[a].valid = 1;
		}
		shm->kaddr = NULL;
		return rc;
	}

	return 0;
}

static void pool_op_free(struct tee_shm_pool_mgr *poolm, struct tee_shm *shm)
{
	int a;

	/* Unmap the shared memory from TEE */
	amdtee_unmap_shmem(shm);

	/* if it;s from out va pool */
	mutex_lock(&wm_mutex);
	for (a = 0; a < BUFER_ENTRY_CNT; a++) {
		if ((unsigned long)shm->kaddr == poolm->bufs[a].va) {
			if (poolm->bufs[a].valid != 0) {
				printk("ERROR: double free in buf mgr\n");
			}
			poolm->bufs[a].valid = 1;
			break;
		}
	}
	mutex_unlock(&wm_mutex);
	if (a == BUFER_ENTRY_CNT)
		free_pages((unsigned long)shm->kaddr, get_order(shm->size));
	shm->kaddr = NULL;
}

static void pool_op_destroy_poolmgr(struct tee_shm_pool_mgr *poolm)
{
	kfree(poolm);
}

static const struct tee_shm_pool_mgr_ops pool_ops = {
	.alloc = pool_op_alloc,
	.free = pool_op_free,
	.destroy_poolmgr = pool_op_destroy_poolmgr,
};

static struct tee_shm_pool_mgr *pool_mem_mgr_alloc(void)
{
	struct tee_shm_pool_mgr *mgr = kzalloc(sizeof(*mgr), GFP_KERNEL);
	unsigned long va;
	int a;

	if (!mgr)
		return ERR_PTR(-ENOMEM);

	/* allocate buffers */
	mutex_lock(&wm_mutex);
	for (a = 0; a < BUFER_ENTRY_CNT; a++) {
		va = __get_free_pages(GFP_KERNEL | __GFP_ZERO, 9);
		if (va) {
			mgr->bufs[a].va = va;
			mgr->bufs[a].valid = 1;
		}
		printk("WM_ADDED: allocation result %d %lx\n", a, va);
	}
	mutex_unlock(&wm_mutex);

	mgr->ops = &pool_ops;

	return mgr;
}

struct tee_shm_pool *amdtee_config_shm(void)
{
	struct tee_shm_pool_mgr *priv_mgr;
	struct tee_shm_pool_mgr *dmabuf_mgr;
	void *rc;

	mutex_init(&wm_mutex);

	rc = pool_mem_mgr_alloc();
	if (IS_ERR(rc))
		return rc;
	priv_mgr = rc;

	rc = pool_mem_mgr_alloc();
	if (IS_ERR(rc)) {
		tee_shm_pool_mgr_destroy(priv_mgr);
		return rc;
	}
	dmabuf_mgr = rc;

	rc = tee_shm_pool_alloc(priv_mgr, dmabuf_mgr);
	if (IS_ERR(rc)) {
		tee_shm_pool_mgr_destroy(priv_mgr);
		tee_shm_pool_mgr_destroy(dmabuf_mgr);
	}

	return rc;
}
