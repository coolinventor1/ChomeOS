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
#include <linux/host1x.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/reset.h>
#include <linux/iommu.h>
#include <linux/regulator/consumer.h>
#include <linux/resource.h>
#include <soc/tegra/pmc.h>
#include <linux/debugfs.h>

#include "vi.h"
#include "vi-irq.h"

#define VI_NUM_SYNCPTS	6
#define TEGRA_VI_NAME	"tegra_vi"

static void (*mfi_callback)(void *);
static void *mfi_callback_arg;
static DEFINE_MUTEX(vi_isr_lock);

struct vi *to_vi(struct tegra_drm_client *client)
{
	return container_of(client, struct vi, client);
}

u32 vi_readl(struct vi *vi, u32 r)
{
	return readl(vi->regs + r);
}

void vi_writel(struct vi *vi, u32 v, u32 r)
{
	writel(v, vi->regs + r);
}

int tegra_vi_register_mfi_cb(callback cb, void *cb_arg)
{
	if (mfi_callback || mfi_callback_arg) {
		pr_err("cb already registered\n");
		return -1;
	}

	mutex_lock(&vi_isr_lock);
	mfi_callback = cb;
	mfi_callback_arg = cb_arg;
	mutex_unlock(&vi_isr_lock);

	return 0;
}
EXPORT_SYMBOL(tegra_vi_register_mfi_cb);

int tegra_vi_unregister_mfi_cb(void)
{
	mutex_lock(&vi_isr_lock);
	mfi_callback = NULL;
	mfi_callback_arg = NULL;
	mutex_unlock(&vi_isr_lock);

	return 0;
}
EXPORT_SYMBOL(tegra_vi_unregister_mfi_cb);

static void vi_mfi_worker(struct work_struct *vi_work)
{
	if (mfi_callback == NULL) {
		pr_err("NULL MFI callback\n");
		return;
	}
	mutex_lock(&vi_isr_lock);
	mfi_callback(mfi_callback_arg);
	mutex_unlock(&vi_isr_lock);
}

static int vi_out_show(struct seq_file *s, void *unused)
{
	struct vi *vi = s->private;

	seq_printf(s, "vi overflow: %u\n",
		atomic_read(&(vi->vi_out.overflow)));

	return 0;
}

static int vi_out_open(struct inode *inode, struct file *file)
{
	return single_open(file, vi_out_show, inode->i_private);
}

static const struct file_operations vi_out_fops = {
	.open		= vi_out_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.release	= single_release,
};

static void vi_remove_debugfs(struct vi *vi)
{
	debugfs_remove_recursive(vi->debugdir);
	vi->debugdir = NULL;
}

static void vi_create_debugfs(struct vi *vi)
{
	struct dentry *ret;
	char tegra_vi_name[20];
	char debugfs_file_name[20];

	snprintf(tegra_vi_name, sizeof(tegra_vi_name), "%s", TEGRA_VI_NAME);

	vi->debugdir = debugfs_create_dir(tegra_vi_name, NULL);
	if (!vi->debugdir) {
		dev_err(vi->dev,
			"%s: failed to create %s directory",
			__func__, tegra_vi_name);
		goto create_debugfs_fail;
	}

	snprintf(debugfs_file_name, sizeof(debugfs_file_name), "%s", "vi_out");

	ret = debugfs_create_file(debugfs_file_name, S_IRUGO,
			vi->debugdir, vi, &vi_out_fops);
	if (!ret) {
		dev_err(vi->dev,
		"%s: failed to create %s", __func__, debugfs_file_name);
		goto create_debugfs_fail;
	}

	return;

create_debugfs_fail:
	dev_err(vi->dev, "%s: could not create debugfs", __func__);
	vi_remove_debugfs(vi);
}

static int vi_slcg_handler(struct notifier_block *nb,
	unsigned long unused0, void *unused1)
{
	struct vi *vi = container_of(nb, struct vi, slcg_notifier);
	int ret;

	tegra210_csi_source_from_plld();
	ret = clk_prepare_enable(vi->plld_clk);
	if (ret) {
		tegra210_csi_source_from_brick();
		dev_err(vi->dev, "can't enable pll_d");
		return ret;
	}

	udelay(1);

	clk_disable_unprepare(vi->plld_clk);
	tegra210_csi_source_from_brick();

	return NOTIFY_OK;
}

