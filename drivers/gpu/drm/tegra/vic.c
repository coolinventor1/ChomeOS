/*
 * Copyright (c) 2014-2015, NVIDIA Corporation.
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

#include "drm.h"
#include "gem.h"
#include "falcon.h"
#include "hw_falcon.h"

#define NVA0B6_VIDEO_COMPOSITOR_SET_APPLICATION_ID	0x00000200
#define NVA0B6_VIDEO_COMPOSITOR_SET_FCE_UCODE_SIZE	0x0000071C
#define NVA0B6_VIDEO_COMPOSITOR_SET_FCE_UCODE_OFFSET	0x0000072C
#define VIC_UCLASS_METHOD_OFFSET		0x10
#define VIC_UCLASS_METHOD_DATA			0x11

struct vic_config {
	/* firmware name */
	char *ucode_name;

	/* Class ID */
	u32 class_id;

	/* powergate id */
	int powergate_id;
};

struct vic {
	struct falcon falcon;

	struct tegra_drm_client client;

	struct host1x_channel *channel;
	struct device *dev;
	struct clk *clk;
	struct reset_control *rst;

	struct iommu_domain *domain;

	/* Platform configuration */
	struct vic_config *config;
};

static inline struct vic *to_vic(struct tegra_drm_client *client)
{
	return container_of(client, struct vic, client);
}

static int vic_power_off(struct device *dev)
{
	struct vic *vic = dev_get_drvdata(dev);
	int err;

	err = falcon_power_off(&vic->falcon);
	if (err)
		return err;

	clk_disable_unprepare(vic->clk);
	tegra_powergate_power_off(vic->config->powergate_id);

	return 0;
}

static int vic_power_on(struct device *dev)
{
	struct vic *vic = dev_get_drvdata(dev);
	int err;

	err = falcon_power_on(&vic->falcon);
	if (err)
		return err;

	return tegra_powergate_sequence_power_up(vic->config->powergate_id,
						 vic->clk, vic->rst);
}

static int vic_finalize_poweron(struct vic *vic)
{
	falcon_writel(&vic->falcon,
		      NVA0B6_VIDEO_COMPOSITOR_SET_APPLICATION_ID >> 2,
		      VIC_UCLASS_METHOD_OFFSET * 4);
	falcon_writel(&vic->falcon, 1, VIC_UCLASS_METHOD_DATA * 4);
	falcon_writel(&vic->falcon,
		      NVA0B6_VIDEO_COMPOSITOR_SET_FCE_UCODE_SIZE >> 2,
		      VIC_UCLASS_METHOD_OFFSET * 4);
	falcon_writel(&vic->falcon,
		      vic->falcon.fce.size,
		      VIC_UCLASS_METHOD_DATA * 4);
	falcon_writel(&vic->falcon,
		      NVA0B6_VIDEO_COMPOSITOR_SET_FCE_UCODE_OFFSET >> 2,
		      VIC_UCLASS_METHOD_OFFSET * 4);
	falcon_writel(&vic->falcon,
		      (vic->falcon.ucode_paddr +
		       vic->falcon.fce.data_offset) >> 8,
		      VIC_UCLASS_METHOD_DATA * 4);

	return 0;
}

static void vic_reset(struct device *dev)
{
	struct vic *vic = dev_get_drvdata(dev);

	vic_power_off(dev);
	vic_power_on(dev);
	falcon_boot(&vic->falcon, vic->config->ucode_name);

	vic_finalize_poweron(vic);
}

