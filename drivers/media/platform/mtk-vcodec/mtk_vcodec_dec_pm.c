/*
 * Copyright (c) 2016 MediaTek Inc.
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
#include <linux/pm_runtime.h>

#include "mtk_vcodec_dec_pm.h"
#include "mtk_vcodec_util.h"
#include "mtk_vpu.h"

int mtk_vcodec_get_clk_index(struct mtk_vcodec_dev *mtkdev, const char *clk_name)
{
	int i = 0;
	struct mtk_vcodec_pm *pm;
	pm = &mtkdev->pm;

	for (i = 0; i < pm->vdec_clk.clk_num; i++) {
		if (strcmp(pm->vdec_clk.clk_info[i].clk_name, clk_name) == 0)
			return i;
	}

	mtk_v4l2_err("get_clk_index (%s) fail", clk_name);
	return -1;
}
int mtk_vcodec_init_dec_pm(struct mtk_vcodec_dev *mtkdev)
{
	struct device_node *node;
	struct platform_device *pdev;
	struct mtk_vcodec_pm *pm;
	const char *clk_name;
	int ret = 0, clk_id = 0, i = 0;

	pdev = mtkdev->plat_dev;
	pm = &mtkdev->pm;
	pm->mtkdev = mtkdev;
	node = of_parse_phandle(pdev->dev.of_node, "mediatek,larb", 0);
	if (!node) {
		mtk_v4l2_err("of_parse_phandle mediatek,larb fail!");
		return -1;
	}

	pdev = of_find_device_by_node(node);
	if (WARN_ON(!pdev)) {
		of_node_put(node);
		return -1;
	}
	pm->larbvdec = &pdev->dev;
	pdev = mtkdev->plat_dev;
	pm->dev = &pdev->dev;

	pm->vdec_clk.clk_num = of_property_count_strings(pdev->dev.of_node, "clock-names");
	if (pm->vdec_clk.clk_num > 0) {
		pm->vdec_clk.clk_info = devm_kzalloc(&pdev->dev,
			pm->vdec_clk.clk_num * sizeof(struct mtk_vcodec_clk_info), GFP_KERNEL);
		if (!pm->vdec_clk.clk_info) {
			mtk_v4l2_err("Allocate clk info fail!");
			return -ENOMEM;
		}
	}
	for (i = 0; i < pm->vdec_clk.clk_num; i++) {
		ret = of_property_read_string_index(pdev->dev.of_node, "clock-names", i,
					&pm->vdec_clk.clk_info[i].clk_name);
		if (ret) {
			mtk_v4l2_err("Failed to get clock name id = %d", i);
		}
		pm->vdec_clk.clk_info[clk_id].vdec_clk = devm_clk_get(&pdev->dev,
			pm->vdec_clk.clk_info[i].clk_name);
		if (IS_ERR(pm->vdec_clk.clk_info[clk_id].vdec_clk)) {
			mtk_v4l2_err("devm_clk_get (%d)%s fail", clk_id, pm->vdec_clk.clk_info[i].clk_name);
		}
	}

	pm->vdec_clk.parent_len = of_property_count_strings(pdev->dev.of_node, "clock-parent-names");
	if (pm->vdec_clk.parent_len > 0) {
		pm->vdec_clk.parent_clk = devm_kzalloc(&pdev->dev,
			pm->vdec_clk.parent_len * sizeof(struct mtk_vcodec_parent_clk), GFP_KERNEL);
		if (!pm->vdec_clk.parent_clk) {
			mtk_v4l2_err("Allocate parent clk info fail!");
			return -ENOMEM;
		}
	}
	for (i = 0; i < pm->vdec_clk.parent_len / 2; i++) {
		ret = of_property_read_string_index(pdev->dev.of_node, "clock-parent-names", i,
					&clk_name);
		if (ret) {
			mtk_v4l2_err("Failed to get clock name id = %d", i);
		}
		pm->vdec_clk.parent_clk[i].parent = mtk_vcodec_get_clk_index(mtkdev, clk_name);

		ret = of_property_read_string_index(pdev->dev.of_node, "clock-parent-names", i + 1,
					&clk_name);
		if (ret) {
			mtk_v4l2_err("Failed to get clock name id = %d", i + 1);
		}
		pm->vdec_clk.parent_clk[i].children = mtk_vcodec_get_clk_index(mtkdev, clk_name);
		if (pm->vdec_clk.parent_clk[i].parent < 0 || pm->vdec_clk.parent_clk[i].children < 0)
			mtk_v4l2_err("Get clock parent fail %d (%d %d)", i,
				pm->vdec_clk.parent_clk[i].parent, pm->vdec_clk.parent_clk[i].children);
	}

	pm->vdec_clk.clk_rate_len = of_property_count_strings(pdev->dev.of_node, "clock-rate-names");
	if (pm->vdec_clk.clk_rate_len > 0) {
		pm->vdec_clk.clk_rate = devm_kzalloc(&pdev->dev,
			pm->vdec_clk.clk_rate_len * sizeof(struct mtk_vcodec_clk_setrate), GFP_KERNEL);
		if (!pm->vdec_clk.clk_rate) {
			mtk_v4l2_err("Allocate clk rate info fail!");
			return -ENOMEM;
		}
	}
	for (i = 0; i < pm->vdec_clk.clk_rate_len; i++) {
		ret = of_property_read_string_index(pdev->dev.of_node, "clock-rate-names", i,
					&clk_name);
		if (ret) {
			mtk_v4l2_err("Failed to get clock name id = %d", i);
		}
		pm->vdec_clk.clk_rate[i].clk_id = mtk_vcodec_get_clk_index(mtkdev, clk_name);

		ret = of_property_read_u32_index(pdev->dev.of_node, "clock-rate-values", i,
			&pm->vdec_clk.clk_rate[i].clk_rate);
		if (ret) {
			mtk_v4l2_err("Failed to get rate value id = %d", i);
		}
	}

	pm_runtime_enable(&pdev->dev);

	return ret;
}

void mtk_vcodec_release_dec_pm(struct mtk_vcodec_dev *dev)
{
	pm_runtime_disable(dev->pm.dev);
}

void mtk_vcodec_dec_pw_on(struct mtk_vcodec_pm *pm)
{
	int ret;

	ret = pm_runtime_get_sync(pm->dev);
	if (ret)
		mtk_v4l2_err("pm_runtime_get_sync fail %d", ret);
}

void mtk_vcodec_dec_pw_off(struct mtk_vcodec_pm *pm)
{
	int ret;

	ret = pm_runtime_put_sync(pm->dev);
	if (ret)
		mtk_v4l2_err("pm_runtime_put_sync fail %d", ret);
}

void mtk_vcodec_dec_clock_on(struct mtk_vcodec_pm *pm)
{
	int ret, i = 0, clk_id = 0, parent_id = 0, children_id = 0, clk_rate = 0;

	for (i = 0; i < pm->vdec_clk.clk_rate_len; i++) {
		clk_id = pm->vdec_clk.clk_rate[i].clk_id;
		clk_rate = pm->vdec_clk.clk_rate[i].clk_rate;
		ret = clk_set_rate(pm->vdec_clk.clk_info[clk_id].vdec_clk, clk_rate);
		if (ret)
			mtk_v4l2_err("clk_set_rate %s fail %d",
				pm->vdec_clk.clk_info[clk_id].clk_name, ret);
	}

	for (i = 0; i < pm->vdec_clk.clk_num; i++) {
		ret = clk_prepare_enable(pm->vdec_clk.clk_info[i].vdec_clk);
		if (ret)
			mtk_v4l2_err("clk_prepare_enable %d %s fail %d", i,
				pm->vdec_clk.clk_info[i].clk_name, ret);
	}

	for (i = 0; i < pm->vdec_clk.parent_len / 2; i++) {
		parent_id = pm->vdec_clk.parent_clk[i].parent;
		children_id = pm->vdec_clk.parent_clk[i].children;
		ret = clk_set_parent(pm->vdec_clk.clk_info[children_id].vdec_clk,
			pm->vdec_clk.clk_info[parent_id].vdec_clk);
		if (ret)
			mtk_v4l2_err("clk_set_parent (%s %s) fail %d",
				pm->vdec_clk.clk_info[parent_id].clk_name,
				pm->vdec_clk.clk_info[children_id].clk_name, ret);
	}

	ret = pm_runtime_get_sync(pm->larbvdec);
	if (ret)
		mtk_v4l2_err("pm_runtime_get_sync larbvdec fail %d", ret);

}

void mtk_vcodec_dec_clock_off(struct mtk_vcodec_pm *pm)
{
	int i = 0;
	pm_runtime_put_sync(pm->larbvdec);

	for (i = 0; i < pm->vdec_clk.clk_num; i++) {
		clk_disable_unprepare(pm->vdec_clk.clk_info[i].vdec_clk);
	}
}