static int vi_power_off(struct device *dev)
{
	struct vi *vi = dev_get_drvdata(dev);
	int err;

	err = vi_disable_irq(vi);
	if (err) {
		dev_err(dev, "%s: vi_disable_irq failed\n", __func__);
		return err;
	}

	err = reset_control_assert(vi->rst);
	if (err) {
		dev_err(dev, "%s: reset_control_assert failed\n", __func__);
		goto err_rst;
	}

	err = regulator_disable(vi->reg);
	if (err) {
		dev_err(dev, "disable csi regulator failed");
		goto err_reg;
	}

	clk_disable_unprepare(vi->clk);

	err = tegra_pmc_powergate(vi->config->powergate_id);
	if (err) {
		dev_err(dev, "tegra_pmc_powergate failed");
		goto err_powergate;
	}

	return 0;

err_powergate:
	clk_prepare_enable(vi->clk);
	err = regulator_enable(vi->reg);
	if (err)
		return err;
err_reg:
	reset_control_deassert(vi->rst);
err_rst:
	vi_enable_irq(vi);
	return err;
}

static int vi_power_on(struct device *dev)
{
	struct vi *vi = dev_get_drvdata(dev);
	int err;

	err = tegra_pmc_unpowergate(vi->config->powergate_id);
	if (err) {
		dev_err(dev, "%s: tegra_pmc_unpowergate failed\n", __func__);
		return err;
	}

	err = clk_prepare_enable(vi->clk);
	if (err) {
		dev_err(dev, "%s: clk_prepare_enable failed\n", __func__);
		goto err_clk_en;
	}

	err = regulator_enable(vi->reg);
	if (err) {
		dev_err(dev, "enable csi regulator failed.\n");
		goto err_reg_en;
	}

	vi_writel(vi, T12_CG_2ND_LEVEL_EN, T12_VI_CFG_CG_CTRL);

	err = vi_enable_irq(vi);
	if (err) {
		dev_err(dev, "%s: vi_enable_irq failed\n", __func__);
		goto err_irq;
	}

	return 0;

err_irq:
	regulator_disable(vi->reg);
err_reg_en:
	clk_disable_unprepare(vi->clk);
err_clk_en:
	tegra_pmc_powergate(TEGRA_POWERGATE_VENC);
	return err;
}

static void vi_reset(struct device *dev)
{
	struct vi *vi = dev_get_drvdata(dev);

	vi_power_off(dev);
	vi_power_on(dev);

	/* Reset sensor A */
	vi_writel(vi, 0x00000000, T12_VI_CSI_0_CSI_IMAGE_DT);

	vi_writel(vi, T12_CSI_CSICIL_SW_SENSOR_A_RESET_SENSOR_A_RESET,
		  T12_CSI_CSICIL_SW_SENSOR_A_RESET);

	vi_writel(vi, T12_CSI_CSI_SW_SENSOR_A_RESET_SENSOR_A_RESET,
		  T12_CSI_CSI_SW_SENSOR_A_RESET);

	vi_writel(vi, T12_VI_CSI_0_SW_RESET_SHADOW_RESET |
		      T12_VI_CSI_0_SW_RESET_SENSORCTL_RESET |
		      T12_VI_CSI_0_SW_RESET_PF_RESET |
		      T12_VI_CSI_0_SW_RESET_MCINTF_RESET |
		      T12_VI_CSI_0_SW_RESET_ISPINTF_RESET,
		  T12_VI_CSI_0_SW_RESET);

	/* Reset sensor B */
	vi_writel(vi, 0x00000000, T12_VI_CSI_1_CSI_IMAGE_DT);
	vi_writel(vi, T12_CSI_CSICIL_SW_SENSOR_B_RESET_SENSOR_B_RESET,
		  T12_CSI_CSICIL_SW_SENSOR_B_RESET);

	vi_writel(vi, T12_CSI_CSI_SW_SENSOR_B_RESET_SENSOR_B_RESET,
		  T12_CSI_CSI_SW_SENSOR_B_RESET);

	vi_writel(vi, T12_VI_CSI_1_SW_RESET_SHADOW_RESET |
		      T12_VI_CSI_1_SW_RESET_SENSORCTL_RESET |
		      T12_VI_CSI_1_SW_RESET_PF_RESET |
		      T12_VI_CSI_1_SW_RESET_MCINTF_RESET |
		      T12_VI_CSI_1_SW_RESET_ISPINTF_RESET,
		  T12_VI_CSI_1_SW_RESET);

	udelay(10);

	vi_writel(vi, 0x00000000, T12_CSI_CSI_SW_SENSOR_A_RESET);
	vi_writel(vi, 0x00000000, T12_CSI_CSICIL_SW_SENSOR_A_RESET);
	vi_writel(vi, 0x00000000, T12_CSI_CSI_SW_SENSOR_B_RESET);
	vi_writel(vi, 0x00000000, T12_CSI_CSICIL_SW_SENSOR_B_RESET);
	vi_writel(vi, 0x00000000, T12_VI_CSI_0_SW_RESET);
	vi_writel(vi, 0x00000000, T12_VI_CSI_1_SW_RESET);
}

