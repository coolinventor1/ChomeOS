// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2023 MediaTek Inc.
 */

/* system includes */
#include <linux/atomic.h>
#include <linux/bitops.h>
#include <linux/clk.h>
#include <linux/cpu.h>
#include <linux/delay.h>
#include <linux/hrtimer.h>
#include <linux/init.h>
#include <linux/interconnect.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/ktime.h>
#include <linux/math64.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_device.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/pm_domain.h>
#include <linux/pm_opp.h>
#include <linux/pm_qos.h>
#include <linux/sched.h>
#include <linux/sched/rt.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/suspend.h>
#include <linux/time.h>
#include <linux/topology.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/soc/mediatek/mtk_sip_svc.h>
#if IS_ENABLED(CONFIG_MTK_DVFSRC)
#include "dvfsrc-exp.h"
#endif /* CONFIG_MTK_DVFSRC */
#include "mtk_cm_ipi.h"
#include "mtk_cm_mgr_common.h"
#include "mtk_cm_mgr_mt8196.h"

/*****************************************************************************
 *  Variables
 *****************************************************************************/
spinlock_t cm_mgr_lock;
static unsigned int prev_freq_idx[CM_MGR_CPU_CLUSTER];
static unsigned int prev_freq[CM_MGR_CPU_CLUSTER];

static struct cm_mgr_hook local_hk;

u32 *cm_mgr_perfs;

void __iomem *csram_base;
u32 cm_vendor_id, cm_mem_info, cm_num_opp, nr_vc0, nr_vc1, nr_bound;

#define cm_chip_ver		0x0002
/*****************************************************************************
 *  Platform functions
 *****************************************************************************/

static int cm_get_base_addr(struct device *dev)
{
	int ret = 0;
	u32 cpuhvfs_id = 0;
	struct device_node *dn = NULL;
	struct platform_device *pdev = NULL;
	struct resource *csram_res = NULL;

	/* get cpufreq driver base address */
	if (of_property_read_u32(dev->of_node, "cpuhvfs", &cpuhvfs_id)) {
		dev_err(dev, "Fail to read couhvfs phandle\n");
		return -EINVAL;
	}
	dn = of_find_node_by_phandle(cpuhvfs_id);
	if (!dn) {
		ret = -ENOMEM;
		pr_info("find cpuhvfs node failed\n");
		goto ERROR;
	}

	pdev = of_find_device_by_node(dn);
	of_node_put(dn);
	if (!pdev) {
		ret = -ENODEV;
		pr_info("cpuhvfs is not ready\n");
		goto ERROR;
	}

	csram_res = platform_get_resource(pdev, IORESOURCE_MEM, 1);
	if (!csram_res) {
		ret = -ENODEV;
		pr_info("cpuhvfs resource is not found\n");
		goto ERROR;
	}

	csram_base = ioremap(csram_res->start, resource_size(csram_res));
	if (IS_ERR_OR_NULL((void *)csram_base)) {
		ret = -ENOMEM;
		pr_info("find csram base failed\n");
		goto ERROR;
	}

ERROR:
	return ret;
}

unsigned int csram_read(unsigned int offs)
{
	if (IS_ERR_OR_NULL((void *)csram_base))
		return 0;
	return __raw_readl(csram_base + (offs));
}

void csram_write(unsigned int offs, unsigned int val)
{
	if (IS_ERR_OR_NULL((void *)csram_base))
		return;
	__raw_writel(val, csram_base + (offs));
}

u32 cm_mgr_get_perfs_mt8196(int num)
{
	if (num < 0 || num >= cm_mgr_get_num_perf())
		return 0;
	return cm_mgr_perfs[num];
}

static void check_cm_mgr_status_mt8196(unsigned int cluster, unsigned int freq,
					   unsigned int idx)
{
	unsigned int bcpu_opp_max;
	unsigned long spinlock_save_flag;

	if (!cm_mgr_get_enable())
		return;

	spin_lock_irqsave(&cm_mgr_lock, spinlock_save_flag);

	prev_freq_idx[cluster] = idx;
	prev_freq[cluster] = freq;

	if (prev_freq_idx[CM_MGR_B] < prev_freq_idx[CM_MGR_BB])
		bcpu_opp_max = prev_freq_idx[CM_MGR_B];
	else
		bcpu_opp_max = prev_freq_idx[CM_MGR_BB];

	spin_unlock_irqrestore(&cm_mgr_lock, spinlock_save_flag);
	cm_mgr_update_dram_by_cpu_opp(bcpu_opp_max);
}

