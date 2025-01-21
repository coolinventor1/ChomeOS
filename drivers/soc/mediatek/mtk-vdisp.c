// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2023 MediaTek Inc.
 */
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/mfd/syscon.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/pm_domain.h>
#include <linux/pm_runtime.h>
#include <linux/regmap.h>
#include <linux/regulator/driver.h>
#if IS_ENABLED(CONFIG_MTK_VCP_RPROC)
#include <linux/remoteproc/mtk_vcp_public.h>
#endif

#define VOTE_DELAY_US			2
#define HW_CCF_AP_VOTER_BIT		0
#define HW_CCF_XPU0_BACKUP1_SET		0x230
#define HW_CCF_XPU0_BACKUP1_CLR		0x234
#define HW_CCF_BACKUP1_DONE		0x143c
#define HW_CCF_BACKUP1_SET_STATUS	0x1484
#define HW_CCF_BACKUP1_CLR_STATUS	0x1488

struct mtk_vdisp_ctrl {
	struct device		*dev;
	struct mutex		lock;
	struct regmap		*hwccf_regmap;
	atomic_t		buck_on;
	bool			vcp_is_alive;
	bool			need_update;
	struct notifier_block	vcp_nb;
};

static void vdisp_hwccf_ctrl(struct mtk_vdisp_ctrl *priv, bool enable)
{
	u32 val;
	int ret;
	u32 ctrl_reg = (enable) ? HW_CCF_XPU0_BACKUP1_SET : HW_CCF_XPU0_BACKUP1_CLR;
	u32 hwccf_ctrl_status = (enable) ? HW_CCF_BACKUP1_SET_STATUS : HW_CCF_BACKUP1_CLR_STATUS;

	if (IS_ERR_OR_NULL(priv->hwccf_regmap))
		return;

	dev_dbg(priv->dev, "vdisp buck enable:%d", enable);
	ret = regmap_read_poll_timeout(priv->hwccf_regmap, HW_CCF_BACKUP1_DONE, val,
				       (val & BIT(HW_CCF_AP_VOTER_BIT)), VOTE_DELAY_US, 100000);
	if (ret)
		dev_err(priv->dev, "vdisp hwccf backup1-1 done timeout");

	ret = regmap_write(priv->hwccf_regmap, ctrl_reg, BIT(HW_CCF_AP_VOTER_BIT));
	if (ret)
		dev_err(priv->dev, "vdisp hwccf voter fail");

	ret = regmap_read_poll_timeout(priv->hwccf_regmap, HW_CCF_BACKUP1_DONE, val,
				       (val & BIT(HW_CCF_AP_VOTER_BIT)), VOTE_DELAY_US, 100000);
	if (ret)
		dev_err(priv->dev, "vdisp hwccf backup1-2 done timeout");

	ret = regmap_read_poll_timeout(priv->hwccf_regmap, hwccf_ctrl_status, val,
				       !(val & BIT(HW_CCF_AP_VOTER_BIT)), VOTE_DELAY_US, 100000);
	if (ret)
		dev_err(priv->dev, "vdisp wait ctrl status cleared timeout");

	priv->need_update = false;
}

#if IS_ENABLED(CONFIG_MTK_VCP_RPROC)
static int vdisp_vcp_notifier(struct notifier_block *nb, unsigned long vcp_event, void *unused)
{
	struct mtk_vdisp_ctrl *priv = container_of(nb, struct mtk_vdisp_ctrl, vcp_nb);

	mutex_lock(&priv->lock);
	switch (vcp_event) {
	case VCP_EVENT_SUSPEND:
	case VCP_EVENT_STOP:
		dev_dbg(priv->dev, "vcp suspend-%ld",vcp_event);
		break;
	case VCP_EVENT_READY:
	case VCP_EVENT_RESUME:
		priv->vcp_is_alive = true;
		if (priv->need_update)
			vdisp_hwccf_ctrl(priv, atomic_read(&priv->buck_on));
		dev_dbg(priv->dev, "vcp is alive-%ld", vcp_event);
		break;
	}
	mutex_unlock(&priv->lock);
	return NOTIFY_DONE;
}
#endif

static int vdisp_enable(struct regulator_dev *rdev)
{
	struct mtk_vdisp_ctrl *priv = rdev_get_drvdata(rdev);

	if (atomic_read(&priv->buck_on))
		return 0;

	if (!priv->vcp_is_alive) {
		mutex_lock(&priv->lock);
		priv->need_update = true;
		atomic_set(&priv->buck_on, 1);
		mutex_unlock(&priv->lock);
		return 0;
	}

	atomic_set(&priv->buck_on, 1);
	vdisp_hwccf_ctrl(priv, atomic_read(&priv->buck_on));
	return 0;
}

static int vdisp_disable(struct regulator_dev *rdev)
{
	struct mtk_vdisp_ctrl *priv = rdev_get_drvdata(rdev);

	if (!atomic_read(&priv->buck_on))
		return 0;

	atomic_set(&priv->buck_on, 0);
	vdisp_hwccf_ctrl(priv, atomic_read(&priv->buck_on));
	return 0;
}

