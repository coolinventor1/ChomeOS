// SPDX-License-Identifier: MIT
/*
 * Copyright 2023 Advanced Micro Devices, Inc.
 */

#if IS_BUILTIN(CONFIG_AMDTEE) && IS_ENABLED(CONFIG_CMA)

#define pr_fmt(fmt) "%s: " fmt, __func__

#include <linux/cma.h>
#include <linux/mm.h>
#include <linux/tee_drv.h>
#include "shm_pool_cma.h"

static struct cma *amdtee_cma;
unsigned long amdtee_cma_size __initdata = CONFIG_AMDTEE_CMA_SIZE * SZ_1M;

static int __init early_parse_amdtee_cma(char *p)
{
	int cmd_size;

	if (!p)
		return 1;

	cmd_size = memparse(p, NULL);
	if (cmd_size >= 4 && cmd_size <= 256)
		amdtee_cma_size = cmd_size * SZ_1M;
	else
		pr_err("invalid amdtee_cma size: %lu\n", amdtee_cma_size);

	return 0;
}
early_param("amdtee_cma", early_parse_amdtee_cma);

void __init amdtee_cma_reserve(void)
{
	int ret;

	ret = cma_declare_contiguous(0, amdtee_cma_size, 0, 0, 0, false, "amdtee", &amdtee_cma);
	if (ret)
		pr_err("Failed to reserve CMA region of size %lu\n", amdtee_cma_size);
	else
		pr_info("Reserved %lu bytes CMA for amdtee\n", amdtee_cma_size);
}

unsigned long amdtee_alloc_from_cma(struct tee_shm *shm, unsigned int order)
{
	struct page *page = NULL;
	unsigned long va = 0;
	int nr_pages = 0;

	if (amdtee_cma) {
		nr_pages = 1 << order;
		page = cma_alloc(amdtee_cma, nr_pages, 0, false);
		if (page)
			va = (unsigned long)page_to_virt(page);
		else
			pr_debug("failed to allocate from CMA region\n");
	} else {
		pr_debug("CMA region is not available\n");
	}
	return va;
}

void amdtee_free_from_cma(struct tee_shm *shm)
{
	struct page *page;
	int nr_pages = 0;

	if (amdtee_cma) {
		nr_pages = 1 << get_order(shm->size);
		page = virt_to_page(shm->kaddr);
		cma_release(amdtee_cma, page, nr_pages);
	} else {
		pr_err("CMA region is not available\n");
	}
}
#endif /* IS_BUILTIN(CONFIG_AMDTEE) && IS_ENABLED(CONFIG_CMA) */
