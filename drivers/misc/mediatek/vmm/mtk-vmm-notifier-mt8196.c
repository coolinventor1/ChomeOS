// SPDX-License-Identifier: (GPL-2.0 OR MIT)
/*
 * Copyright (c) 2025 MediaTek Inc.
 * Author: Yunfei Dong <yunfei.dong@mediatek.com>
 */

#include <linux/io.h>
#include <linux/poll.h>
#include <linux/iopoll.h>
#include <linux/device.h>
#include <linux/module.h>
#include <linux/of_platform.h>
#include <linux/notifier.h>
#include <linux/timekeeping.h>
#include <linux/pm_domain.h>
#include <linux/pm_runtime.h>
#include <linux/delay.h>
#include <linux/clk.h>
#include <linux/kthread.h>

#include "vcp_status.h"

#define VMM_LOGI(fmt, args...) \
	pr_notice("[vmm] %s(%d): " fmt "\n", __func__, __LINE__, ##args)

#define VMM_LOGE(fmt, args...) \
	pr_notice("[vmm] error %s(),%d: " fmt "\n", __func__, __LINE__, ##args)

#define VMM_LOGF(fmt, args...) \
	pr_notice("[vmm] fatal %s(),%d: " fmt "\n", __func__, __LINE__, ##args)

#define POLL_DELAY_US                             (1)
#define TIMEOUT_500US                             (500)
#define TIMEOUT_1000US                            (1000)
#define TIMEOUT_100000US                          (100000)

#define HW_CCF_AP_VOTER_BIT                       (1)
#define MM_HW_CCF_BASE                            (0x31B00000)
#define HW_CCF_BACKUP2_DONE_OFST                  (0x144C)
#define HW_CCF_XPU0_BACKUP2_SET_OFST              (0x238)
#define HW_CCF_BACKUP2_SET_STATUS_OFST            (0x148C)
#define HW_CCF_XPU0_BACKUP2_CLR_OFST              (0x23C)
#define HW_CCF_BACKUP2_CLR_STATUS_OFST            (0x1490)
#define HW_CCF_BACKUP2_ENABLE_OFST                (0x1440)
#define HW_CCF_BACKUP2_STATUS_OFST                (0x1444)
#define HW_CCF_BACKUP2_STATUS_DBG_OFST	          (0x1448)

enum POWER_DOMAIN_ID {
	PD_VDE0,
	PD_VDE1,
	PD_VDE_VCORE0,
	PD_NUM
};

struct vmm_notifier_data {
	struct notifier_block notifier;
	u32 pd_id;
	void __iomem *base;
	unsigned long timestamp;
};

static void __iomem *g_maped_hwccf_base;
static struct device *vmm_dev[PD_NUM];
static struct vmm_notifier_data global_data[PD_NUM];
struct mutex ctrl_mutex;
static int vmm_user_counter;
struct device *pm_domain_devs[PD_NUM];

static void vmm_notifier_timeout_debug_dump(int line)
{
	if (g_maped_hwccf_base) {
		VMM_LOGI("%s %d: set(0x%x),clr(0x%x),en(0x%x),st(0x%x),std(0x%x)\n",
			 __func__, line,
			 readl_relaxed(g_maped_hwccf_base + HW_CCF_XPU0_BACKUP2_SET_OFST),
			 readl_relaxed(g_maped_hwccf_base + HW_CCF_XPU0_BACKUP2_CLR_OFST),
			 readl_relaxed(g_maped_hwccf_base + HW_CCF_BACKUP2_ENABLE_OFST),
			 readl_relaxed(g_maped_hwccf_base + HW_CCF_BACKUP2_STATUS_OFST),
			 readl_relaxed(g_maped_hwccf_base + HW_CCF_BACKUP2_STATUS_DBG_OFST));

		VMM_LOGI("done(0x%x),set_s(0x%x),clr_s(0x%x)\n",
			 readl_relaxed(g_maped_hwccf_base + HW_CCF_BACKUP2_DONE_OFST),
			 readl_relaxed(g_maped_hwccf_base + HW_CCF_BACKUP2_SET_STATUS_OFST),
			 readl_relaxed(g_maped_hwccf_base + HW_CCF_BACKUP2_CLR_STATUS_OFST));
	} else {
		VMM_LOGE("g_maped_hwccf_base is null, need to ioremap first\n");
	}
}

static void vmm_locked_hwccf_ctrl(bool enable, unsigned int vote_bit)
{
	void __iomem *hwccf_done = 0;
	void __iomem *ctrl_reg = 0;
	void __iomem *hwccf_ctrl_status = 0;
	unsigned int val = 0;
	int tmp = 0;

	if (g_maped_hwccf_base) {
		hwccf_done = g_maped_hwccf_base + HW_CCF_BACKUP2_DONE_OFST;
		ctrl_reg = (enable) ?
			(g_maped_hwccf_base + HW_CCF_XPU0_BACKUP2_SET_OFST) :
			(g_maped_hwccf_base + HW_CCF_XPU0_BACKUP2_CLR_OFST);
		hwccf_ctrl_status = (enable) ?
			(g_maped_hwccf_base + HW_CCF_BACKUP2_SET_STATUS_OFST) :
			(g_maped_hwccf_base + HW_CCF_BACKUP2_CLR_STATUS_OFST);
		val = (enable) ? BIT(vote_bit) : 0;

		// polling done
		if (readl_poll_timeout_atomic
			(hwccf_done, tmp, (tmp & BIT(vote_bit)) == BIT(vote_bit),
			POLL_DELAY_US, TIMEOUT_1000US) < 0)
			vmm_notifier_timeout_debug_dump(__LINE__);

		// set/clr
		writel_relaxed(BIT(vote_bit), ctrl_reg);

		// polling
		if (readl_poll_timeout_atomic
			(ctrl_reg, tmp, (tmp & BIT(vote_bit)) == val, POLL_DELAY_US, TIMEOUT_1000US) < 0)
			vmm_notifier_timeout_debug_dump(__LINE__);

		// polling done
		if (readl_poll_timeout_atomic
			(hwccf_done, tmp, (tmp & BIT(vote_bit)) == BIT(vote_bit),
			POLL_DELAY_US, TIMEOUT_1000US) < 0)
			vmm_notifier_timeout_debug_dump(__LINE__);

		// wait for current done
		if (readl_poll_timeout_atomic
			(hwccf_ctrl_status, tmp, (tmp & BIT(vote_bit)) == 0, POLL_DELAY_US, TIMEOUT_1000US) < 0)
			vmm_notifier_timeout_debug_dump(__LINE__);
	} else {
		VMM_LOGE("g_maped_hwccf_base is null, need to ioremap first\n");
	}
}

static int vmm_locked_buck_ctrl(bool enable)
{
	int pre_cnt = vmm_user_counter;

	if (enable)
		vmm_user_counter++;
	else
		vmm_user_counter--;

	if (pre_cnt == 0 && vmm_user_counter == 1)
		vmm_locked_hwccf_ctrl(true, HW_CCF_AP_VOTER_BIT);
	else if (pre_cnt == 1 && vmm_user_counter == 0)
		vmm_locked_hwccf_ctrl(false, HW_CCF_AP_VOTER_BIT);

	return 0;
}

static int mtk_camera_pd_callback(struct notifier_block *nb,
		unsigned long flags, void *data)
{
	int ret = 0;

	mutex_lock(&ctrl_mutex);

	if (flags == GENPD_NOTIFY_PRE_ON)
		ret = vmm_locked_buck_ctrl(true);
	else if (flags == GENPD_NOTIFY_OFF)
		ret = vmm_locked_buck_ctrl(false);

	mutex_unlock(&ctrl_mutex);

	return ret;
}

static int vmm_pm_runtime_enable(struct device *dev, u32 pd_id)
{
	int ret;
	s32 err = 0;
	struct vmm_notifier_data *data;

	if (pd_id >= PD_NUM) {
		VMM_LOGI("pd_id = %d. overflow\n", pd_id);
		return 0;
	}

	data = &global_data[pd_id];
	dev = dev_pm_domain_attach_by_id(dev, 0);
	if (dev == NULL) {
		VMM_LOGI("dev is null! id=%d\n", pd_id);
		return 0;
	}
	if (IS_ERR(dev)) {
		err = PTR_ERR(dev) ? : -ENODATA;
		VMM_LOGI("failed to get vmm. error: %d.pd_id=%d\n", err, pd_id);
		return 0;
	}

	pm_domain_devs[pd_id] = dev;
	ret = pm_runtime_get_sync(dev);
	if (ret < 0)
		VMM_LOGE("vmm get sync fail pd_id=%d, ret=%d!!\n", pd_id, ret);

	mutex_lock(&ctrl_mutex);
	vmm_locked_buck_ctrl(true);
	mutex_unlock(&ctrl_mutex);

	data->notifier.notifier_call = mtk_camera_pd_callback;
	data->pd_id = pd_id;
	ret = dev_pm_genpd_add_notifier(dev, &data->notifier);
	if (ret)
		VMM_LOGE("vmm gen pd add notifier fail(%d)\n", ret);
	return 0;
}

static int vmm_vcp_init_thread(void *data)
{
	int i, retry = 0, ret, retry_cnt = 100;
	struct device *dev;

	while (!is_vcp_ready_ex(MMDVFS_MMUP_FEATURE_ID) || !is_vcp_ready_ex(MMDVFS_VCP_FEATURE_ID)) {
		if (++retry > retry_cnt) {
			VMM_LOGE("vcp and mmup is not ready yet");
			return -ETIMEDOUT;
		}
		ssleep(1);
	}

	mutex_lock(&ctrl_mutex);
	vmm_locked_buck_ctrl(true);
	mutex_unlock(&ctrl_mutex);

	for (i = 0; i < PD_NUM; i++) {
		dev = vmm_dev[i];
		if (dev != NULL)
			vmm_pm_runtime_enable(dev, i);
		else
			VMM_LOGE("vmm_pm_runtime_enable %d failed.", i);
	}

	for (i = 0; i < PD_NUM; i++) {
		if (pm_domain_devs[i] == NULL) {
			VMM_LOGI("pm_domain_devs[%d] is null\n", i);
			continue;
		}
		ret = pm_runtime_put_sync(pm_domain_devs[i]);
		if (ret < 0)
			VMM_LOGI("fail to put_sync id=%d, ret=%d!!!\n", i, ret);
	}
	mutex_lock(&ctrl_mutex);
	vmm_locked_buck_ctrl(false);
	mutex_unlock(&ctrl_mutex);

	VMM_LOGF("vmm init thread done vmm_user_counter=%d\n", vmm_user_counter);

	return 0;
}

static int vmm_notifier_probe(struct platform_device *pdev)
{
	int ret;
	struct device *dev = &pdev->dev;
	u32 pd_id;

	ret = of_property_read_u32(dev->of_node, "pd-id", &pd_id);
	if (ret) {
		VMM_LOGE("vmm property read fail(%d)", ret);
		return -ENODEV;
	}

	if (pd_id >= PD_NUM) {
		VMM_LOGE("vmm invalid pd_id in dts(%u)", pd_id);
		return -ENODEV;
	}

	vmm_dev[pd_id] = dev;
	VMM_LOGI("pd_id[%d] vmm_vnter[%d] end\n", pd_id, vmm_user_counter);
	return 0;
}

static const struct of_device_id of_vmm_notifier_match_tbl[] = {
	{
		.compatible = "mediatek,vmm_notifier_mt8196",
	},
	{}
};

static struct platform_driver drv_vmm_notifier = {
	.probe = vmm_notifier_probe,
	.driver = {
		.name = "mtk-vmm-notifier-mt8196",
		.of_match_table = of_vmm_notifier_match_tbl,
	},
};
MODULE_DEVICE_TABLE(of, of_vmm_notifier_match_tbl);

static int __init mtk_vmm_notifier_init(void)
{
	struct task_struct *kthr_vcp;
	unsigned int ccf_reg_size = 0x10000;
	s32 status;

	mutex_init(&ctrl_mutex);

	VMM_LOGI("[%s][%d] start\n", __func__, __LINE__);
	vmm_user_counter = 0;
	g_maped_hwccf_base = ioremap(MM_HW_CCF_BASE, ccf_reg_size);
	if (g_maped_hwccf_base == NULL) {
		pr_notice("Failed to ioremap reg(0x%x)\n", MM_HW_CCF_BASE);
		return -ENODEV;
	}
	status = platform_driver_register(&drv_vmm_notifier);
	if (status) {
		pr_notice("Failed to register VMM dbg driver(%d)\n", status);
		return -ENODEV;
	}

	VMM_LOGI("[%s][%d] end, vmm_user_counter=%d\n", __func__, __LINE__, vmm_user_counter);
	kthr_vcp = kthread_run(vmm_vcp_init_thread, NULL, "vmm-vcp");
	if (IS_ERR(kthr_vcp))
		VMM_LOGE("create kthread vmm_vcp_init_thread failed");

	return 0;
}

static void __exit mtk_vmm_notifier_exit(void)
{
	if (g_maped_hwccf_base)
		iounmap(g_maped_hwccf_base);
	platform_driver_unregister(&drv_vmm_notifier);
}

int vmm_isp_ctrl_notify(int openIsp)
{
	return 0;
}
EXPORT_SYMBOL_GPL(vmm_isp_ctrl_notify);

int mtk_vmm_notify_ut_ctrl(const char *val, const struct kernel_param *kp)
{
	unsigned int enable;
	unsigned int vote_bit;
	int ret;

	ret = sscanf(val, "%u %u", &enable, &vote_bit);
	if (ret <= 0) {
		VMM_LOGI("sscanf ret is wrong %d\n", ret);
		return 0;
	}
	VMM_LOGI("[%s][%d] en[%u] vote_bit[%u]\n", __func__, __LINE__, enable, vote_bit);

	vmm_locked_hwccf_ctrl((enable > 0), vote_bit);
	return 0;
}

static const struct kernel_param_ops vmm_notify_ut_ctrl_ops = {
	.set = mtk_vmm_notify_ut_ctrl,
};

module_param_cb(vmm_notify_ut_ctrl, &vmm_notify_ut_ctrl_ops, NULL, 0644);
MODULE_PARM_DESC(vmm_notify_ut_ctrl, "vmm_notify_ut_ctrl");

module_init(mtk_vmm_notifier_init);
module_exit(mtk_vmm_notifier_exit);
MODULE_DESCRIPTION("MTK VMM notifier driver");
MODULE_LICENSE("GPL");