static int vi_init(struct host1x_client *client)
{
	struct tegra_drm_client *drm = host1x_to_drm_client(client);
	struct drm_device *dev = dev_get_drvdata(client->parent);
	struct tegra_drm *tegra = dev->dev_private;
	unsigned long flags = HOST1X_SYNCPT_HAS_BASE;
	struct vi *vi = to_vi(drm);
	unsigned int i;
	int err;

	if (tegra->domain) {
		err = iommu_attach_device(tegra->domain, client->dev);
		if (err < 0) {
			dev_err(client->dev, "failed to attach to domain: %d\n",
				err);
			return err;
		}

		vi->domain = tegra->domain;
	}

	vi->channel = host1x_channel_request(client);
	if (!vi->channel) {
		err = -ENOMEM;
		goto error_iommu_detach_device;
	}

	for (i = 0; i < VI_NUM_SYNCPTS; i++) {
		client->syncpts[i] = host1x_syncpt_request(client->dev, flags);
		if (!client->syncpts[i]) {
			err = -ENOMEM;
			goto error_host1x_syncpt_free;
		}
	}

	err = tegra_drm_register_client(dev->dev_private, drm);
	if (err)
		goto error_host1x_syncpt_free;

	return 0;

error_host1x_syncpt_free:
	for (i = 0; i < VI_NUM_SYNCPTS; i++)
		if (client->syncpts[i]) {
			host1x_syncpt_free(client->syncpts[i]);
			client->syncpts[i] = NULL;
		}
	host1x_channel_free(vi->channel);
error_iommu_detach_device:
	if (vi->domain) {
		iommu_detach_device(vi->domain, vi->dev);
		vi->domain = NULL;
	}
	return err;
}

static int vi_exit(struct host1x_client *client)
{
	struct tegra_drm_client *drm = host1x_to_drm_client(client);
	struct drm_device *dev = dev_get_drvdata(client->parent);
	struct vi *vi = to_vi(drm);
	unsigned int i;
	int err;

	err = tegra_drm_unregister_client(dev->dev_private, drm);

	for (i = 0; i < VI_NUM_SYNCPTS; i++)
		if (client->syncpts[i]) {
			host1x_syncpt_free(client->syncpts[i]);
			client->syncpts[i] = NULL;
		}

	host1x_channel_free(vi->channel);

	if (vi->domain) {
		iommu_detach_device(vi->domain, vi->dev);
		vi->domain = NULL;
	}

	return 0;
}

static const struct host1x_client_ops vi_client_ops = {
	.init = vi_init,
	.exit = vi_exit,
};

static int vi_open_channel(struct tegra_drm_client *client,
			   struct tegra_drm_context *context)
{
	struct vi *vi = to_vi(client);

	context->channel = host1x_channel_get(vi->channel, &context->user);
	if (!context->channel)
		return -ENOMEM;

	return 0;
}

static void vi_close_channel(struct tegra_drm_context *context)
{
	if (!context->channel)
		return;

	host1x_channel_put(context->channel, &context->user);
	context->channel = NULL;
}

static int vi_is_addr_reg(struct device *dev, u32 class, u32 offset)
{
	return 0;
}

static const struct tegra_drm_client_ops vi_ops = {
	.open_channel = vi_open_channel,
	.close_channel = vi_close_channel,
	.is_addr_reg = vi_is_addr_reg,
	.submit = tegra_drm_submit,
	.reset = vi_reset,
};

static const struct vi_config vi_t210_config = {
	.class_id = HOST1X_CLASS_VI,
	.powergate_id = TEGRA_POWERGATE_VENC,
};

static const struct of_device_id vi_match[] = {
	{ .compatible = "nvidia,tegra210-vi", .data = &vi_t210_config },
	{ },
};

