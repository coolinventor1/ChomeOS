/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef __MTK_APU_MDW_IMPORT_H__
#define __MTK_APU_MDW_IMPORT_H__

int mdw_rvs_mem_alloc(uint32_t type, uint32_t size,
	uint64_t *addr, uint32_t *sid);
int mdw_rvs_mem_free(uint32_t sid);
int mdw_rvs_mem_import(uint64_t session, uint32_t sid);
int mdw_rvs_mem_unimport(uint64_t session, uint32_t sid);
int mdw_rvs_mem_map(uint64_t session, uint32_t sid, uint64_t *vaddr);
int mdw_rvs_mem_unmap(uint64_t session, uint32_t sid);

#endif
