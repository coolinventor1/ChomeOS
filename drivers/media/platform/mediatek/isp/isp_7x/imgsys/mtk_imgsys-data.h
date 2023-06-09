/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2018 MediaTek Inc.
 *
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *         Holmes Chiou <holmes.chiou@mediatek.com>
 *
 */

#ifndef _MTK_IMGSYS_DATA_H_
#define _MTK_IMGSYS_DATA_H_

#include "mtk_imgsys-of.h"
#include "mtk_imgsys-modops.h"
#include "mtk_imgsys_v4l2_vnode.h"
#include "mtk_imgsys-debug.h"

static struct clk_bulk_data imgsys_isp7_clks[] = {
	{
		.id = "IMGSYS_CG_IMG_TRAW0",
	},
	{
		.id = "IMGSYS_CG_IMG_TRAW1",
	},
	{
		.id = "IMGSYS_CG_IMG_VCORE_GALS",
	},
	{
		.id = "IMGSYS_CG_IMG_DIP0",
	},
	{
		.id = "IMGSYS_CG_IMG_WPE0",
	},
	{
		.id = "IMGSYS_CG_IMG_WPE1",
	},
	{
		.id = "IMGSYS_CG_IMG_WPE2",
	},
	{
		.id = "IMGSYS_CG_IMG_ADL_LARB",
	},
	{
		.id = "IMGSYS_CG_IMG_ADL_TOP0",
	},
	{
		.id = "IMGSYS_CG_IMG_ADL_TOP1",
	},
	{
		.id = "IMGSYS_CG_IMG_GALS",
	},
	{
		.id = "DIP_TOP_DIP_TOP",
	},
	{
		.id = "DIP_NR_DIP_NR",
	},
	{
		.id = "WPE1_CG_DIP1_WPE",
	},
	{
		.id = "WPE2_CG_DIP1_WPE",
	},
	{
		.id = "WPE3_CG_DIP1_WPE",
	},
	{
		.id = "ME_CG_IPE"
	}
};

/* imgsys_data is a keyword, please don't rename */
const struct cust_data imgsys_data[] = {
	[0] = {
		.clks = imgsys_isp7_clks,
		.clk_num = ARRAY_SIZE(imgsys_isp7_clks),
		.module_pipes = module_pipe_isp7,
		.mod_num = ARRAY_SIZE(module_pipe_isp7),
		.pipe_settings = pipe_settings_isp7,
		.pipe_num = ARRAY_SIZE(pipe_settings_isp7),
		.imgsys_modules = imgsys_isp7_modules,
		.dump = imgsys_debug_dump_routine,
	},
};
#endif /* _MTK_IMGSYS_DATA_H_ */

