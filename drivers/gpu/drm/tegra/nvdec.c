/*
 * Copyright (c) 2015, NVIDIA CORPORATION.  All rights reserved.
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

#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_platform.h>
#include <linux/clk.h>
#include <linux/host1x.h>
#include <linux/module.h>
#include <linux/firmware.h>
#include <linux/platform_device.h>
#include <linux/reset.h>
#include <soc/tegra/pmc.h>
#include <linux/iommu.h>
#include <linux/ioctl.h>
#include <linux/types.h>
#include <linux/delay.h>

#include "drm.h"
#include "falcon.h"
#include "hw_falcon.h"

#define NVHOST_NVDEC_IOCTL_MAGIC 'N'
#define NVHOST_NVDEC_IOCTL_POWERON _IOW(NVHOST_NVDEC_IOCTL_MAGIC, 1, uint)
#define NVHOST_NVDEC_IOCTL_POWEROFF _IOW(NVHOST_NVDEC_IOCTL_MAGIC, 2, uint)

struct nvdec_config {
	char *ucode_name;
	u32 class_id;
	int powergate_id;
	const char *ctrl_node_name;
};

struct nvdec {
	struct falcon falcon;

	struct tegra_drm_client client;

	struct host1x_channel *channel;
	struct device *dev;
	struct device *ctrl;
	struct clk *clk;
	struct reset_control *rst;

	struct iommu_domain *domain;

	struct cdev cdev;
	dev_t devno;
	struct class *class;

	/* Platform configuration */
	struct nvdec_config *config;
};

static inline struct nvdec *to_nvdec(struct tegra_drm_client *client)
{
	return container_of(client, struct nvdec, client);
}

static int nvdec_power_off(struct device *dev)
{
	struct nvdec *nvdec = dev_get_drvdata(dev);
	int err;

	err = falcon_power_off(&nvdec->falcon);
	if (err)
		return err;

	clk_disable_unprepare(nvdec->clk);
	tegra_powergate_power_off(nvdec->config->powergate_id);

	return 0;
}

static int nvdec_power_on(struct device *dev)
{
	struct nvdec *nvdec = dev_get_drvdata(dev);
	int err;

	err = falcon_power_on(&nvdec->falcon);
	if (err)
		return err;

	return tegra_powergate_sequence_power_up(nvdec->config->powergate_id,
						 nvdec->clk, nvdec->rst);
}

static void nvdec_reset(struct device *dev)
{
	struct nvdec *nvdec = dev_get_drvdata(dev);

	nvdec_power_off(dev);
	nvdec_power_on(dev);
	falcon_boot(&nvdec->falcon, nvdec->config->ucode_name);
}

static int nvdec_open(struct inode *inode, struct file *file)
{
	struct nvdec *nvdec = container_of(inode->i_cdev, struct nvdec, cdev);

	file->private_data = nvdec;

	return 0;
}

static long nvdec_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct nvdec *nvdec = file->private_data;

	if (_IOC_TYPE(cmd) != NVHOST_NVDEC_IOCTL_MAGIC)
		return -EFAULT;

	switch (cmd) {
	case NVHOST_NVDEC_IOCTL_POWERON:
		nvdec_power_on(nvdec->dev);
		break;
	case NVHOST_NVDEC_IOCTL_POWEROFF:
		nvdec_power_off(nvdec->dev);
		break;
	default:
		dev_err(nvdec->dev,
			"%s: Unknown nvdec ioctl.\n", __func__);
		return -EINVAL;
	}

	return 0;
}

static int nvdec_release(struct inode *inode, struct file *file)
{
	return 0;
}

const struct file_operations tegra_nvdec_ctrl_ops = {
	.owner = THIS_MODULE,
	.open = nvdec_open,
	.unlocked_ioctl = nvdec_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = nvdec_ioctl,
#endif
	.release = nvdec_release,
};