static int cm_mgr_check_dts_setting_mt8196(struct platform_device *pdev)
{
#if IS_ENABLED(CONFIG_MTK_DVFSRC)
	int i = 0;
#endif /* CONFIG_MTK_DVFSRC */
	int ret = 0;
	int temp = 0;
	struct device_node *node = pdev->dev.of_node;
	struct icc_path *bw_path;

	ret = of_count_phandle_with_args(node, "required-opps", NULL);
	if (ret > 0) {
		cm_mgr_set_num_perf(ret);
		pr_info("%s(%d): required_opps count %d\n", __func__, __LINE__,
			ret);
		cm_num_opp = ret;
	} else {
		ret = -1;
		pr_info("%s(%d): fail to get required_opps count from dts.\n",
			__func__, __LINE__);
		goto ERROR;
	}

	cm_mgr_perfs = devm_kzalloc(&pdev->dev, ret * sizeof(u32), GFP_KERNEL);
	if (!cm_mgr_perfs) {
		ret = -ENOMEM;
		pr_info("%s(%d): fail to kzalloc cm_mgr_perfs.\n", __func__,
			__LINE__);
		goto ERROR;
	}

#if IS_ENABLED(CONFIG_MTK_DVFSRC)
	for (i = 0; i < ret; i++)
		cm_mgr_perfs[i] = dvfsrc_get_required_opp_peak_bw(node, i);
#endif /* CONFIG_MTK_DVFSRC */

	ret = of_property_read_u32(node, "mediatek,cm-mgr-num-array", &temp);
	if (ret) {
		pr_info("%s(%d): fail to get cm_mgr_num_array from dts. ret %d\n",
			__func__, __LINE__, ret);
		goto ERROR;
	} else {
		cm_mgr_set_num_array(temp);
		pr_info("%s(%d): cm_mgr_num_array %d\n", __func__, __LINE__,
			cm_mgr_get_num_array());
	}

	bw_path = of_icc_get(&pdev->dev, "cm-perf-bw");
	if (IS_ERR(bw_path)) {
		ret = -1;
		dev_info(&pdev->dev, "get cm_perf_bw fail\n");
		cm_mgr_set_bw_path(NULL);
		pr_info("%s(%d): fail to get cm_perf_bw path from dts.\n",
			__func__, __LINE__);
		goto ERROR;
	} else
		cm_mgr_set_bw_path(bw_path);

	ret = of_property_read_u32(node, "mediatek,cm-perf-mode-enable", &temp);
	if (ret) {
		pr_info("%s(%d): fail to get cm_perf_mode_enable from dts. ret %d\n",
			__func__, __LINE__, ret);
		goto ERROR;
	} else {
		cm_mgr_set_perf_mode_enable(temp);
		pr_info("%s(%d): cm_perf_mode_enable %d\n", __func__, __LINE__,
			cm_mgr_get_perf_mode_enable());
	}

	ret = of_property_read_u32(node, "mediatek,cm-perf-mode-ceiling-opp", &temp);
	if (ret) {
		pr_info("%s(%d): fail to get cm_perf_mode_ceiling_opp from dts. ret %d\n",
			__func__, __LINE__, ret);
		goto ERROR;
	} else {
		cm_mgr_set_perf_mode_ceiling_opp(temp);
		pr_info("%s(%d): cm_perf_mode_ceiling_opp %d\n", __func__,
			__LINE__, cm_mgr_get_perf_mode_ceiling_opp());
	}

	ret = of_property_read_u32(node, "mediatek,cm-perf-mode-thd", &temp);
	if (ret) {
		pr_info("%s(%d): fail to get cm_perf_mode_thd from dts. ret %d\n",
			__func__, __LINE__, ret);
		goto ERROR;
	} else {
		cm_mgr_set_perf_mode_thd(temp);
		pr_info("%s(%d): cm_perf_mode_thd %d\n", __func__, __LINE__,
			cm_mgr_get_perf_mode_thd());
	}

	return 0;

ERROR:
	return ret;
}

