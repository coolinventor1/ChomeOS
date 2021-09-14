/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#ifndef __MTK_APU_MDW_MEM_RSC_H__
#define __MTK_APU_MDW_MEM_RSC_H__

#define APU_MEM_DMA_MASK		0x00000003ffffffff

struct mdw_mem_rsc_mgr {
	struct device *dev;
};

void mdw_mem_rsc_register(struct device *dev);
void mdw_mem_rsc_unregister(void);
struct device *mdw_mem_rsc_get_dev(void);

#endif