static int vic_init(struct host1x_client *client)
{
	struct tegra_drm_client *drm = host1x_to_drm_client(client);
	struct drm_device *dev = dev_get_drvdata(client->parent);
	struct tegra_drm *tegra = dev->dev_private;
	struct vic *vic = to_vic(drm);
	int err;

	if (tegra->domain) {
		err = iommu_attach_device(tegra->domain, client->dev);
		if (err < 0) {
			dev_err(client->dev, "failed to attach to domain: %d\n",
				err);
			return err;
		}

		vic->domain = tegra->domain;
	}

	vic->channel = host1x_channel_request(client->dev);
	if (!vic->channel)
		return -ENOMEM;

	client->syncpts[0] = host1x_syncpt_request(client->dev, 0);
	if (!client->syncpts[0]) {
		host1x_channel_free(vic->channel);
		return -ENOMEM;
	}

	return tegra_drm_register_client(dev->dev_private, drm);
}

static int vic_exit(struct host1x_client *client)
{
	struct tegra_drm_client *drm = host1x_to_drm_client(client);
	struct drm_device *dev = dev_get_drvdata(client->parent);
	struct vic *vic = to_vic(drm);
	int err;

	err = tegra_drm_unregister_client(dev->dev_private, drm);
	if (err < 0)
		return err;

	host1x_syncpt_free(client->syncpts[0]);
	host1x_channel_free(vic->channel);

	if (vic->domain) {
		iommu_detach_device(vic->domain, vic->dev);
		vic->domain = NULL;
	}

	return 0;
}

static const struct host1x_client_ops vic_client_ops = {
	.init = vic_init,
	.exit = vic_exit,
};

static int vic_open_channel(struct tegra_drm_client *client,
			    struct tegra_drm_context *context)
{
	struct vic *vic = to_vic(client);
	int err;

	err = falcon_boot(&vic->falcon, vic->config->ucode_name);
	if (err)
		return err;

	err = vic_finalize_poweron(vic);
	if (err)
		return err;

	context->channel = host1x_channel_get(vic->channel);
	if (!context->channel)
		return -ENOMEM;

	return 0;
}

static void vic_close_channel(struct tegra_drm_context *context)
{
	host1x_channel_put(context->channel);
}

static int vic_is_addr_reg(struct device *dev, u32 class, u32 offset)
{
	/* Falcon communicates addresses and commands through the same
	 * method/data registers */

	return 0;
}

static int vic_read_module_regs(struct device *dev, u32 offset, int count,
				u32 *values)
{
	struct vic *vic = dev_get_drvdata(dev);

	return falcon_read_module_regs(&vic->falcon, offset, count, values);
}

static int vic_write_module_regs(struct device *dev, u32 offset, int count,
				 const u32 *values)
{
	struct vic *vic = dev_get_drvdata(dev);

	return falcon_write_module_regs(&vic->falcon, offset, count, values);
}

static const struct tegra_drm_client_ops vic_ops = {
	.open_channel = vic_open_channel,
	.close_channel = vic_close_channel,
	.is_addr_reg = vic_is_addr_reg,
	.reset = vic_reset,
	.submit = tegra_drm_submit,
	.read_regs = vic_read_module_regs,
	.write_regs = vic_write_module_regs,
};

static void *vic_falcon_alloc(struct falcon *falcon, size_t size,
			      dma_addr_t *paddr)
{
	struct vic *vic = (struct vic *)falcon;
	struct tegra_drm_client *drm = &vic->client;
	struct drm_device *dev = dev_get_drvdata(drm->base.parent);
	struct tegra_bo *bo;

	bo = tegra_bo_create(dev, size, 0);
	bo->vaddr = vmap(bo->pages, bo->num_pages, VM_MAP,
			 pgprot_writecombine(PAGE_KERNEL));
	if (!bo->vaddr) {
		dev_err(vic->dev, "dma memory allocation failed");
		return NULL;
	}

	*paddr = bo->paddr;

	return bo->vaddr;
}

static void vic_falcon_free(struct falcon *falcon, size_t size,
			    dma_addr_t paddr, void *vaddr)
{
	struct vic *vic = (struct vic *)falcon;
	DEFINE_DMA_ATTRS(attrs);

	dma_free_attrs(vic->dev, size, vaddr, paddr, &attrs);
}

