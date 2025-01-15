// SPDX-License-Identifier: (GPL-2.0 OR MIT)
/*
 * Copyright (c) 2025 MediaTek Inc.
 * Author: Yunfei Dong <yunfei.dong@mediatek.com>
 */

#include "mtk-vmm-subsys.h"

static void vmm_notifier_timeout_debug_dump(struct mtk_vmm_main_dev *main_dev, int line)
{
	u32 value0, value1, value2, value3, value4, value5, value6, value7;

	regmap_read(main_dev->hwccf_regmap, HW_CCF_XPU0_BACKUP2_SET, &value0);
	regmap_read(main_dev->hwccf_regmap, HW_CCF_XPU0_BACKUP2_CLR, &value1);
	regmap_read(main_dev->hwccf_regmap, HW_CCF_BACKUP2_ENABLE, &value2);
	regmap_read(main_dev->hwccf_regmap, HW_CCF_BACKUP2_STATUS, &value3);
	regmap_read(main_dev->hwccf_regmap, HW_CCF_BACKUP2_STATUS_DBG, &value4);
	regmap_read(main_dev->hwccf_regmap, HW_CCF_BACKUP2_DONE, &value5);
	regmap_read(main_dev->hwccf_regmap, HW_CCF_BACKUP2_SET_STATUS, &value6);
	regmap_read(main_dev->hwccf_regmap, HW_CCF_BACKUP2_CLR_STATUS, &value7);

	mtk_vmm_dbg("%d: (0x%x, 0x%x), en(0x%x), st(0x%x), std(0x%x) done(0x%x), (0x%x 0x%x)\n",
		    line, value0, value1, value2, value3, value4, value5, value6, value7);
}

void vmm_locked_hwccf_ctrl(struct mtk_vmm_main_dev *main_dev, bool enable,
				  unsigned int vote_bit)
{
	u32 ctrl_reg = enable ? HW_CCF_XPU0_BACKUP2_SET : HW_CCF_XPU0_BACKUP2_CLR;
	u32 hwccf_ctrl_status =	enable ? HW_CCF_BACKUP2_SET_STATUS : HW_CCF_BACKUP2_CLR_STATUS;
	u32 hwccf_done = HW_CCF_BACKUP2_DONE;
	unsigned int bit_val = BIT(vote_bit);
	int tmp = 0, ret;

	if (IS_ERR_OR_NULL(main_dev->hwccf_regmap)) {
		mtk_vmm_err("hwccf_reg_base is null, need to map first.");
		return;
	}

	/* polling hwccf write data done */
	ret = regmap_read_poll_timeout(main_dev->hwccf_regmap, hwccf_done, tmp,
				       (tmp & bit_val) == bit_val, 1, 1000);
	if ( ret < 0)
		vmm_notifier_timeout_debug_dump(main_dev, __LINE__);

	/* set and clr data */
	ret = regmap_write(main_dev->hwccf_regmap, ctrl_reg, bit_val);
	if (ret)
		mtk_vmm_err("vdisp hwccf voter fail.");

	/* polling write data done no need*/
	ret = regmap_read_poll_timeout(main_dev->hwccf_regmap, ctrl_reg, tmp,
				       (tmp & bit_val) == bit_val, 1, 1000);
	if (ret < 0)
		vmm_notifier_timeout_debug_dump(main_dev, __LINE__);

	/* polling hwccf write data done */
	ret = regmap_read_poll_timeout(main_dev->hwccf_regmap, hwccf_done, tmp,
				       (tmp & bit_val) == bit_val, 1, 1000);
	if (ret < 0)
		vmm_notifier_timeout_debug_dump(main_dev, __LINE__);

	/* wait for current done */
	ret = regmap_read_poll_timeout(main_dev->hwccf_regmap, hwccf_ctrl_status, tmp,
				       (tmp & bit_val) == 0, 1, 1000);
	if (ret < 0)
		vmm_notifier_timeout_debug_dump(main_dev, __LINE__);

	main_dev->need_update = false;
}

