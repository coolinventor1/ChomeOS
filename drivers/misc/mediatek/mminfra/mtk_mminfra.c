// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2025 MediaTek Inc.
 * Author: zhengnan chen <zhengnan.chen@mediatek.com>
 */

#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of_platform.h>
#include <linux/pm_domain.h>
#include <linux/pm_runtime.h>
#include <linux/scmi_protocol.h>
#include <linux/slab.h>
#include <linux/sched/clock.h>
#include <linux/timer.h>
#include "tinysys-scmi.h"

#define MMINFRA_CG_CON0		0x100
#define GCED_CG_BIT		BIT(0)
#define GCEM_CG_BIT		BIT(1)
#define SMI_CG_BIT		BIT(2)

#define MMINFRA_CG_CON1		0x110
#define GCE26M_CG_BIT		BIT(17)

#define BKRS_VERIFY_REG		0x1e801100

#define MMINFRA_SCMI_MTCMOS_CB	2

static const char * const mtk_mminfra_clks[] = {"clk0", "clk1", "clk2"};
#define MTK_MMINFRA_CLK_NR_MAX		ARRAY_SIZE(mtk_mminfra_clks)

struct mtk_mminfra_plat_data {
	bool clk_init_on;
	bool bkrs_enable;
	u32 bkrs_reg;
};

struct mtk_mminfra_data {
	struct device				*dev;
	void __iomem				*base;
	void __iomem				*bkrs_reg_base;
	atomic_t				clk_ref_cnt;
	struct clk_bulk_data			clks[MTK_MMINFRA_CLK_NR_MAX];
	struct notifier_block			pd_nb;
	int					feature_id;
	struct scmi_tinysys_info_st		*tinfo;
	const struct mtk_mminfra_plat_data	*plat_data;
};

static struct mtk_mminfra_plat_data mtk_mminfra_mt8189 = {
	.clk_init_on = true,
	.bkrs_enable = true,
	.bkrs_reg = BKRS_VERIFY_REG,
};

static bool mtk_mminfra_check_scmi_status(struct mtk_mminfra_data *data)
{
	if (data->tinfo)
		return true;

	data->tinfo = get_scmi_tinysys_info();

	if (IS_ERR_OR_NULL(data->tinfo)) {
		dev_notice(data->dev, "%s: tinfo is wrong!!\n", __func__);
		data->tinfo = NULL;
		return false;
	}

	if (IS_ERR_OR_NULL(data->tinfo->ph)) {
		dev_notice(data->dev, "%s: tinfo->ph is wrong!!\n", __func__);
		data->tinfo = NULL;
		return false;
	}

	return true;
}

static void mtk_do_mminfra_bkrs(bool is_restore, struct mtk_mminfra_data *data)
{
	int err;

	err = scmi_tinysys_common_set(data->tinfo->ph, data->feature_id,
				      MMINFRA_SCMI_MTCMOS_CB,
				      (is_restore)? 0 : 1, 0, 0, 0);
	if (err) {
		dev_notice(data->dev, "%s: call scmi(%d) err=%d\n",
			   __func__, is_restore, err);
		if (err == -ETIMEDOUT) {
			dev_notice(data->dev, "%s: call scmi(%d) timeout\n",
				   __func__, is_restore);
			/* sspm is sometimes slow in processing scmi cmd, and
			 * the Linux kernel may continue running before sspm
			 * has completed the mminfra restore(which sspm
			 * doesn't have time to complete, so scmi will
			 * respond with a timeout message).
			 * This will result in a restore failure message.
			 * Therefore, a 3ms wait is required to allow sspm
			 * to complete the mminfra cmd.
			 */
			mdelay(3);
		}
	}
}

static int mtk_mminfra_clk_enable(struct mtk_mminfra_data *data)
{
	int ret;

	ret = clk_bulk_prepare_enable(MTK_MMINFRA_CLK_NR_MAX, data->clks);
	if (ret)
		dev_notice(data->dev, "%s fail, ret = %d\n", __func__, ret);

	return ret;
}

static void mtk_mminfra_clk_disable(struct mtk_mminfra_data *data)
{
	clk_bulk_disable_unprepare(MTK_MMINFRA_CLK_NR_MAX, data->clks);
}

static void mtk_mminfra_cg_check(bool on, struct mtk_mminfra_data *data)
{
	u32 con0_val;
	u32 con1_val_gce;

	con0_val = readl_relaxed(data->base + MMINFRA_CG_CON0);
	con1_val_gce = readl_relaxed(data->base + MMINFRA_CG_CON1);

	if (on) {
		/* SMI CG still off */
		if ((con0_val & (SMI_CG_BIT | GCEM_CG_BIT | GCED_CG_BIT))
		     || (con1_val_gce & GCE26M_CG_BIT))
			dev_notice(data->dev,
				   "%s cg still off, CG_CON0:0x%x CG_CON1:0x%x\n",
				   __func__, con0_val, con1_val_gce);
	} else {
		/* SMI CG still on */
		if (!(con0_val & (SMI_CG_BIT | GCEM_CG_BIT | GCED_CG_BIT))
		    || !(con1_val_gce & GCE26M_CG_BIT))
			dev_notice(data->dev,
				   "%s Scg still on, CG_CON0:0x%x CG_CON1:0x%x\n",
				   __func__, con0_val, con1_val_gce);
	}
}

