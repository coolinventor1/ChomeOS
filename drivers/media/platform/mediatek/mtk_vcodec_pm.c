/*
* Copyright (c) 2015 MediaTek Inc.
* Author: Tiffany Lin <tiffany.lin@mediatek.com>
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

#include <linux/clk.h>
#include <linux/of_address.h>
#include <linux/of_platform.h>
#include <linux/mtk-smi.h>

#include "mtk_vcodec_pm.h"
#include "mtk_vcodec_util.h"

static struct mtk_vcodec_pm *pm;

int mtk_vcodec_init_pm(struct mtk_vcodec_dev *mtkdev)
{
	struct device_node *node;
	struct platform_device *pdev;
	struct device *dev;
	int ret = 0;

	mtk_vcodec_debug(8, "->\n");

	pdev = mtkdev->plat_dev;
	pm = &mtkdev->pm;
	memset(pm, 0, sizeof(struct mtk_vcodec_pm));

	dev = &pdev->dev;
	node = of_parse_phandle(dev->of_node, "larb", 0);
	if (!node)
		return -1;

	pdev = of_find_device_by_node(node);
	if (WARN_ON(!pdev)) {
		of_node_put(node);
		return -1;
	}
	pm->larbvdec = &pdev->dev;

	node = of_parse_phandle(dev->of_node, "larb", 1);
	if (!node)
		return -1;

	pdev = of_find_device_by_node(node);
	if (WARN_ON(!pdev)) {
		of_node_put(node);
		return -1;
	}
	pm->larbvenc = &pdev->dev;

	node = of_parse_phandle(dev->of_node, "larb", 2);
	if (!node)
		return -1;

	pdev = of_find_device_by_node(node);
	if (WARN_ON(!pdev)) {
		of_node_put(node);
		return -EINVAL;
	}
	pm->larbvenclt = &pdev->dev;

	pdev = mtkdev->plat_dev;

	pm->vdec_pw = devm_clk_get(&pdev->dev, "vdec_pw");
	if (pm->vdec_pw == NULL) {
		mtk_vcodec_err("devm_clk_get vdec_pw fail\n");
		ret = -1;
	}

	pm->venc_pw1 = devm_clk_get(&pdev->dev, "venc_pw1");
	if (pm->venc_pw1 == NULL) {
		mtk_vcodec_err("devm_clk_get venc_pw1 fail\n");
		ret = -1;
	}

	pm->venc_pw2 = devm_clk_get(&pdev->dev, "venc_pw2");
	if (pm->venc_pw2 == NULL) {
		mtk_vcodec_err("devm_clk_get venc_pw2 fail\n");
		ret = -1;
	}

	pm->syspll_d3 = devm_clk_get(&pdev->dev, "syspll_d3");
	if (pm->syspll_d3 == NULL) {
		mtk_vcodec_err("devm_clk_get syspll_d3 fail\n");
		ret = -1;
	}

	pm->vdecpll = devm_clk_get(&pdev->dev, "vdecpll");
	if (pm->vdecpll == NULL) {
		mtk_vcodec_err("devm_clk_get vdecpll fail\n");
		ret = -1;
	}

	pm->vdec_sel = devm_clk_get(&pdev->dev, "vdec_sel");
	if (pm->vdec_sel == NULL) {
		mtk_vcodec_err("devm_clk_get vdec_sel fail\n");
		ret = -1;
	}

	return ret;
}

void mtk_vcodec_final_pm(struct mtk_vcodec_dev *dev)
{
	mtk_vcodec_debug(8, "->\n");
}

void mtk_vcodec_dec_clock_on(void)
{
	int ret;

	mtk_vcodec_debug(8, "-> ++\n");

	ret = mtk_smi_larb_get(pm->larbvdec);
	if (ret)
		mtk_vcodec_err("mtk_smi_larb_put larb1 fail %d\n", ret);

	clk_prepare_enable(pm->vdec_pw);

	clk_prepare_enable(pm->syspll_d3);
	clk_prepare_enable(pm->vdecpll);
	clk_prepare_enable(pm->vdec_sel);
	clk_set_parent(pm->vdec_sel, pm->vdecpll);

	mtk_vcodec_debug(8, "-> --\n");
}

void mtk_vcodec_dec_clock_off(void)
{
	mtk_vcodec_debug(8, "-> ++\n");

	mtk_smi_larb_put(pm->larbvdec);

	clk_disable_unprepare(pm->syspll_d3);
	clk_disable_unprepare(pm->vdecpll);

	clk_disable_unprepare(pm->vdec_pw);
	mtk_vcodec_debug(8, "-> --\n");
}

void mtk_vcodec_enc_clock_on(void)
{
	int ret;

	mtk_vcodec_debug(8, "-> ++\n");

	clk_prepare_enable(pm->venc_pw1);
	clk_prepare_enable(pm->venc_pw2);

	ret = mtk_smi_larb_get(pm->larbvenc);
	if (ret)
		mtk_vcodec_err("mtk_smi_larb_get larb3 fail %d\n", ret);

	ret = mtk_smi_larb_get(pm->larbvenclt);
	if (ret)
		mtk_vcodec_err("mtk_smi_larb_get larb4 fail %d\n", ret);

	mtk_vcodec_debug(8, "-> --\n");
}

void mtk_vcodec_enc_clock_off(void)
{
	mtk_vcodec_debug(8, "-> ++\n");

	mtk_smi_larb_put(pm->larbvenc);
	mtk_smi_larb_put(pm->larbvenclt);

	clk_disable_unprepare(pm->venc_pw1);
	clk_disable_unprepare(pm->venc_pw2);

	mtk_vcodec_debug(8, "-> --\n");
}