int vdisp_is_enabled(struct regulator_dev *rdev)
{
	struct mtk_vdisp_ctrl *priv = rdev_get_drvdata(rdev);

	return atomic_read(&priv->buck_on);
}

static const struct regulator_ops vdisp_ops = {
	.is_enabled = vdisp_is_enabled,
	.enable = vdisp_enable,
	.disable = vdisp_disable,
};

static const struct regulator_desc vdisp_desc = {
	.name = "vdisp",
	.of_match = of_match_ptr("vdisp"),
	.ops = &vdisp_ops,
	.type = REGULATOR_VOLTAGE,
	.owner = THIS_MODULE,
};

static int vdisp_vcp_init_thread(void *data)
{
#if IS_ENABLED(CONFIG_MTK_VCP_RPROC)
	struct mtk_vdisp_ctrl *priv = data;
	int rty = 0, rty_max = 1000;
	struct device_node *vcp_node;
	struct platform_device *vcp_pdev;
	struct mtk_vcp_device *vcp_device;

	dev_err(priv->dev, "start request_module mtk-vcp\n");
	while (request_module("mtk-vcp") != 0) {
		if (++rty >= rty_max) {
			dev_err(priv->dev, "Failed to load mtk-vcp module\n");
			return -ENODEV;
		}
		ssleep(1);
	}
	dev_err(priv->dev, "mtk-vcp module loaded, retry count=%d\n", rty);

	vcp_node = of_parse_phandle(priv->dev->of_node, "mediatek,vcp", 0);
	if (!vcp_node) {
		dev_err(priv->dev, "can't get VCP node\n");
		return -ENODEV;
	}

	vcp_pdev = of_find_device_by_node(vcp_node);
	of_node_put(vcp_node);
	if (!vcp_pdev) {
		dev_err(priv->dev, "get VCP pdev failed\n");
		return -ENODEV;
	}

	vcp_device = platform_get_drvdata(vcp_pdev);
	while (!vcp_device) {
		dev_err(priv->dev, "get vcp device failed\n");
		return -ENODEV;
	}
	dev_err(priv->dev, "get vcp device success!\n");

	while (!vcp_device->data->vcp_is_ready(MMDVFS_MMUP_FEATURE_ID) ||
	       !vcp_device->data->vcp_is_ready(MMDVFS_VCP_FEATURE_ID))
		ssleep(1);

	dev_err(priv->dev, "vcp and mmup ready!\n");

	priv->vcp_nb.notifier_call = vdisp_vcp_notifier;
	vcp_device->data->vcp_register_notify(VDISP_FEATURE_ID, &priv->vcp_nb);

	dev_err(priv->dev, "vcp_register_notify for VDSIP!\n");
#endif

	return 0;
}

static int mtk_vdisp_ctrl_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;
	struct mtk_vdisp_ctrl *priv;
	struct regmap *regmap;
	int ret;
	struct task_struct *kthr_vcp;
	struct regulator_dev *regulator;
	struct regulator_config config = { };

	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->dev = dev;
	mutex_init(&priv->lock);

	config.dev = dev;
	config.driver_data = priv;

	regmap = syscon_regmap_lookup_by_phandle(np, "mm-hw-ccf-regmap");
	if (IS_ERR(regmap))
		return PTR_ERR(regmap);
	priv->hwccf_regmap = regmap;

	regulator = devm_regulator_register(dev, &vdisp_desc, &config);
	if (IS_ERR(regulator)) {
		ret = PTR_ERR(regulator);
		dev_err(dev, "Failed to register vdisp regulator: %d\n", ret);
		return ret;
	}

	kthr_vcp = kthread_run(vdisp_vcp_init_thread, priv, "vdisp-vcp");
	if (IS_ERR(kthr_vcp))
		dev_err(dev, "create kthread vdisp-vcp init_thread failed");

	return 0;
}

static int mtk_vdisp_ctrl_remove(struct platform_device *pdev)
{
	return 0;
}

static const struct of_device_id mtk_vdisp_ctrl_dt_match[] = {
	{.compatible = "mediatek,mt8196-vdisp-ctrl"},
	{},
};
MODULE_DEVICE_TABLE(of, mtk_vdisp_ctrl_dt_match);

struct platform_driver mtk_vdisp_ctrl_driver = {
	.probe = mtk_vdisp_ctrl_probe,
	.remove = mtk_vdisp_ctrl_remove,
	.driver = {
		.name = "mediatek-vdisp-ctrl",
		.owner = THIS_MODULE,
		.of_match_table = mtk_vdisp_ctrl_dt_match,
	},
};

module_platform_driver(mtk_vdisp_ctrl_driver);

MODULE_AUTHOR("Nancy Lin <nancy.lin@mediatek.com>");
MODULE_DESCRIPTION("MediaTek VDISP Driver");
MODULE_LICENSE("GPL");
