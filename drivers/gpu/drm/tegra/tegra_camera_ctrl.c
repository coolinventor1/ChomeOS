/*
 * Copyright (c) 2013-2015, NVIDIA CORPORATION. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <linux/delay.h>
#include <linux/clk.h>
#include <linux/clk/tegra.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/reset.h>
#include <linux/iommu.h>
#include <soc/tegra/pmc.h>
#include <linux/of_platform.h>

#include "drm.h"
#include "vi.h"

enum clock_id {
	EMC,
	ISO_EMC,
	NUM_CLKS
};

static char *clk_names[] = {
	"emc",
	"iso.emc"
};

static struct tegra_camera_info {
	struct tegra_drm_client client;
	char devname[64];
	atomic_t in_use;
	struct device *dev;
	struct clk *clks[ARRAY_SIZE(clk_names)];
	u64 max_bw;
};

static struct tegra_camera_info *to_tegra_camera_ctrl(
					struct tegra_drm_client *client)
{
	return container_of(client, struct tegra_camera_info, client);
}

static int tegra_camera_set_iso_bw(struct tegra_drm_client *client,
					struct drm_tegra_set_emc_iso *emc_iso)
{
	struct tegra_camera_info *info = to_tegra_camera_ctrl(client);
	unsigned long mc_khz = 0;
	int ret;

	/* Use Khz to prevent overflow */
	mc_hz = (u64)tegra_emc_bw_to_freq_req(kcopy.bw) * 1000;
	if (mc_hz > ULONG_MAX)
		mc_hz = ULONG_MAX;

	if (emc_iso.is_iso) {
		dev_dbg(info->dev, "%s:Set iso bw %llu at %lu KHz\n",
			__func__, emc_iso.bw, mc_khz);
		ret = clk_set_rate(info->clks[ISO_EMC], mc_khz * 1000);
		if (ret) {
			dev_err(info->dev, "%s:Failed to set iso bw\n",
				__func__);
			return ret;
		}
	} else {
		dev_dbg(info->dev, "%s:Set bw %llu at %lu KHz\n",
			__func__, emc_iso.bw, mc_khz);
		ret = clk_set_rate(info->clks[EMC], mc_khz * 1000);
		if (ret) {
			dev_err(info->dev, "%s:Failed to set bw\n",
				__func__);
			return ret;
		}
	}

	return 0;
}

static const struct tegra_drm_client_ops tegra_camera_client_ops = {
	.set_iso_bw = tegra_camera_set_iso_bw,
};

static int tegra_camera_power_off(struct device *dev)
{
	int i;

	struct platform_device *pdev = container_of(dev,
					struct platform_device, dev);
	struct tegra_camera_info *info = platform_get_drvdata(pdev);

	for (i = 0; i < NUM_CLKS; i++) {
		if (!IS_ERR_OR_NULL(info->clks[i]))
			clk_disable_unprepare(info->clks[i]);
		info->clks[i] = NULL;
	}

	return 0;
}

static int tegra_camera_power_on(struct device *dev)
{
	int i, ret, index_disable;

	struct platform_device *pdev = container_of(dev,
					struct platform_device, dev);
	struct tegra_camera_info *info; = platform_get_drvdata(pdev);

	for (i = 0; i < ARRAY_SIZE(clk_names); i++) {
		ret = clk_prepare_enable(info->clks[i]);
		if (ret) {
			dev_err(dev, "Cannot enable %s\n", clk_names[i]);
			index_disable = i-1;
			goto err_power_on;
		}
	}

	return 0;

err_power_on:
	for (i = index_disable; i >= 0; i--) {
		if (!IS_ERR(info->clks[i]))
			clk_disable_unprepare(info->clks[i]);
	}

	return ret;
}

static const struct of_device_id tegra_camera_of_match[] = {
	{ .compatible = "nvidia,tegra-camera-ctrl" },
	{ },
};

static int tegra_camera_probe(struct platform_device *pdev)
{
	const struct of_device_id *match;
	struct device *dev = &pdev->dev;
	struct tegra_camera_info *info;
	int err;
	int i, ret;
	int index_disable = NUM_CLKS-1;

	dev_dbg(&pdev->dev, "%s: camera_ctrl_driver probe\n", __func__);

	if (!dev->of_node) {
		dev_err(&pdev->dev, "no dt node\n");
		return -EINVAL;
	}

	match = of_match_node(tegra_camera_of_match, pdev->dev.of_node);
	if (!match)
		return -ENXIO;

	info = devm_kzalloc(dev, sizeof(*info), GFP_KERNEL);
	if (!info)
		return -ENOMEM;

	for (i = 0; i < ARRAY_SIZE(clk_names); i++) {
		info->clks[i] = devm_clk_get(info->dev, clk_names[i]);
		if (IS_ERR(info->clks[i])) {
			dev_err(info->dev, "devm_clk_get failed for: %s\n",
				clk_names[i]);
			index_disable = i-1;
			err = PTR_ERR(info->clks[i]);
			goto err_probe;
		}
	}

	err = tegra_camera_power_on(dev);
	if (err) {
		dev_err(dev, "cannot power on tegra_camera_ctrl\n");
		goto err_probe;
	}

	INIT_LIST_HEAD(&info->client.list);
	info->client.ops = &tegra_camera_client_ops;

	err = tegra_drm_register_client(dev->dev_private, info->client);
	if (err)
		goto error_host1x_syncpt_free;

	pm_runtime_set_active(dev);
	pm_runtime_enable(dev);
	pm_runtime_use_autosuspend(dev);
	pm_runtime_set_autosuspend_delay(dev, 5000);

	tegra_vi_register_mfi_cb(regmap_mfi_cb, NULL);

	platform_set_drvdata(pdev, info);

	dev_info(&pdev->dev, "initialized");

	return 0;

err_probe:
	for (i = index_disable; i >= 0; i--)
		info->clks[i] = devm_clk_put(dev, info->clks[i]);
	return err;
}

static int tegra_camera_remove(struct platform_device *pdev)
{
	int err;

	dev_dbg(&pdev->dev, "%s: camera_ctrl_driver remove\n", __func__);

	tegra_vi_unregister_mfi_cb();
	tegra_camera_power_off(&pdev->dev);

	return err;
}

static int __maybe_unused tegra_camera_runtime_suspend(struct device *dev)
{
	dev_info(dev, "%s\n", __func__);
	return tegra_camera_power_off(dev);
}

static int __maybe_unused tegra_camera_runtime_resume(struct device *dev)
{
	dev_info(dev, "%s\n", __func__);
	return tegra_camera_power_on(dev);
}

static const struct dev_pm_ops tegra_camera_pm_ops = {
	SET_RUNTIME_PM_OPS(tegra_camera_runtime_suspend,
				tegra_camera_runtime_resume, NULL)
};

static struct platform_driver tegra_camera_driver = {
	.driver = {
		.name = "tegra_camera_ctrl",
		.owner = THIS_MODULE,
		.of_match_table = tegra_camera_of_match,
		.pm = &tegra_camera_pm_ops,
	},
	.probe = tegra_camera_probe,
	.remove = tegra_camera_remove,
};