static const struct falcon_ops vic_falcon_ops = {
	.alloc = vic_falcon_alloc,
	.free = vic_falcon_free,
};

static const struct vic_config vic_vic_t210_config = {
	.ucode_name = "vic04_ucode.bin",
	.class_id = HOST1X_CLASS_VIC,
	.powergate_id = TEGRA_POWERGATE_VIC,
};

static const struct of_device_id vic_match[] = {
	{ .compatible = "nvidia,tegra210-vic",
		.data = &vic_vic_t210_config },
	{ },
};

static int vic_probe(struct platform_device *pdev)
{
	const struct of_device_id *match;
	struct vic_config *vic_config = NULL;
	struct device *dev = &pdev->dev;
	struct host1x_syncpt **syncpts;
	struct resource *regs;
	struct vic *vic;
	int err;

	if (!dev->of_node) {
		dev_err(&pdev->dev, "no dt node\n");
		return -EINVAL;
	}

	match = of_match_device(vic_match, dev);
	if (match)
		vic_config = (struct vic_config *)match->data;
	else
		return -ENXIO;

	vic = devm_kzalloc(dev, sizeof(*vic), GFP_KERNEL);
	if (!vic)
		return -ENOMEM;

	syncpts = devm_kzalloc(dev, sizeof(*syncpts), GFP_KERNEL);
	if (!syncpts)
		return -ENOMEM;

	regs = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	vic->falcon.regs = devm_ioremap_resource(&pdev->dev, regs);
	if (IS_ERR(vic->falcon.regs))
		return PTR_ERR(vic->falcon.regs);

	vic->clk = devm_clk_get(dev, NULL);
	if (IS_ERR(vic->clk)) {
		dev_err(&pdev->dev, "cannot get clock\n");
		return PTR_ERR(vic->clk);
	}
	vic->rst = devm_reset_control_get(&pdev->dev, "vic");
	if (IS_ERR(vic->rst)) {
		dev_err(&pdev->dev, "cannot get reset\n");
		return PTR_ERR(vic->rst);
	}

	platform_set_drvdata(pdev, vic);

	vic->falcon.dev = dev;
	vic->falcon.ops = vic_falcon_ops;

	INIT_LIST_HEAD(&vic->client.base.list);
	vic->client.base.ops = &vic_client_ops;
	vic->client.base.dev = dev;
	vic->client.base.class = vic_config->class_id;
	vic->client.base.syncpts = syncpts;
	vic->client.base.num_syncpts = 1;
	vic->dev = dev;
	vic->config = vic_config;

	INIT_LIST_HEAD(&vic->client.list);
	vic->client.ops = &vic_ops;

	err = falcon_init(&vic->falcon);
	if (err) {
		dev_err(dev, "failed initializing falcon helper\n");
		return err;
	}

	err = vic_power_on(&pdev->dev);
	if (err) {
		dev_err(dev, "cannot turn on the device\n");
		return err;
	}

	err = host1x_client_register(&vic->client.base);
	if (err < 0) {
		dev_err(dev, "failed to register host1x client: %d\n", err);
		vic_power_off(&pdev->dev);
		platform_set_drvdata(pdev, NULL);
		return err;
	}

	dev_info(&pdev->dev, "initialized");

	return 0;
}

static int vic_remove(struct platform_device *pdev)
{
	struct vic *vic = platform_get_drvdata(pdev);
	int err;

	err = host1x_client_unregister(&vic->client.base);
	if (err < 0) {
		dev_err(&pdev->dev, "failed to unregister host1x client: %d\n",
			err);
		return err;
	}

	vic_power_off(&pdev->dev);

	falcon_exit(&vic->falcon);

	return 0;
}

struct platform_driver tegra_vic_driver = {
	.driver = {
		.name = "tegra-vic",
		.owner = THIS_MODULE,
		.of_match_table = vic_match,
	},
	.probe = vic_probe,
	.remove = vic_remove,
};
