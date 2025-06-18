// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 * Author: Anthony Huang <anthony.huang@mediatek.com>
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
#include "clk-mtk.h"
#include "mtk-pd-chk.h"

#define MMINFRA_BASE		0x1e800000

#define MMINFRA_MAX_CLK_NUM	(4)

#define MMINFRA_CG_CON0		0x100
#define GCED_CG_BIT		BIT(0)
#define GCEM_CG_BIT		BIT(1)
#define SMI_CG_BIT		BIT(2)

#define MMINFRA_CG_CON1		0x110
#define GCE26M_CG_BIT		BIT(17)

static struct scmi_tinysys_info_st *tinfo;
static int feature_id;
static struct clk *mminfra_clk[MMINFRA_MAX_CLK_NUM];
static atomic_t clk_ref_cnt = ATOMIC_INIT(0);
struct notifier_block mtk_pd_notifier;
void __iomem *mminfra_base;
static u32 mminfra_bkrs;
static u32 bkrs_reg_pa;

static bool mminfra_check_scmi_status(void)
{
	if (tinfo)
		return true;

	tinfo = get_scmi_tinysys_info();

	if (IS_ERR_OR_NULL(tinfo)) {
		pr_notice("%s: tinfo is wrong!!\n", __func__);
		tinfo = NULL;
		return false;
	}

	if (IS_ERR_OR_NULL(tinfo->ph)) {
		pr_notice("%s: tinfo->ph is wrong!!\n", __func__);
		tinfo = NULL;
		return false;
	}

	of_property_read_u32(tinfo->sdev->dev.of_node, "scmi-mminfra", &feature_id);
	pr_notice("%s: get scmi_smi succeed id=%d!!\n", __func__, feature_id);
	return true;
}

static void do_mminfra_bkrs(bool is_restore)
{
	int err;
	u64 start_ts, start_osts, end_ts, end_osts;

	if (mminfra_check_scmi_status()) {
		start_ts = sched_clock();
		start_osts = __arch_counter_get_cntvct();

		err = scmi_tinysys_common_set(tinfo->ph, feature_id,
				2, (is_restore)? 0:1, 0, 0, 0);

		if (err) {
			end_ts = sched_clock();
			end_osts = __arch_counter_get_cntvct();
			pr_notice("%s: call scmi(%d) err=%d osts:%llu ts:%llu\n",
				__func__, is_restore, err, start_osts, start_ts);
			if (err == -ETIMEDOUT) {
				pr_notice("%s: call scmi(%d) timeout osts:%llu ts:%llu\n",
					__func__, is_restore, end_osts, end_ts);
				mdelay(3);
			}
		}
	}
}

static void mminfra_clk_set(bool is_enable)
{
	int err = 0;
	int i, j;

	if (is_enable) {
		for (i = 0; i < MMINFRA_MAX_CLK_NUM; i++) {
			if (mminfra_clk[i])
				err = clk_prepare_enable(mminfra_clk[i]);
			else
				break;

			if (err) {
				pr_notice("mminfra clk(%d) enable fail:%d\n", i, err);
				for (j = i - 1; j >= 0; j--)
					clk_disable_unprepare(mminfra_clk[j]);
				return;
			}
		}
	} else {
		for (i = MMINFRA_MAX_CLK_NUM - 1; i >= 0; i--) {
			if (mminfra_clk[i])
				clk_disable_unprepare(mminfra_clk[i]);
			else
				pr_notice("mminfra clk(%d) null\n", i);
		}
	}
}

static void mminfra_cg_check(bool on)
{
	u32 con0_val;
	u32 con0_val_gce;
	u32 con1_val_gce;

	con0_val = readl_relaxed(mminfra_base + MMINFRA_CG_CON0);
	con0_val_gce = readl_relaxed(mminfra_base + MMINFRA_CG_CON0);
	con1_val_gce = readl_relaxed(mminfra_base + MMINFRA_CG_CON1);

	if (on) {
		/* SMI CG still off */
		if ((con0_val & (SMI_CG_BIT)) || (con0_val_gce & GCEM_CG_BIT) ||
			(con0_val_gce & GCED_CG_BIT) || (con1_val_gce & GCE26M_CG_BIT))
			pr_notice("%s cg still off, CG_CON0:0x%x CG_CON0:0x%x CG_CON1:0x%x\n",
				  __func__, con0_val, con0_val_gce, con1_val_gce);
	} else {
		/* SMI CG still on */
		if (!(con0_val & (SMI_CG_BIT)) || !(con0_val_gce & GCEM_CG_BIT)
			|| !(con0_val_gce & GCED_CG_BIT) || !(con1_val_gce & GCE26M_CG_BIT))
			pr_notice("%s Scg still on, CG_CON0:0x%x CG_CON0:0x%x CG_CON1:0x%x\n",
				  __func__, con0_val, con0_val_gce, con1_val_gce);
	}
}

