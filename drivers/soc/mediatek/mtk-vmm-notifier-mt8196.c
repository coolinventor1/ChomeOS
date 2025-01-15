// SPDX-License-Identifier: (GPL-2.0 OR MIT)
/*
 * Copyright (c) 2025 MediaTek Inc.
 * Author: Yunfei Dong <yunfei.dong@mediatek.com>
 */

#include "mtk-vmm-subsys.h"

#if IS_ENABLED(CONFIG_MTK_TINYSYS_VCP_SUPPORT)
static int vmm_vcp_notifier(struct notifier_block *nb, unsigned long vcp_event, void *unused)
{
	struct mtk_vmm_main_dev *main_dev = container_of(nb, struct mtk_vmm_main_dev, vcp_nb);

	mtk_vmm_err("vcp suspend-%ld", vcp_event);

	mutex_lock(&main_dev->ctrl_mutex);
	switch (vcp_event) {
	case VCP_EVENT_SUSPEND:
	case VCP_EVENT_STOP:
		mtk_vmm_err("vcp suspend-%ld", vcp_event);
		break;
	case VCP_EVENT_READY:
	case VCP_EVENT_RESUME:
		main_dev->vcp_is_alive = true;
		if (main_dev->need_update)
			vmm_locked_hwccf_ctrl(main_dev, !!atomic_read(&main_dev->mtcmos_status),
					      HW_CCF_AP_VOTER_BIT);
		//vmm_vcp_init_thread();
		mtk_vmm_err("vcp is alive-%ld", vcp_event);
		break;
	}
	mutex_unlock(&main_dev->ctrl_mutex);

	return NOTIFY_DONE;
}
#endif

static int mtk_vmm_main_probe(struct platform_device *pdev)
{
	struct mtk_vmm_main_dev *main_dev;
	int ret;
	//struct task_struct *kthr_vcp;

	mtk_vmm_dbg("main prob done.");

	main_dev = devm_kzalloc(&pdev->dev, sizeof(*main_dev), GFP_KERNEL);
	if (!main_dev)
		return -ENOMEM;

	main_dev->plat_dev = pdev;

	mutex_init(&main_dev->ctrl_mutex);
	atomic_set(&main_dev->mtcmos_status, 1);

	main_dev->need_update = true;
	main_dev->vmm_user_counter = 0;

	platform_set_drvdata(pdev, main_dev);

	main_dev->hwccf_regmap=
		syscon_regmap_lookup_by_phandle(pdev->dev.of_node, "mm-hw-ccf-regmap");
	if (PTR_ERR(main_dev->hwccf_regmap) == -ENODEV) {
		mtk_vmm_err("hwccf regmap is null\n");
		return -ENODEV;
	} else if (IS_ERR(main_dev->hwccf_regmap)) {
		mtk_vmm_err("cannot find hwccf controller.\n");
		return PTR_ERR(main_dev->hwccf_regmap);
	}

	ret = of_platform_populate(pdev->dev.of_node, NULL, NULL,
				   &pdev->dev);
	if (ret) {
		dev_err(&pdev->dev, "Main device of_platform_populate failed.");
		return ret;
	}

#if IS_ENABLED(CONFIG_MTK_TINYSYS_VCP_SUPPORT)
	main_dev->vcp_nb.notifier_call = vmm_vcp_notifier;
	vcp_A_register_notify_ex(IMGSYS_FEATURE_ID, &main_dev->vcp_nb);
#endif

	//kthr_vcp = kthread_run(vmm_vcp_init_thread, NULL, "vmm-vcp");
	//if (IS_ERR(kthr_vcp))
	//	mtk_vmm_err("create kthread vmm_vcp_init_thread failed");
	mtk_vmm_dbg("main prob done.");

	return 0;
}

static const struct of_device_id of_vmm_main_match_tbl[] = {
	{
		.compatible = "mediatek,mtk_vmm_main",
	},
	{}
};
MODULE_DEVICE_TABLE(of, of_vmm_main_match_tbl);

static struct platform_driver vmm_notifier_main_drv = {
	.probe = mtk_vmm_main_probe,
	.driver = {
		.name = "mtk-vmm-main",
		.of_match_table = of_vmm_main_match_tbl,
	},
};
module_platform_driver(vmm_notifier_main_drv);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Mediatek vmm main driver");