static int mtk_mminfra_pd_callback(struct notifier_block *nb,
				   unsigned long flags, void *data)
{
	struct mtk_mminfra_data *mminfra_data;
	static u32 bk_val;
	int count, ret;
	u32 val;

	mminfra_data = container_of(nb, struct mtk_mminfra_data, pd_nb);

	switch (flags) {
	case GENPD_NOTIFY_ON:
		count = atomic_inc_return(&mminfra_data->clk_ref_cnt);
		ret = mtk_mminfra_clk_enable(mminfra_data);
		if (ret)
			break;
		mtk_mminfra_cg_check(true, mminfra_data);

		if (mminfra_data->plat_data->bkrs_enable) {
			mtk_do_mminfra_bkrs(true, mminfra_data);
			val = readl_relaxed(mminfra_data->bkrs_reg_base);
			if ((val != bk_val) || (val == 0)) {
				dev_notice(mminfra_data->dev,
					   "%s:HRE restore fail val:0x%x\n",
					   __func__, val);
				WARN_ON_ONCE(1);
			}
		}
		dev_notice(mminfra_data->dev,
			   "%s: enable clk ref_cnt=%d\n", __func__, count);
		break;
	case GENPD_NOTIFY_PRE_OFF:
		bk_val = readl_relaxed(mminfra_data->bkrs_reg_base);
		if (mminfra_data->plat_data->bkrs_enable)
			mtk_do_mminfra_bkrs(false, mminfra_data);

		count = atomic_read(&mminfra_data->clk_ref_cnt);
		if (count != 1) {
			dev_notice(mminfra_data->dev,
				   "%s: wrong clk ref_cnt=%d in PRE_OFF\n",
				   __func__, count);
			break;
		}
		mtk_mminfra_clk_disable(mminfra_data);
		mtk_mminfra_cg_check(false, mminfra_data);
		count = atomic_dec_return(&mminfra_data->clk_ref_cnt);
		dev_notice(mminfra_data->dev, "%s: disable clk ref_cnt=%d\n",
			   __func__, count);
		break;
	default:
		break;
	}

	return NOTIFY_OK;
}

static int mtk_mminfra_dts_clk_init(struct device *dev,
				    struct mtk_mminfra_data *data,
				    const char * const clks[],
				    unsigned int clk_nr_required)
{
	int i, ret;

	for (i = 0; i < clk_nr_required; i++)
		data->clks[i].id = clks[i];
	ret = devm_clk_bulk_get(dev, clk_nr_required, data->clks);

	return ret;
}

static int mtk_mminfra_probe(struct platform_device *pdev)
{
	struct mtk_mminfra_data	*data;
	struct device		*dev = &pdev->dev;
	int ret;

	data = devm_kzalloc(dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;
	data->dev = dev;
	data->plat_data = of_device_get_match_data(dev);

	if (!mtk_mminfra_check_scmi_status(data))
		return -EPROBE_DEFER;

	ret = of_property_read_u32(data->tinfo->sdev->dev.of_node, "scmi-mminfra",
				   &data->feature_id);
	if (ret)
		return ret;

	data->base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(data->base))
		return PTR_ERR(data->base);

	data->bkrs_reg_base = devm_ioremap(dev, data->plat_data->bkrs_reg, 0x4);
	if (IS_ERR(data->bkrs_reg_base))
		return PTR_ERR(data->bkrs_reg_base);

	data->pd_nb.notifier_call = mtk_mminfra_pd_callback;
	ret = dev_pm_genpd_add_notifier(dev, &data->pd_nb);
	if (ret) {
		dev_notice(dev, "%s: failed to add genpd notifier", __func__);
		return ret;
	}

	ret = mtk_mminfra_dts_clk_init(dev, data, mtk_mminfra_clks,
				       MTK_MMINFRA_CLK_NR_MAX);
	if (ret)
		return ret;

	if (data->plat_data->clk_init_on) {
		atomic_inc(&data->clk_ref_cnt);
		ret = mtk_mminfra_clk_enable(data);
		if (ret)
			return ret;
		dev_notice(dev, "%s: init-clk-on enable clk done\n", __func__);
	}

	pm_runtime_enable(dev);

	return ret;
}

static int mtk_mminfra_remove(struct platform_device *pdev)
{
	dev_pm_genpd_remove_notifier(&pdev->dev);

	return 0;
}

static const struct of_device_id of_mminfra_match_tbl[] = {
	{.compatible = "mediatek,mt8189-mminfra", .data = &mtk_mminfra_mt8189},
	{}
};
MODULE_DEVICE_TABLE(of, of_mminfra_match_tbl);

static struct platform_driver mtk_mminfra_driver = {
	.probe = mtk_mminfra_probe,
	.remove = mtk_mminfra_remove,
	.driver = {
		.name = "mtk-mminfra",
		.of_match_table = of_mminfra_match_tbl,
	},
};

module_platform_driver(mtk_mminfra_driver);

MODULE_DESCRIPTION("MTK MMinfra driver");
MODULE_LICENSE("GPL");