static int nvdec_init(struct host1x_client *client)
{
	struct tegra_drm_client *drm = host1x_to_drm_client(client);
	struct drm_device *dev = dev_get_drvdata(client->parent);
	struct tegra_drm *tegra = dev->dev_private;
	struct nvdec *nvdec = to_nvdec(drm);
	int err;

	if (tegra->domain) {
		err = iommu_attach_device(tegra->domain, client->dev);
		if (err < 0) {
			dev_err(client->dev, "failed to attach to domain: %d\n",
				err);
			return err;
		}

		nvdec->domain = tegra->domain;
	}

	nvdec->channel = host1x_channel_request(client->dev);
	if (!nvdec->channel)
		return -ENOMEM;

	client->syncpts[0] = host1x_syncpt_request(client->dev, 0);
	if (!client->syncpts[0]) {
		host1x_channel_free(nvdec->channel);
		return -ENOMEM;
	}

	tegra_drm_register_client(dev->dev_private, drm);

	cdev_init(&nvdec->cdev, &tegra_nvdec_ctrl_ops);
	nvdec->cdev.owner = THIS_MODULE;

	nvdec->class = class_create(THIS_MODULE, nvdec->config->ctrl_node_name);
	if (IS_ERR(nvdec->class)) {
		err = PTR_ERR(nvdec->class);
		return err;
	}

	err = alloc_chrdev_region(&nvdec->devno, 0, 1,
				nvdec->config->ctrl_node_name);
	if (err < 0)
		return err;

	err = cdev_add(&nvdec->cdev, nvdec->devno, 1);
	if (err < 0)
		return err;

	nvdec->ctrl = device_create(nvdec->class, NULL, nvdec->devno, NULL,
				    nvdec->config->ctrl_node_name);
	if (IS_ERR(nvdec->ctrl)) {
		err = PTR_ERR(nvdec->ctrl);
		return err;
	}

	return 0;
}

static int nvdec_exit(struct host1x_client *client)
{
	struct tegra_drm_client *drm = host1x_to_drm_client(client);
	struct drm_device *dev = dev_get_drvdata(client->parent);
	struct nvdec *nvdec = to_nvdec(drm);
	int err;

	err = tegra_drm_unregister_client(dev->dev_private, drm);
	if (err < 0)
		return err;

	host1x_syncpt_free(client->syncpts[0]);
	host1x_channel_free(nvdec->channel);

	if (nvdec->domain) {
		iommu_detach_device(nvdec->domain, nvdec->dev);
		nvdec->domain = NULL;
	}

	return 0;
}

static const struct host1x_client_ops nvdec_client_ops = {
	.init = nvdec_init,
	.exit = nvdec_exit,
};

static int nvdec_open_channel(struct tegra_drm_client *client,
			      struct tegra_drm_context *context)
{
	struct nvdec *nvdec = to_nvdec(client);
	int err;

	err = falcon_boot(&nvdec->falcon, nvdec->config->ucode_name);
	if (err)
		return err;

	context->channel = host1x_channel_get(nvdec->channel);
	if (!context->channel)
		return -ENOMEM;

	return 0;
}

static void nvdec_close_channel(struct tegra_drm_context *context)
{
	host1x_channel_put(context->channel);
}

static int nvdec_is_addr_reg(struct device *dev, u32 class, u32 offset)
{
	/* Falcon communicates addresses and commands through the same
	 * method/data registers */

	return 0;
}

static int nvdec_read_module_regs(struct device *dev, u32 offset, int count,
				  u32 *values)
{
	struct nvdec *nvdec = dev_get_drvdata(dev);

	return falcon_read_module_regs(&nvdec->falcon, offset, count, values);
}

static int nvdec_write_module_regs(struct device *dev, u32 offset, int count,
				   const u32 *values)
{
	struct nvdec *nvdec = dev_get_drvdata(dev);

	return falcon_write_module_regs(&nvdec->falcon, offset, count, values);
}

static const struct tegra_drm_client_ops nvdec_ops = {
	.open_channel = nvdec_open_channel,
	.close_channel = nvdec_close_channel,
	.is_addr_reg = nvdec_is_addr_reg,
	.reset = nvdec_reset,
	.submit = tegra_drm_submit,
	.read_regs = nvdec_read_module_regs,
	.write_regs = nvdec_write_module_regs,
};

static void *nvdec_falcon_alloc(struct falcon *falcon, size_t size,
				dma_addr_t *paddr)
{
	struct nvdec *nvdec = (struct nvdec *)falcon;
	struct tegra_drm_client *drm = &nvdec->client;
	struct drm_device *dev = dev_get_drvdata(drm->base.parent);
	struct tegra_bo *bo;

	bo = tegra_bo_create(dev, size, 0);
	bo->vaddr = vmap(bo->pages, bo->num_pages, VM_MAP,
			 pgprot_writecombine(PAGE_KERNEL));
	if (!bo->vaddr) {
		dev_err(nvdec->dev, "dma memory allocation failed");
		return NULL;
	}

	*paddr = bo->paddr;

	return bo->vaddr;
}