/*static int vmm_locked_buck_ctrl(struct mtk_vmm_user_dev *vmm_dev, bool enable)
{
	int pre_cnt = drv_data.vmm_user_counter;

	if (enable)
		drv_data.vmm_user_counter++;
	else
		drv_data.vmm_user_counter--;

	if (pre_cnt == 0 && drv_data.vmm_user_counter == 1)
		vmm_locked_hwccf_ctrl(vmm_dev, true, HW_CCF_AP_VOTER_BIT);
	else if (pre_cnt == 1 && drv_data.vmm_user_counter == 0)
		vmm_locked_hwccf_ctrl(vmm_dev, false, HW_CCF_AP_VOTER_BIT);

	mtk_vmm_dbg("vmm_locked_buck_ctrl vmm_user_counter: %d\n", drv_data.vmm_user_counter);

	return 0;
}

static int mtk_vdec_pd_callback(struct notifier_block *nb, unsigned long flags, void *unused)
{
	struct mtk_vmm_user_dev *vmm_dev = container_of(nb, struct mtk_vmm_user_dev, pd_nb);
	int ret = 0, retry = 0, retry_cnt = 100;

	mutex_lock(&drv_data.ctrl_mutex);

	if (flags == GENPD_NOTIFY_PRE_ON)
		ret = vmm_locked_buck_ctrl(vmm_dev, true);
	else if (flags == GENPD_NOTIFY_OFF)
		ret = vmm_locked_buck_ctrl(vmm_dev, false);

	mutex_unlock(&drv_data.ctrl_mutex);

	return ret;
}*/

static int mtk_vdec_pd_callback(struct notifier_block *nb, unsigned long event, void *unused)
{
	struct mtk_vmm_user_dev *subsys_dev = container_of(nb, struct mtk_vmm_user_dev, pd_nb);

	mutex_lock(&subsys_dev->main_dev->ctrl_mutex);

	if (!subsys_dev->main_dev->vcp_is_alive)
		subsys_dev->main_dev->need_update = true;

	switch (event) {
	case GENPD_NOTIFY_PRE_ON:
		if ((atomic_read(&subsys_dev->main_dev->mtcmos_status) == 0 ||
		    subsys_dev->main_dev->need_update) &&
		    subsys_dev->main_dev->vcp_is_alive)
			vmm_locked_hwccf_ctrl(subsys_dev->main_dev, true, HW_CCF_AP_VOTER_BIT);
		atomic_set(&subsys_dev->main_dev->mtcmos_status, 1);
		break;
	case GENPD_NOTIFY_ON:
	case GENPD_NOTIFY_PRE_OFF:
		break;
	case GENPD_NOTIFY_OFF:
		atomic_set(&subsys_dev->main_dev->mtcmos_status, 0);
		vmm_locked_hwccf_ctrl(subsys_dev->main_dev, false, HW_CCF_AP_VOTER_BIT);
		break;
	default:
		break;
	}

	mutex_unlock(&subsys_dev->main_dev->ctrl_mutex);

	return 0;
}

/*static int vmm_vcp_init_thread(void)
{
	int i, retry = 0, retry_cnt = 100;

	while (!is_vcp_ready_ex(MMDVFS_MMUP_FEATURE_ID) ||
	       !is_vcp_ready_ex(MMDVFS_VCP_FEATURE_ID)) {
		if (++retry > retry_cnt) {
			mtk_vmm_err("vcp and mmup is not ready yet");
			return -ETIMEDOUT;
		}
		ssleep(1);
	}

	for (i = 0; i < MTK_VMM_PD_MAX; i++) {
		if (drv_data.user_data[i] == NULL) {
			mtk_vmm_err("user_data on is NULL: %d", i);
			continue;
		}

		mutex_lock(&drv_data.ctrl_mutex);
		vmm_locked_buck_ctrl(drv_data.user_data[i], true);
		mutex_unlock(&drv_data.ctrl_mutex);
	}

	for (i = 0; i < MTK_VMM_PD_MAX; i++) {
		if (drv_data.user_data[i] == NULL) {
			mtk_vmm_err("user_data is NULL: %d", i);
			continue;
		}

		mutex_lock(&drv_data.ctrl_mutex);
		vmm_locked_buck_ctrl(drv_data.user_data[i], false);
		mutex_unlock(&drv_data.ctrl_mutex);
	}

	mtk_vmm_dbg("vmm init thread done vmm_user_counter: %d\n", drv_data.vmm_user_counter);

	return 0;
}*/

