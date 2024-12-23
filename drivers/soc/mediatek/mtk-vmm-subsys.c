// SPDX-License-Identifier: (GPL-2.0 OR MIT)
/*
 * Copyright (c) 2025 MediaTek Inc.
 * Author: Yunfei Dong <yunfei.dong@mediatek.com>
 */

#include "mtk-vmm-subsys.h"

#define MTK_VMM_ID_VDEC_VCORE	0

#define DELAY_US      1
#define POLL_TIMEOUT  10000

#define MTK_VMM_REGULAR(match, _name)              \
[MTK_VMM_ID_##_name] = {                           \
	.desc = {                                  \
		.name = match,                     \
		.of_match = of_match_ptr(match),   \
		.ops = &mtk_vmm_regulator_ops,     \
		.type = REGULATOR_VOLTAGE,         \
		.id = MTK_VMM_ID_##_name,          \
		.owner = THIS_MODULE,              \
	},	\
}

/*
 * struct mtk_vmm_regulator - mtk vmm regulators' information
 *
 * @desc: standard fields of regulator description.
 */
struct mtk_vmm_regulator {
	struct regulator_desc	desc;
};

/*
 * struct mtk_vmm_regulator_init_data - mtk vmm regulators' init data
 *
 * @size: num of regulators
 * @regulator_info: regulator info.
 */
struct mtk_vmm_regulator_init_data {
	u32 size;
	struct mtk_vmm_regulator *regulator_info;
};

static void mtk_vmm_user_debug_dump(struct mtk_vmm_user_drv *user_drv, int line)
{
	u32 value0, value1, value2, value3, value4, value5, value6, value7;

	regmap_read(user_drv->hwccf_regmap, HW_CCF_XPU0_BACKUP2_SET, &value0);
	regmap_read(user_drv->hwccf_regmap, HW_CCF_XPU0_BACKUP2_CLR, &value1);
	regmap_read(user_drv->hwccf_regmap, HW_CCF_BACKUP2_ENABLE, &value2);
	regmap_read(user_drv->hwccf_regmap, HW_CCF_BACKUP2_STATUS, &value3);
	regmap_read(user_drv->hwccf_regmap, HW_CCF_BACKUP2_STATUS_DBG, &value4);
	regmap_read(user_drv->hwccf_regmap, HW_CCF_BACKUP2_DONE, &value5);
	regmap_read(user_drv->hwccf_regmap, HW_CCF_BACKUP2_SET_STATUS, &value6);
	regmap_read(user_drv->hwccf_regmap, HW_CCF_BACKUP2_CLR_STATUS, &value7);

	mtk_vmm_err(user_drv->dev, "%d: (0x%x, 0x%x), (0x%x) (0x%x 0x%x) (0x%x), (0x%x 0x%x)\n",
		    line, value0, value1, value2, value3, value4, value5, value6, value7);
}

static int mtk_vmm_hwccf_ctrl(struct mtk_vmm_user_drv *user_drv, bool enable,
			      unsigned int vote_bit)
{
	u32 ctrl_reg = enable ? HW_CCF_XPU0_BACKUP2_SET : HW_CCF_XPU0_BACKUP2_CLR;
	u32 hwccf_ctrl_status =	enable ? HW_CCF_BACKUP2_SET_STATUS : HW_CCF_BACKUP2_CLR_STATUS;
	u32 hwccf_done = HW_CCF_BACKUP2_DONE;
	unsigned int bit_val = BIT(vote_bit);
	int tmp, ret = 0;

	if (IS_ERR_OR_NULL(user_drv->hwccf_regmap)) {
		mtk_vmm_err(user_drv->dev, "hwccf_reg_base is null, need to map first.");
		return -ENODEV;
	}

	mutex_lock(&user_drv->main_drv->ctrl_mutex);

	if (!user_drv->main_drv->vcp_is_active)
		goto ctrl_end;

	/* polling hwccf write data done */
	ret = regmap_read_poll_timeout(user_drv->hwccf_regmap, hwccf_done, tmp,
				       ((tmp & bit_val) == bit_val), DELAY_US, POLL_TIMEOUT);
	if (ret < 0) {
		mtk_vmm_user_debug_dump(user_drv, __LINE__);
		goto ctrl_end;
	}

	/* set and clr data */
	ret = regmap_write(user_drv->hwccf_regmap, ctrl_reg, bit_val);
	if (ret) {
		mtk_vmm_user_debug_dump(user_drv, __LINE__);
		goto ctrl_end;
	}

	/* polling hwccf write data done */
	ret = regmap_read_poll_timeout(user_drv->hwccf_regmap, hwccf_done, tmp,
				       ((tmp & bit_val) == bit_val), DELAY_US, POLL_TIMEOUT);
	if (ret < 0) {
		mtk_vmm_user_debug_dump(user_drv, __LINE__);
		goto ctrl_end;
	}

	/* wait for current done */
	ret = regmap_read_poll_timeout(user_drv->hwccf_regmap, hwccf_ctrl_status, tmp,
				       !(tmp & bit_val), DELAY_US, POLL_TIMEOUT);
	if (ret < 0) {
		mtk_vmm_user_debug_dump(user_drv, __LINE__);
		goto ctrl_end;
	}

ctrl_end:
	mutex_unlock(&user_drv->main_drv->ctrl_mutex);

	return ret;
}