static int platform_cm_mgr_probe(struct platform_device *pdev)
{
	int ret = 0;
	struct device *dev = &pdev->dev;

	spin_lock_init(&cm_mgr_lock);
	ret = cm_mgr_check_dts_setting_mt8196(pdev);
	if (ret) {
		dev_err(dev, "%s(%d): fail to get platform data from dts. ret %d\n",
			__func__, __LINE__, ret);
		goto ERROR;
	}

	ret = cm_mgr_check_dts_setting(pdev);
	if (ret) {
		dev_err(dev, "%s(%d): fail to get common data from dts. ret %d\n",
			__func__, __LINE__, ret);
		goto ERROR;
	}

	ret = cm_mgr_common_init();
	if (ret) {
		dev_err(dev, "%s(%d): fail to common init. ret %d\n", __func__,
			__LINE__, ret);
		goto ERROR;
	}

	ret = cm_get_base_addr(dev);
	if (ret) {
		dev_err(dev, "%s(%d): fail to get cm csram base. ret %d\n", __func__,
			__LINE__, ret);
		goto ERROR;
	}

	local_hk.cm_mgr_get_perfs = cm_mgr_get_perfs_mt8196;
	local_hk.check_cm_mgr_status = check_cm_mgr_status_mt8196;
	#if IS_ENABLED(CONFIG_MTK_CM_IPI)
	local_hk.cm_mgr_to_sspm_command = cm_mgr_to_sspm_command_ipi;
	#else
	local_hk.cm_mgr_to_sspm_command = cm_mgr_to_sspm_command_common;
	#endif

	cm_mgr_register_hook(&local_hk);

	dev_pm_genpd_set_performance_state(&pdev->dev, 0);

	cm_mgr_get_sspm_version();

	local_hk.cm_mgr_to_sspm_command(IPI_CM_MGR_PERF_MODE_ENABLE,
				   cm_mgr_get_perf_mode_enable());
	local_hk.cm_mgr_to_sspm_command(IPI_CM_MGR_PERF_MODE_CEILING_OPP,
				   cm_mgr_get_perf_mode_ceiling_opp());
	local_hk.cm_mgr_to_sspm_command(IPI_CM_MGR_PERF_MODE_THD,
				   cm_mgr_get_perf_mode_thd());
	local_hk.cm_mgr_to_sspm_command(IPI_CM_MGR_CHIP_VER, cm_chip_ver);
	local_hk.cm_mgr_to_sspm_command(IPI_CM_MGR_ENABLE, cm_mgr_get_enable());

	dev_info(dev, "%s(%d): platform-cm_mgr_probe Done.\n", __func__, __LINE__);

	return 0;

ERROR:
	return ret;
}

static int platform_cm_mgr_remove(struct platform_device *pdev)
{
	cm_mgr_unregister_hook(&local_hk);
	cm_mgr_common_exit();
	icc_put(cm_mgr_get_bw_path());

	return 0;
}

static const struct of_device_id platform_cm_mgr_of_match[] = {
	{
		.compatible = "mediatek,mt8196-cm-mgr",
	},
	{},
};
MODULE_DEVICE_TABLE(of, platform_cm_mgr_of_match);

static const struct platform_device_id platform_cm_mgr_id_table[] = {
	{ "mt8196-cm-mgr", 0 },
	{},
};

static struct platform_driver mtk_platform_cm_mgr_driver = {
	.probe = platform_cm_mgr_probe,
	.remove = platform_cm_mgr_remove,
	.driver = {
		.name = "mt8196-cm-mgr",
		.owner = THIS_MODULE,
		.of_match_table = platform_cm_mgr_of_match,
	},
	.id_table = platform_cm_mgr_id_table,
};

/*
 * driver initialization entry point
 */
static int __init platform_cm_mgr_init(void)
{
	return platform_driver_register(&mtk_platform_cm_mgr_driver);
}

static void __exit platform_cm_mgr_exit(void)
{
	platform_driver_unregister(&mtk_platform_cm_mgr_driver);
	pr_info("%s(%d): platform-cm_mgr Exit.\n", __func__, __LINE__);
}
#if IS_BUILTIN(CONFIG_MTK_CM_MGR_MT8196)
module_init(platform_cm_mgr_init);
#else
subsys_initcall(platform_cm_mgr_init);
#endif
module_exit(platform_cm_mgr_exit);

MODULE_SOFTDEP("post: mtk-dvfsrc");
MODULE_DESCRIPTION("Mediatek cm_mgr driver");
MODULE_AUTHOR("Carlos Hung<carlos.hung@mediatek.com>");
MODULE_LICENSE("GPL");
