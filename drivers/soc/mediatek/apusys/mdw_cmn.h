/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#ifndef __MTK_APU_MDW_CMN_H__
#define __MTK_APU_MDW_CMN_H__

#include <linux/printk.h>
#include <linux/seq_file.h>
#include <linux/time.h>

#include "mdw.h"



#if 1
#define mdw_drv_err printk
#define mdw_drv_warn printk
#define mdw_drv_info printk

#define mdw_drv_debug printk
#define mdw_flw_debug printk
#define mdw_cmd_debug printk
#define mdw_mem_debug printk
#define mdw_pef_debug printk
#define mdw_sub_debug printk
#else
#define mdw_debug(mask, x, ...)
#define mdw_drv_err(x, args...)
#define mdw_drv_warn(x, args...)
#define mdw_drv_info(x, args...)

#define mdw_drv_debug(x, ...) mdw_debug(MDW_DBG_DRV, x, ##__VA_ARGS__)
#define mdw_flw_debug(x, ...) mdw_debug(MDW_DBG_FLW, x, ##__VA_ARGS__)
#define mdw_cmd_debug(x, ...) mdw_debug(MDW_DBG_CMD, x, ##__VA_ARGS__)
#define mdw_mem_debug(x, ...) mdw_debug(MDW_DBG_MEM, x, ##__VA_ARGS__)
#define mdw_pef_debug(x, ...) mdw_debug(MDW_DBG_PEF, x, ##__VA_ARGS__)
#define mdw_sub_debug(x, ...) mdw_debug(MDW_DBG_SUB, x, ##__VA_ARGS__)

#endif



#endif