static int mtk_vmm_vdec_is_enabled(struct regulator_dev *rdev)
{
	struct mtk_vmm_user_drv *user_drv = rdev_get_drvdata(rdev);
	int ret;
	u32 val;

	ret = regmap_read(user_drv->hwccf_regmap, HW_CCF_BACKUP2_ENABLE, &val);
	if (ret < 0) {
		mtk_vmm_err(user_drv->dev, "vmm read buck status failed\n");
		return ret;
	}

	return val & BIT(HW_CCF_AP_VOTER_BIT);
}

static int mtk_vmm_vdec_enable(struct regulator_dev *rdev)
{
	struct mtk_vmm_user_drv *user_drv = rdev_get_drvdata(rdev);
	int ret;

	mtk_vmm_dbg(user_drv->dev, "enable vmm driver %d", user_drv->main_drv->vcp_is_active);

	ret = mtk_vmm_hwccf_ctrl(user_drv, true, HW_CCF_AP_VOTER_BIT);
	if (ret < 0)
		mtk_vmm_err(user_drv->dev, "failed to enable hwccf, ret=%d\n", ret);

	return ret;
}

static int mtk_vmm_vdec_disable(struct regulator_dev *rdev)
{
	struct mtk_vmm_user_drv *user_drv = rdev_get_drvdata(rdev);
	int ret = 0;

	mtk_vmm_dbg(user_drv->dev, "disable vmm driver %d", user_drv->main_drv->vcp_is_active);

	ret = mtk_vmm_hwccf_ctrl(user_drv, false, HW_CCF_AP_VOTER_BIT);
	if (ret < 0)
		mtk_vmm_err(user_drv->dev, "failed to disable hwccf, ret=%d\n", ret);

	return ret;
}

#if IS_ENABLED(CONFIG_MTK_VCP_RPROC)
static int mtk_vmm_vcp_init_thread(void *arg)
{
	struct mtk_vmm_user_drv *user_drv = arg;
	struct mtk_vmm_main_drv *main_drv = user_drv->main_drv;
	struct device *main_dev = &main_drv->plat_dev->dev;
	struct device_link *dev_link;
	int retry = 0, retry_cnt = 10000;

	while (request_module("mtk-vcp")) {
		if (++retry > retry_cnt) {
			mtk_vmm_err(user_drv->dev, "failed to load mtk-vcp module");
			return -ENODEV;
		}
		ssleep(1);
	}

	if (of_property_read_u32(main_dev->of_node, "mediatek,vcp", &main_drv->vcp_phandle)) {
		mtk_vmm_err(user_drv->dev, "can't get vcp handle.\n");
		return -ENODEV;
	}

	main_drv->vcp_device = mtk_vcp_get_by_phandle(main_drv->vcp_phandle);
	while (!main_drv->vcp_device) {
		mtk_vmm_err(user_drv->dev, "get vcp device failed\n");
		return -ENODEV;
	}

	dev_link = device_link_add(user_drv->dev, main_drv->vcp_device->dev, 0);
	if (!dev_link) {
		mtk_vmm_err(user_drv->dev, "device link is NULL\n");
		return -EINVAL;
	}

	retry = 0;
	retry_cnt = 10000;
	while (!main_drv->vcp_device->data->vcp_is_ready(MMDVFS_MMUP_FEATURE_ID) ||
	       !main_drv->vcp_device->data->vcp_is_ready(MMDVFS_VCP_FEATURE_ID)) {
		if (++retry > retry_cnt) {
			mtk_vmm_err(user_drv->dev, "vcp and mmup is not ready yet.");
			return -ETIMEDOUT;
		}
		ssleep(1);
	}

	main_drv->vcp_is_active = true;
	main_drv->vcp_device->data->vcp_register_feature(main_drv->vcp_device, VMM_FEATURE_ID);
	mtk_vmm_dbg(user_drv->dev, "vcp and mmup are ready.\n");

	return 0;
}
#endif

