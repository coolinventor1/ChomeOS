/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */


#ifndef __MTK_ISP_SYS_DRV_H__
#define __MTK_ISP_SYS_DRV_H__

#include "mtk_isp-dev.h"


/* Mediatek isp system driver consists of multiple */
/* sub devices such as Pass 1 device, DIP device and */
/* face detection device prodivding different feature.*/
struct mtk_isp_sys_drv {
	struct platform_device *pdev;
	struct mtk_isp_dev *mtk_isp_devs;
	int total_mtk_isp_devs;
	const struct mtk_isp_ctx_init_table *init_tbl;
};

extern struct mtk_isp_dev *mtk_isp_sys_get_dev(
	struct mtk_isp_sys_drv *isp_sys,
	int dev_ctx_id);

#endif /* __MTK_ISP_SYS_DRV_H__ */
