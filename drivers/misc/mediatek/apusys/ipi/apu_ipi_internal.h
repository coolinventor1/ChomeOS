/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#ifndef __APU_IPI_INTERNAL_H__
#define __APU_IPI_INTERNAL_H__

extern u32 g_apu_ipi_klog;

enum {
	IPI_DBG_HW	= 0x1,
	IPI_DBG_FLW	= 0x2,
};

#define APU_IPI_PREFIX	"[apu_ipi]"

static inline int ipi_debug_on(int mask)
{
	return g_apu_ipi_klog & mask;
}

#define ipi_debug(mask, x, ...)						\
	do {								\
		if (ipi_debug_on(mask))					\
			pr_info(APU_IPI_PREFIX " %s/%d " x,		\
				__func__, __LINE__, ##__VA_ARGS__);	\
	} while (0)

#define ipi_drv_info(x, args...) \
	pr_info(APU_IPI_PREFIX "%s " x, __func__, ##args)
#define ipi_drv_warn(x, args...) \
	pr_warn(APU_IPI_PREFIX "[warn] %s " x, __func__, ##args)
#define ipi_drv_err(x, args...) \
	pr_err(APU_IPI_PREFIX "[error] %s " x, __func__, ##args)

#define ipi_hw_debug(x, ...)	ipi_debug(IPI_DBG_HW, x, ##__VA_ARGS__)
#define ipi_flw_debug(x, ...)	ipi_debug(IPI_DBG_FLW, x, ##__VA_ARGS__)

#endif /* __APU_IPI_INTERNAL_H__ */