static int mtk_mminfra_pd_callback(struct notifier_block *nb,
			unsigned long flags, void *data)
{
	void __iomem *test_base = NULL;
	static u32 bk_val;
	int count;
	u32 val;

	if (flags == GENPD_NOTIFY_ON) {
		count = atomic_inc_return(&clk_ref_cnt);
		mminfra_clk_set(true);
		mminfra_cg_check(true);
		if (mminfra_bkrs)
			do_mminfra_bkrs(true);
		test_base = ioremap(bkrs_reg_pa, 4);
		if (test_base) {
			val = readl_relaxed(test_base);
			if (val != bk_val) {
				pr_notice("%s: HRE restore failed %#x=%x\n",
						__func__, bkrs_reg_pa, val);
				WARN_ON_ONCE(1);
			}
			iounmap(test_base);
		} else {
			pr_notice("%s: ioremap failed for %#x", __func__, bkrs_reg_pa);
		}
		pr_notice("%s: enable clk ref_cnt=%d\n", __func__, count);
	} else if (flags == GENPD_NOTIFY_PRE_OFF) {
		test_base = ioremap(bkrs_reg_pa, 4);
		if (test_base) {
			bk_val = readl_relaxed(test_base);
			iounmap(test_base);
		} else {
			pr_notice("%s: ioremap failed for %#x", __func__, bkrs_reg_pa);
		}
		if (mminfra_bkrs)
			do_mminfra_bkrs(false);
		count = atomic_read(&clk_ref_cnt);
		if (count != 1) {
			pr_notice("%s: wrong clk ref_cnt=%d in PRE_OFF\n",
					__func__, count);
			return NOTIFY_OK;
		}
		mminfra_clk_set(false);
		mminfra_cg_check(false);
		count = atomic_dec_return(&clk_ref_cnt);
		pr_notice("%s: disable clk ref_cnt=%d\n", __func__, count);
	}

	return NOTIFY_OK;
}

static int mminfra_probe(struct platform_device *pdev)
{
	struct device_node *node;
	struct property *prop;
	struct device *dev;
	const char *name;
	struct clk *clk;
	int ret = 0, clk_nr = 0;

	node = pdev->dev.of_node;
	of_property_read_u32(node, "mediatek,mminfra-bkrs", &mminfra_bkrs);
	of_property_read_u32(node, "mediatek,bkrs-reg", &bkrs_reg_pa);

	dev = &pdev->dev;

	if (!mminfra_check_scmi_status())
		return -ENODEV;

	mminfra_base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(mminfra_base))
		return PTR_ERR(mminfra_base);

	mtk_pd_notifier.notifier_call = mtk_mminfra_pd_callback;
	ret = dev_pm_genpd_add_notifier(dev, &mtk_pd_notifier);
	if (ret) {
		dev_notice(dev, "%s: failed to add genpd notifier", __func__);
		return ret;
	}

	of_property_for_each_string(node, "clock-names", prop, name) {
		clk = devm_clk_get(dev, name);
		if (IS_ERR(clk)) {
			dev_notice(dev, "%s: clks of %s init failed\n",
				__func__, name);
			ret = PTR_ERR(clk);
			break;
		}

		if (clk_nr == MMINFRA_MAX_CLK_NUM) {
			dev_notice(dev, "%s: clk num is wrong\n", __func__);
			ret = -EINVAL;
			break;
		}
		mminfra_clk[clk_nr++] = clk;
	}
	if (of_property_read_bool(node, "mediatek,init-clk-on")) {
		atomic_inc(&clk_ref_cnt);
		mminfra_clk_set(true);
		pr_notice("%s: init-clk-on enable clk\n", __func__);
	}

	pm_runtime_enable(dev);

	return ret;
}

static void mminfra_shutdown(struct platform_device *pdev)
{
	pr_notice("[mminfra] shutdown\n");
}

static int mminfra_pm_prepare(struct device *dev)
{
	pr_notice("mminfra prepare\n");
	return 0;
}

static void mminfra_pm_complete(struct device *dev)
{
	pr_notice("mminfra complete\n");
}

static int mminfra_pm_suspend(struct device *dev)
{
	return 0;
}

static int mminfra_pm_suspend_noirq(struct device *dev)
{
	pr_notice("mminfra suspend noirq\n");
	return 0;
}

static const struct dev_pm_ops mminfra_pm_ops = {
	.prepare = mminfra_pm_prepare,
	.complete = mminfra_pm_complete,
	.suspend = mminfra_pm_suspend,
	.suspend_noirq = mminfra_pm_suspend_noirq,
};

static const struct of_device_id of_mminfra_match_tbl[] = {
	{
		.compatible = "mediatek,mt8189-mminfra",
	},
	{}
};

static struct platform_driver mminfra_drv = {
	.probe = mminfra_probe,
	.shutdown = mminfra_shutdown,
	.driver = {
		.name = "mtk-mminfra",
		.of_match_table = of_mminfra_match_tbl,
		.pm = &mminfra_pm_ops,
	},
};

static int __init mtk_mminfra_init(void)
{
	s32 status;

	status = platform_driver_register(&mminfra_drv);
	if (status) {
		pr_notice("Failed to register MMInfra driver(%d)\n", status);
		return -ENODEV;
	}
	return 0;
}

static void __exit mtk_mminfra_exit(void)
{
	platform_driver_unregister(&mminfra_drv);
}

module_init(mtk_mminfra_init);
module_exit(mtk_mminfra_exit);
MODULE_DESCRIPTION("MTK MMInfra driver");
MODULE_AUTHOR("Anthony Huang <anthony.huang@mediatek.com>");
MODULE_LICENSE("GPL");