static int vi_probe(struct platform_device *pdev)
{
	const struct of_device_id *match;
	struct vi_config *vi_config;
	struct device *dev = &pdev->dev;
	struct host1x_syncpt **syncpts;
	struct resource *regs;
	struct vi *vi;
	int err;

	if (!dev->of_node) {
		dev_err(&pdev->dev, "no dt node\n");
		return -EINVAL;
	}

	match = of_match_node(vi_match, pdev->dev.of_node);
	if (match)
		vi_config = (struct vi_config *)match->data;
	else
		return -ENXIO;

	vi = devm_kzalloc(dev, sizeof(*vi), GFP_KERNEL);
	if (!vi)
		return -ENOMEM;

	syncpts = devm_kzalloc(dev, VI_NUM_SYNCPTS * sizeof(*syncpts),
			       GFP_KERNEL);
	if (!syncpts)
		return -ENOMEM;

	regs = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	vi->regs = devm_ioremap_resource(&pdev->dev, regs);
	if (IS_ERR(vi->regs))
		return PTR_ERR(vi->regs);

	vi->rst = devm_reset_control_get(&pdev->dev, "vi");
	if (IS_ERR(vi->rst)) {
		dev_err(&pdev->dev, "cannot get reset\n");
		return PTR_ERR(vi->rst);
	}

	vi->clk = devm_clk_get(dev, "vi");
	if (IS_ERR(vi->clk))
		return PTR_ERR(vi->clk);

	vi->plld_clk = devm_clk_get(dev, "pll_d");
	if (IS_ERR(vi->plld_clk))
		return PTR_ERR(vi->plld_clk);

	vi->reg = devm_regulator_get(dev, "avdd-dsi-csi");
	if (IS_ERR(vi->reg)) {
		err = PTR_ERR(vi->reg);
		return err;
	}

	vi->ndev = pdev;

	INIT_LIST_HEAD(&vi->client.base.list);
	vi->client.base.ops = &vi_client_ops;
	vi->client.base.dev = dev;
	vi->client.base.class = vi_config->class_id;
	vi->client.base.syncpts = syncpts;
	vi->client.base.num_syncpts = VI_NUM_SYNCPTS;
	vi->dev = dev;
	vi->config = vi_config;

	INIT_LIST_HEAD(&vi->client.list);
	vi->client.ops = &vi_ops;

	vi->slcg_notifier.notifier_call = vi_slcg_handler;
	tegra_slcg_register_notifier(vi->config->powergate_id,
		&vi->slcg_notifier);

	/* create workqueue for mfi callback */
	vi->vi_workqueue = alloc_workqueue("vi_workqueue",
					WQ_HIGHPRI | WQ_UNBOUND, 1);
	if (!vi->vi_workqueue) {
		dev_err(dev, "Failed to allocated vi_workqueue");
		err = PTR_ERR(vi->vi_workqueue);
		return err;
	}

	/* Init mfi callback work */
	INIT_WORK(&vi->mfi_cb_work, vi_mfi_worker);

	/* Init VI OF stats_work */
	INIT_WORK(&vi->stats_work, vi_stats_worker);

	/* Init VI IRQs */
	err = vi_intr_init(vi);
	if (err)
		goto error_irq_init;

	vi_create_debugfs(vi);

	platform_set_drvdata(pdev, vi);

	err = host1x_client_register(&vi->client.base);
	if (err < 0) {
		dev_err(dev, "failed to register host1x client: %d\n", err);
		goto error_slcg;
	}

	err = vi_power_on(&pdev->dev);
	if (err) {
		dev_err(dev, "cannot power on device\n");
		goto error_client_unregister;
	}

	pm_runtime_set_active(dev);
	pm_runtime_enable(dev);
	pm_runtime_use_autosuspend(dev);
	pm_runtime_set_autosuspend_delay(dev, 5000);

	dev_info(&pdev->dev, "initialized");

	return 0;

error_client_unregister:
	host1x_client_unregister(&vi->client.base);
error_slcg:
	tegra_slcg_unregister_notifier(vi->config->powergate_id,
				&vi->slcg_notifier);
error_irq_init:
	flush_workqueue(vi->vi_workqueue);
	destroy_workqueue(vi->vi_workqueue);
	return err;
}

static int vi_remove(struct platform_device *pdev)
{
	struct vi *vi = platform_get_drvdata(pdev);
	int err;

	vi_power_off(&pdev->dev);

	vi_remove_debugfs(vi);

	err = host1x_client_unregister(&vi->client.base);
	if (err < 0)
		dev_err(&pdev->dev, "failed to unregister host1x client: %d\n",
			err);

	tegra_slcg_unregister_notifier(vi->config->powergate_id,
		&vi->slcg_notifier);

	vi_intr_free(vi);

	flush_workqueue(vi->vi_workqueue);
	destroy_workqueue(vi->vi_workqueue);

	return err;
}

static int __maybe_unused vi_runtime_suspend(struct device *dev)
{
	dev_info(dev, "%s\n", __func__);
	return vi_power_off(dev);
}

static int __maybe_unused vi_runtime_resume(struct device *dev)
{
	dev_info(dev, "%s\n", __func__);
	return vi_power_on(dev);
}

static const struct dev_pm_ops vi_pm_ops = {
	SET_RUNTIME_PM_OPS(vi_runtime_suspend, vi_runtime_resume, NULL)
};

struct platform_driver tegra_vi_driver = {
	.driver = {
		.name = "tegra-vi",
		.of_match_table = vi_match,
		.pm = &vi_pm_ops,
	},
	.probe = vi_probe,
	.remove = vi_remove,
};