static int vmm_attach_pm_domains(struct mtk_vmm_user_dev *subsys_dev)
{
	struct device *dev = subsys_dev->dev;
	int ret = 0, i = 0;

	subsys_dev->num_domains = of_count_phandle_with_args(dev->of_node, "power-domains",
							  "#power-domain-cells");
	if (!subsys_dev->num_domains) {
		mtk_vmm_err("no need to attach power domains.");
		return -EINVAL;
	} else if (subsys_dev->num_domains == 1) {
		subsys_dev->pd_nb.notifier_call = mtk_vdec_pd_callback;
		ret = dev_pm_genpd_add_notifier(dev, &subsys_dev->pd_nb);
		if (ret) {
			mtk_vmm_err("gen pd add notifier fail: %d %d\n", subsys_dev->pd_id,
				    subsys_dev->user_id);
			return ret;
		}

		return ret;
	}

	subsys_dev->virt_dev =
		devm_kmalloc_array(dev, subsys_dev->num_domains, sizeof(*dev), GFP_KERNEL);
	if (!subsys_dev->virt_dev)
		return -ENOMEM;

	for (i = 0; i < subsys_dev->num_domains; i++) {
		subsys_dev->virt_dev[i] = dev_pm_domain_attach_by_id(dev, i);
		if (IS_ERR_OR_NULL(subsys_dev->virt_dev[i])) {
			mtk_vmm_err("virt dev is null: %d %d\n",
				    subsys_dev->pd_id, subsys_dev->user_id);
			return PTR_ERR(subsys_dev->virt_dev[i]);
		}

		subsys_dev->pd_nb.notifier_call = mtk_vdec_pd_callback;
		ret = dev_pm_genpd_add_notifier(subsys_dev->virt_dev[i], &subsys_dev->pd_nb);
		if (ret) {
			mtk_vmm_err("gen pd add notifier fail: %d %d\n", subsys_dev->pd_id,
				    subsys_dev->user_id);
			return ret;
		}
	}

	return ret;
}

static int mtk_vmm_subsys_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct mtk_vmm_user_dev *subsys_dev;
	struct mtk_vmm_main_dev *main_dev;
	int ret;

	if (!dev->parent) {
		dev_err(dev, "no parent for vmm hardware devices.\n");
		return -ENODEV;
	}

	main_dev = dev_get_drvdata(dev->parent);
	if (!main_dev) {
		dev_err(dev, "failed to get parent driver data");
		return -EINVAL;
	}

	subsys_dev = devm_kzalloc(dev, sizeof(*subsys_dev), GFP_KERNEL);
	if (!subsys_dev)
		return -ENOMEM;

	subsys_dev->dev = dev;

	ret = of_property_read_u32(dev->of_node, "pd-id", &subsys_dev->pd_id);
	if (ret) {
		mtk_vmm_err("get power domain id fail %d.", ret);
		return -ENODEV;
	}

	ret = of_property_read_u32(dev->of_node, "user-id", &subsys_dev->user_id);
	if (ret) {
		mtk_vmm_err("get user id id fail %d.", ret);
		return -ENODEV;
	}

	if (subsys_dev->pd_id >= MTK_VMM_PD_MAX || subsys_dev->user_id >= MTK_VMM_USER_MAX) {
		mtk_vmm_err("id invalid: %d %d.", subsys_dev->pd_id, subsys_dev->user_id);
		return -EINVAL;
	}

	subsys_dev->hwccf_regmap = main_dev->hwccf_regmap;
	main_dev->subsys_dev[subsys_dev->pd_id]= subsys_dev;

	ret = vmm_attach_pm_domains(subsys_dev);

	mtk_vmm_dbg("subsys prob done %d %d %d.", subsys_dev->pd_id, subsys_dev->user_id,
		    subsys_dev->num_domains);

	return ret;
}

static const struct of_device_id of_vmm_subsys_match_tbl[] = {
	{
		.compatible = "mediatek,mtk_vmm_subsys_vdec",
	},
	{}
};
MODULE_DEVICE_TABLE(of, of_vmm_subsys_match_tbl);

static struct platform_driver vmm_notifier_drv = {
	.probe = mtk_vmm_subsys_probe,
	.driver = {
		.name = "mtk-vmm-subsys",
		.of_match_table = of_vmm_subsys_match_tbl,
	},
};
module_platform_driver(vmm_notifier_drv);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Mediatek vmm subsys driver");
