// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 MediaTek Inc.
 *
 * Author: Shih-Fang Chuang <shih-fang.chuang@mediatek.com>
 *
 */

#include <linux/device.h>
#include <linux/of_address.h>
#include <linux/pm_runtime.h>
#include <linux/remoteproc.h>
#include <dt-bindings/memory/mtk-memory-port.h>

#include "mtk_imgsys-scp.h"
#include "../mtk_imgsys-debug.h"
#include "../mtk_imgsys-engine.h"
#include "mtk_imgsys-traw.h"

/********************************************************************
 * Global Define
 ********************************************************************/
#define TRAW_INIT_ARRAY_COUNT	1

#define TRAW_CTL_ADDR_OFST		0x330
#define TRAW_DMA_ADDR_OFST		0x4000
#define TRAW_DMA_ADDR_END		0x5300
#define TRAW_DATA_ADDR_OFST		0x8000
#define TRAW_MAX_ADDR_OFST		0xBD00
#define TRAW_REG_RANGE			0xC000

#define TRAW_HW_SET		3
#define WPE_HW_SET		3

#define TRAW_L9_PORT_CNT	25
#define TRAW_L11_PORT_CNT	16

#define TRAW_M4U   0

/********************************************************************
 * Global Variable
 ********************************************************************/
static const struct mtk_imgsys_init_array
			mtk_imgsys_traw_init_ary[TRAW_INIT_ARRAY_COUNT] = {
	{0x00A0, 0x80000000}, /* TRAWCTL_INT1_EN */
};

static void __iomem *g_traw_reg_ba, *g_ltraw_reg_ba, *g_xtraw_reg_ba;

void imgsys_traw_set_initial_value(struct mtk_imgsys_dev *imgsys_dev)
{
	/* iomap reg base */
	g_traw_reg_ba = of_iomap(imgsys_dev->dev->of_node, REG_MAP_E_TRAW);
	g_ltraw_reg_ba = of_iomap(imgsys_dev->dev->of_node, REG_MAP_E_LTRAW);
	g_xtraw_reg_ba = of_iomap(imgsys_dev->dev->of_node, REG_MAP_E_XTRAW);
}
EXPORT_SYMBOL_GPL(imgsys_traw_set_initial_value);

void imgsys_traw_set_initial_value_hw(struct mtk_imgsys_dev *imgsys_dev)
{
	void __iomem *traw_reg_ba = NULL;
	void __iomem *ofset = NULL;
	unsigned int i = 0, idx;

	for (idx = 0; idx < TRAW_HW_SET; idx++) {
		if (idx == 0)
			traw_reg_ba = g_traw_reg_ba;
		else if (idx == 1)
			traw_reg_ba = g_ltraw_reg_ba;
		else
			traw_reg_ba = g_xtraw_reg_ba;

		if (!traw_reg_ba) {
			pr_info("%s: hw(%d)null reg base\n", __func__, idx);
			break;
		}

		for (i = 0 ; i < TRAW_INIT_ARRAY_COUNT ; i++) {
			ofset = traw_reg_ba + mtk_imgsys_traw_init_ary[i].ofset;
			writel(mtk_imgsys_traw_init_ary[i].val, ofset);
		}
	}
}
EXPORT_SYMBOL_GPL(imgsys_traw_set_initial_value_hw);

void imgsys_traw_ndd_dump(struct mtk_imgsys_dev *imgsys_dev,
			  struct imgsys_ndd_frm_dump_info *frm_dump_info)
{
	const char *traw_name;
	char file_name[NDD_FP_SIZE] = "\0";
	ssize_t ret;
	void *cq_va;

	if (frm_dump_info->eng_e > IMGSYS_NDD_ENG_XTR ||
	    frm_dump_info->eng_e < IMGSYS_NDD_ENG_TRAW)
		return;

	switch (frm_dump_info->eng_e) {
	case IMGSYS_NDD_ENG_TRAW:
		traw_name = frm_dump_info->user_buffer ?
			"REG_TRAW_traw.reg" : "REG_TRAW_traw.regKernel";
		break;
	case IMGSYS_NDD_ENG_LTR:
		traw_name = frm_dump_info->user_buffer ?
			"REG_LTRAW_ltraw.reg" : "REG_LTRAW_ltraw.regKernel";
		break;
	case IMGSYS_NDD_ENG_XTR:
		traw_name = frm_dump_info->user_buffer ?
			"REG_XTRAW_xtraw.reg" : "REG_XTRAW_xtraw.regKernel";
		break;
	default:
		return;
	}

	cq_va = imgsys_scp_get_reserve_mem_virt(TRAW_MEM_C_ID);
	if (!cq_va)
		return;

	cq_va += frm_dump_info->cq_ofst[frm_dump_info->eng_e];

	ret = snprintf(file_name, sizeof(file_name), "%s%s", frm_dump_info->fp, traw_name);
	if (ret < 0 || ret >= sizeof(file_name)) {
		dev_err(imgsys_dev->dev, "wrong traw ndd file name %s\n", file_name);
		return;
	}

	if (frm_dump_info->user_buffer) {
		ret = copy_to_user(frm_dump_info->user_buffer, file_name, sizeof(file_name));
		if (ret)
			return;
		frm_dump_info->user_buffer += sizeof(file_name);

		ret = copy_to_user(frm_dump_info->user_buffer, cq_va, TRAW_REG_RANGE);
		if (ret)
			return;
		frm_dump_info->user_buffer += TRAW_REG_RANGE;
	}
}
EXPORT_SYMBOL_GPL(imgsys_traw_ndd_dump);

void imgsys_traw_uninit(struct mtk_imgsys_dev *imgsys_dev)
{
	if (g_traw_reg_ba) {
		iounmap(g_traw_reg_ba);
		g_traw_reg_ba = NULL;
	}
	if (g_ltraw_reg_ba) {
		iounmap(g_ltraw_reg_ba);
		g_ltraw_reg_ba = NULL;
	}
	if (g_xtraw_reg_ba) {
		iounmap(g_xtraw_reg_ba);
		g_xtraw_reg_ba = NULL;
	}
}
EXPORT_SYMBOL_GPL(imgsys_traw_uninit);