static void nvdec_falcon_free(struct falcon *falcon, size_t size,
			      dma_addr_t paddr, void *vaddr)
{
	struct nvdec *nvdec = (struct nvdec *)falcon;
	DEFINE_DMA_ATTRS(attrs);

	dma_free_attrs(nvdec->dev, size, vaddr, paddr, &attrs);
}

static const struct falcon_ops nvdec_falcon_ops = {
	.alloc = nvdec_falcon_alloc,
	.free = nvdec_falcon_free,
};

static const struct nvdec_config nvdec_t210_config = {
	.ucode_name = "nvhost_nvdec020_ns.fw",
	.class_id = HOST1X_CLASS_NVDEC,
	.powergate_id = TEGRA_POWERGATE_NVDEC,
	.ctrl_node_name = "nvhost-nvdec"
};

static struct of_device_id nvdec_match[] = {
	{ .compatible = "nvidia,tegra210-nvdec",
		.data = &nvdec_t210_config },
	{ },
};

static int nvdec_probe(struct platform_device *pdev)
{
	struct nvdec_config *nvdec_config = NULL;
	struct device *dev = &pdev->dev;
	struct host1x_syncpt **syncpts;
	struct resource *regs;
	struct nvdec *nvdec;
	int err;

	if (dev->of_node) {
		const struct of_device_id *match;

		match = of_match_device(nvdec_match, dev);
		if (match)
			nvdec_config = (struct nvdec_config *)match->data;
		else
			return -ENXIO;
	}

	nvdec = devm_kzalloc(dev, sizeof(*nvdec), GFP_KERNEL);
	if (!nvdec)
		return -ENOMEM;

	syncpts = devm_kzalloc(dev, sizeof(*syncpts), GFP_KERNEL);
	if (!syncpts)
		return -ENOMEM;

	regs = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	nvdec->falcon.regs = devm_ioremap_resource(&pdev->dev, regs);
	if (IS_ERR(nvdec->falcon.regs))
		return PTR_ERR(nvdec->falcon.regs);

	nvdec->clk = devm_clk_get(dev, NULL);
	if (IS_ERR(nvdec->clk)) {
		dev_err(dev, "cannot get clock\n");
		return PTR_ERR(nvdec->clk);
	}
	nvdec->rst = devm_reset_control_get(&pdev->dev, "nvdec");
	if (IS_ERR(nvdec->rst)) {
		dev_err(dev, "cannot get reset\n");
		return PTR_ERR(nvdec->rst);
	}

	platform_set_drvdata(pdev, nvdec);

	nvdec->falcon.dev = dev;
	nvdec->falcon.ops = nvdec_falcon_ops;

	INIT_LIST_HEAD(&nvdec->client.base.list);
	nvdec->client.base.ops = &nvdec_client_ops;
	nvdec->client.base.dev = dev;
	nvdec->client.base.class = nvdec_config->class_id;
	nvdec->client.base.syncpts = syncpts;
	nvdec->client.base.num_syncpts = 1;
	nvdec->dev = dev;
	nvdec->config = nvdec_config;

	INIT_LIST_HEAD(&nvdec->client.list);
	nvdec->client.ops = &nvdec_ops;

	err = falcon_init(&nvdec->falcon);
	if (err) {
		dev_err(dev, "failed initializing falcon helper\n");
		return err;
	}

	err = nvdec_power_on(&pdev->dev);
	if (err) {
		dev_err(dev, "cannot turn on the device\n");
		return err;
	}

	err = host1x_client_register(&nvdec->client.base);
	if (err < 0) {
		dev_err(dev, "failed to register host1x client: %d\n", err);
			nvdec_power_off(&pdev->dev);
		platform_set_drvdata(pdev, NULL);
		return err;
	}

	dev_info(&pdev->dev, "initialized");

	return 0;
}

static int nvdec_remove(struct platform_device *pdev)
{
	struct nvdec *nvdec = platform_get_drvdata(pdev);
	int err;

	err = host1x_client_unregister(&nvdec->client.base);
	if (err < 0) {
		dev_err(&pdev->dev, "failed to unregister host1x client: %d\n",
			err);
		return err;
	}

	nvdec_power_off(&pdev->dev);

	falcon_exit(&nvdec->falcon);

	return 0;
}

struct platform_driver tegra_nvdec_driver = {
	.driver = {
		.owner = THIS_MODULE,
		.name = "tegra-nvdec",
		.of_match_table = nvdec_match,
	},
	.probe = nvdec_probe,
	.remove = nvdec_remove,
};
