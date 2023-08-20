/* SPDX-License-Identifier: MIT */

/*
 * Copyright 2023 Advanced Micro Devices, Inc.
 */

#ifndef SHM_POOL_CMA_H
#define SHM_POOL_CMA_H

#if IS_BUILTIN(CONFIG_AMDTEE) && IS_ENABLED(CONFIG_CMA)

extern unsigned long amdtee_cma_size;

static inline unsigned long amdtee_get_cma_size(void)
{
	return amdtee_cma_size;
}

unsigned long amdtee_alloc_from_cma(struct tee_shm *shm, unsigned int order);

void amdtee_free_from_cma(struct tee_shm *shm);

#else /* IS_BUILTIN(CONFIG_AMDTEE) && IS_ENABLED(CONFIG_CMA) */

static inline unsigned long amdtee_get_cma_size(void)
{
	return 0;
}

static inline unsigned long amdtee_alloc_from_cma(struct tee_shm *shm, unsigned int order)
{
	return 0;
}

static inline void amdtee_free_from_cma(struct tee_shm *shm) { }

#endif /* IS_BUILTIN(CONFIG_AMDTEE) && IS_ENABLED(CONFIG_CMA) */
#endif /* SHM_POOL_CMA_H */