static const struct regulator_ops mtk_vmm_regulator_ops = {
	.enable = mtk_vmm_vdec_enable,
	.disable = mtk_vmm_vdec_disable,
	.is_enabled = mtk_vmm_vdec_is_enabled,
};

static struct mtk_vmm_regulator mt8196_vmm_regulators[] = {
	MTK_VMM_REGULAR("vdec-vcore", VDEC_VCORE),
};

static const struct mtk_vmm_regulator_init_data mt8196_regulator_data = {
	.size = ARRAY_SIZE(mt8196_vmm_regulators),
	.regulator_info = &mt8196_vmm_regulators[0],
};

static const struct of_device_id mtk_vmm_regulator_match[] = {
	{
		.compatible = "mediatek,mt8196-vmm",
		.data = &mt8196_regulator_data,
	},
	{},
};
MODULE_DEVICE_TABLE(of, mtk_vmm_regulator_match);

static int mtk_vmm_user_probe(struct platform_device *pdev)
{
	const struct of_device_id *match;
	struct regulator_config config = { };
	struct regulator_dev *rdev;
	const struct mtk_vmm_regulator_init_data *regulator_init_data;
	struct mtk_vmm_regulator *mtk_regulators;
	struct device *dev = &pdev->dev;
	struct mtk_vmm_user_drv *user_drv;
	struct mtk_vmm_main_drv *main_drv;
	int i;

	if (!dev->parent) {
		dev_err(dev, "no parent for vmm hardware devices.\n");
		return -ENODEV;
	}

	match = of_match_node(mtk_vmm_regulator_match, dev->parent->of_node);
	if (!match) {
		dev_err(dev, "invalid compatible string\n");
		return -ENODEV;
	}

	main_drv = dev_get_drvdata(dev->parent);
	if (!main_drv) {
		dev_err(dev, "failed to get parent driver data");
		return -EINVAL;
	}

	user_drv = devm_kzalloc(dev, sizeof(*user_drv), GFP_KERNEL);
	if (!user_drv)
		return -ENOMEM;

	user_drv->dev = dev;
	user_drv->hwccf_regmap = main_drv->hwccf_regmap;
	user_drv->main_drv = main_drv;

	main_drv->user_drv = user_drv;

	platform_set_drvdata(pdev, user_drv);

	regulator_init_data = match->data;
	mtk_regulators = regulator_init_data->regulator_info;
	for (i = 0; i < regulator_init_data->size; i++) {
		config.dev = dev->parent;
		config.driver_data = user_drv;
		rdev = devm_regulator_register(dev, &(mtk_regulators + i)->desc, &config);
		if (IS_ERR(rdev)) {
			dev_err(dev, "failed to register %s\n", (mtk_regulators + i)->desc.name);
			return PTR_ERR(rdev);
		}
	}

#if IS_ENABLED(CONFIG_MTK_VCP_RPROC)
	user_drv->kthr_vcp = kthread_run(mtk_vmm_vcp_init_thread, user_drv, "vmm-vcp");
	if (IS_ERR(user_drv->kthr_vcp))
		dev_err(dev, "create kthread failed");
#endif

	mtk_vmm_dbg(dev, "subsys prob done.");
	return 0;
}

static int mtk_vmm_user_remove(struct platform_device *pdev)
{
#if IS_ENABLED(CONFIG_MTK_VCP_RPROC)
	struct mtk_vmm_user_drv *user_drv = dev_get_drvdata(&pdev->dev);
	struct mtk_vcp_device *vcp_device = user_drv->main_drv->vcp_device;

	vcp_device->data->vcp_deregister_feature(vcp_device, VMM_FEATURE_ID);
	device_link_remove(user_drv->dev, vcp_device->dev);
#endif
	return 0;
}

static struct platform_driver mtk_vmm_subsys_regulator_drv = {
	.probe = mtk_vmm_user_probe,
	.remove = mtk_vmm_user_remove,
	.driver = {
		.name = "mtk-vmm-subsys-regulator",
		.probe_type = PROBE_PREFER_ASYNCHRONOUS,
	},
};
module_platform_driver(mtk_vmm_subsys_regulator_drv);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Mediatek vmm subsys driver");
