/*
 * Copyright (c) 2014, NVIDIA Corporation.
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

/* For tegra compatibility */
#if defined(_MACH_TEGRA_POWERGATE_H_)
#include <linux/clk/tegra.h>
#endif

#include "drm.h"
#include "gem.h"
#include "flcn.h"
#include "hw_flcn.h"

#define FLCN_IDLE_TIMEOUT_DEFAULT	10000	/* 10 milliseconds */
#define FLCN_IDLE_CHECK_PERIOD		10	/* 10 usec */

struct flcn;

struct flcn_config {
	/* function to call after booting falcon */
	int (*finalize_poweron)(struct flcn *flcn);

	/* firmware name */
	char *ucode_name;

	/* For compatibility with Tegra Android kernel */
	char *clock;

	/* Class ID */
	u32 class_id;

	/* powergate id */
	int powergate_id;
};

struct flcn {
	struct {
		u32 bin_data_offset;
		u32 data_offset;
		u32 data_size;
		u32 code_offset;
		u32 size;
	} os, fce;

	dma_addr_t ucode_paddr;
	u32 *ucode_vaddr;
	bool ucode_valid;
	size_t ucode_size;

	bool booted;

	void __iomem *regs;
	struct tegra_drm_client client;
	struct host1x_channel *channel;
	struct device *dev;
	struct clk *clk;
	struct reset_control *rst;

	/* Platform configuration */
	struct flcn_config *config;
};

static inline struct flcn *to_flcn(struct tegra_drm_client *client)
{
	return container_of(client, struct flcn, client);
}

static int flcn_power_off(struct device *dev)
{
	struct flcn *flcn = dev_get_drvdata(dev);

	flcn->booted = false;

#if defined(_MACH_TEGRA_POWERGATE_H_)
	clk_disable_unprepare(flcn->clk);
	tegra_powergate_partition(flcn->config->powergate_id);
	return 0;
#else
	clk_disable_unprepare(flcn->clk);
	tegra_powergate_power_off(flcn->config->powergate_id);
	return 0;
#endif
}

static int flcn_power_on(struct device *dev)
{
	struct flcn *flcn = dev_get_drvdata(dev);

#if defined(_MACH_TEGRA_POWERGATE_H_)
	int err = 0;

	err = tegra_unpowergate_partition(flcn->config->powergate_id);
	if (err)
		return err;

	err = clk_prepare_enable(flcn->clk);
	if (err) {
		tegra_powergate_partition(flcn->config->powergate_id);
		return err;
	}

	tegra_periph_reset_assert(flcn->clk);
	udelay(10);
	tegra_periph_reset_deassert(flcn->clk);

	return 0;
#else
	return tegra_powergate_sequence_power_up(flcn->config->powergate_id,
						 flcn->clk, flcn->rst);
#endif
}

void flcn_writel(struct flcn *flcn, u32 v, u32 r)
{
	writel(v, flcn->regs + r);
}

u32 flcn_readl(struct flcn *flcn, u32 r)
{
	return readl(flcn->regs + r);
}

static int flcn_wait_idle(struct flcn *flcn)
{
	u32 timeout = FLCN_IDLE_TIMEOUT_DEFAULT;

	do {
		u32 check = min_t(u32, FLCN_IDLE_CHECK_PERIOD, timeout);
		u32 w = flcn_readl(flcn, flcn_idlestate_r());

		if (!w)
			return 0;

		udelay(FLCN_IDLE_CHECK_PERIOD);
		timeout -= check;
	} while (timeout);

	dev_err(flcn->dev, "flcn idle timeout");

	return -ETIMEDOUT;
}

static int flcn_dma_wait_idle(struct flcn *flcn)
{
	u32 timeout = FLCN_IDLE_TIMEOUT_DEFAULT;

	do {
		u32 check = min_t(u32, FLCN_IDLE_CHECK_PERIOD, timeout);
		u32 dmatrfcmd = flcn_readl(flcn, flcn_dmatrfcmd_r());
		u32 idle_v = flcn_dmatrfcmd_idle_v(dmatrfcmd);

		if (flcn_dmatrfcmd_idle_true_v() == idle_v)
			return 0;

		udelay(FLCN_IDLE_CHECK_PERIOD);
		timeout -= check;
	} while (timeout);

	dev_err(flcn->dev, "dma idle timeout");

	return -ETIMEDOUT;
}

static int flcn_dma_pa_to_internal_256b(struct flcn *flcn,
					phys_addr_t pa,
					u32 internal_offset,
					bool imem)
{
	u32 cmd = flcn_dmatrfcmd_size_256b_f();
	u32 pa_offset =  flcn_dmatrffboffs_offs_f(pa);
	u32 i_offset = flcn_dmatrfmoffs_offs_f(internal_offset);

	if (imem)
		cmd |= flcn_dmatrfcmd_imem_true_f();

	flcn_writel(flcn, i_offset, flcn_dmatrfmoffs_r());
	flcn_writel(flcn, pa_offset, flcn_dmatrffboffs_r());
	flcn_writel(flcn, cmd, flcn_dmatrfcmd_r());

	return flcn_dma_wait_idle(flcn);
}

static int flcn_setup_ucode_image(struct flcn *flcn,
				  const struct firmware *ucode_fw)
{
	/* image data is little endian. */
	u32 *ucode_vaddr = flcn->ucode_vaddr;
	struct ucode_v1_flcn ucode;
	int w;

	/* copy the whole thing taking into account endianness */
	for (w = 0; w < ucode_fw->size / sizeof(u32); w++)
		ucode_vaddr[w] = le32_to_cpu(((u32 *)ucode_fw->data)[w]);

	ucode.bin_header = (struct ucode_bin_header_v1_flcn *)ucode_vaddr;
	/* endian problems would show up right here */
	if (ucode.bin_header->bin_magic != 0x10de) {
		dev_err(flcn->dev, "failed to get firmware magic");
		return -EINVAL;
	}
	if (ucode.bin_header->bin_ver != 1) {
		dev_err(flcn->dev, "unsupported firmware version");
		return -ENOENT;
	}
	/* shouldn't be bigger than what firmware thinks */
	if (ucode.bin_header->bin_size > ucode_fw->size) {
		dev_err(flcn->dev, "ucode image size inconsistency");
		return -EINVAL;
	}

	ucode.os_header = (struct ucode_os_header_v1_flcn *)
		(((void *)ucode_vaddr) + ucode.bin_header->os_bin_header_offset);

	if (ucode.bin_header->fce_bin_header_offset != 0xa5a5a5a5) {
		ucode.fce_header = (struct ucode_fce_header_v1_flcn *)
			(((void *)ucode_vaddr) +
			 ucode.bin_header->fce_bin_header_offset);
		flcn->fce.size = ucode.fce_header->fce_ucode_size;
		flcn->fce.data_offset =
			ucode.bin_header->fce_bin_data_offset;
	}

	flcn->os.size = ucode.bin_header->os_bin_size;
	flcn->os.bin_data_offset = ucode.bin_header->os_bin_data_offset;
	flcn->os.code_offset = ucode.os_header->os_code_offset;
	flcn->os.data_offset = ucode.os_header->os_data_offset;
	flcn->os.data_size   = ucode.os_header->os_data_size;

	return 0;
}

static int flcn_read_ucode(struct flcn *flcn)
{
	const struct firmware *ucode_fw;
	DEFINE_DMA_ATTRS(attrs);
	int err;

	flcn->ucode_paddr = 0;
	flcn->ucode_vaddr = NULL;

	err = request_firmware(&ucode_fw, flcn->config->ucode_name, flcn->dev);
	if (err) {
		dev_err(flcn->dev, "failed to get firmware\n");
		return err;
	}

	flcn->ucode_size = ucode_fw->size;
	dma_set_attr(DMA_ATTR_WRITE_COMBINE, &attrs);

	flcn->ucode_vaddr = dma_alloc_attrs(flcn->dev, flcn->ucode_size,
					    &flcn->ucode_paddr,
					    GFP_KERNEL, &attrs);
	if (!flcn->ucode_vaddr) {
		dev_err(flcn->dev, "dma memory allocation failed");
		err = -ENOMEM;
		goto clean_up;
	}

	err = flcn_setup_ucode_image(flcn, ucode_fw);
	if (err) {
		dev_err(flcn->dev, "failed to parse firmware image\n");
		goto clean_up;
	}

	flcn->ucode_valid = true;

	release_firmware(ucode_fw);

	return 0;

clean_up:
	if (flcn->ucode_vaddr) {
		dma_free_attrs(flcn->dev, flcn->ucode_size, flcn->ucode_vaddr,
			       flcn->ucode_paddr, &attrs);
		flcn->ucode_vaddr = NULL;
		flcn->ucode_paddr = 0;
	}
	release_firmware(ucode_fw);
	return err;
}

static int flcn_wait_mem_scrubbing(struct flcn *flcn)
{
	int retries = FLCN_IDLE_TIMEOUT_DEFAULT / FLCN_IDLE_CHECK_PERIOD;

	do {
		u32 w = flcn_readl(flcn, flcn_dmactl_r()) &
			(flcn_dmactl_dmem_scrubbing_m() |
			 flcn_dmactl_imem_scrubbing_m());

		if (!w)
			return 0;

		udelay(FLCN_IDLE_CHECK_PERIOD);
	} while (--retries);

	dev_err(flcn->dev, "Falcon mem scrubbing timeout");

	return -ETIMEDOUT;
}

static int flcn_boot(struct device *dev)
{
	struct flcn *flcn = dev_get_drvdata(dev);
	u32 offset;
	int err = 0;

	if (flcn->booted)
		return 0;

	if (!flcn->ucode_valid) {
		err = flcn_read_ucode(flcn);
		if (err)
			return err;
	}

	err = flcn_wait_mem_scrubbing(flcn);
	if (err)
		return err;

	flcn_writel(flcn, 0, flcn_dmactl_r());

	flcn_writel(flcn, (flcn->ucode_paddr + flcn->os.bin_data_offset) >> 8,
		    flcn_dmatrfbase_r());

	for (offset = 0; offset < flcn->os.data_size; offset += 256)
		flcn_dma_pa_to_internal_256b(flcn,
					     flcn->os.data_offset + offset,
					     offset, false);

	flcn_dma_pa_to_internal_256b(flcn, flcn->os.code_offset, 0, true);

	/* setup falcon interrupts and enable interface */
	flcn_writel(flcn, flcn_irqmset_ext_f(0xff)  |
			  flcn_irqmset_swgen1_set_f() |
			  flcn_irqmset_swgen0_set_f() |
			  flcn_irqmset_exterr_set_f() |
			  flcn_irqmset_halt_set_f() |
			  flcn_irqmset_wdtmr_set_f(),
		    flcn_irqmset_r());
	flcn_writel(flcn, flcn_irqdest_host_ext_f(0xff) |
			  flcn_irqdest_host_swgen1_host_f() |
			  flcn_irqdest_host_swgen0_host_f() |
			  flcn_irqdest_host_exterr_host_f() |
			  flcn_irqdest_host_halt_host_f(),
		     flcn_irqdest_r());

	flcn_writel(flcn, flcn_itfen_mthden_enable_f() |
			  flcn_itfen_ctxen_enable_f(),
		    flcn_itfen_r());

	/* boot falcon */
	flcn_writel(flcn, flcn_bootvec_vec_f(0), flcn_bootvec_r());
	flcn_writel(flcn, flcn_cpuctl_startcpu_true_f(), flcn_cpuctl_r());

	err = flcn_wait_idle(flcn);
	if (err != 0) {
		dev_err(dev, "boot failed due to timeout");
		return err;
	}

	if (flcn->config->finalize_poweron) {
		err = flcn->config->finalize_poweron(flcn);
		if (err)
			return err;
	}

	flcn->booted = true;

	dev_info(dev, "booted");

	return 0;
}

static void flcn_reset(struct device *dev)
{
	flcn_power_off(dev);
	flcn_power_on(dev);
	flcn_boot(dev);
}

static int flcn_init(struct host1x_client *client)
{
	struct tegra_drm_client *drm = host1x_to_drm_client(client);
	struct tegra_drm *tegra = dev_get_drvdata(client->parent);
	struct flcn *flcn = to_flcn(drm);

	flcn->channel = host1x_channel_request(client->dev);
	if (!flcn->channel)
		return -ENOMEM;

	client->syncpts[0] = host1x_syncpt_request(client->dev, 0);
	if (!client->syncpts[0]) {
		host1x_channel_free(flcn->channel);
		return -ENOMEM;
	}

	return tegra_drm_register_client(tegra, drm);
}

static int flcn_exit(struct host1x_client *client)
{
	struct tegra_drm_client *drm = host1x_to_drm_client(client);
	struct tegra_drm *tegra = dev_get_drvdata(client->parent);
	struct flcn *flcn = to_flcn(drm);
	int err;

	err = tegra_drm_unregister_client(tegra, drm);
	if (err < 0)
		return err;

	host1x_syncpt_free(client->syncpts[0]);
	host1x_channel_free(flcn->channel);

	return 0;
}

static const struct host1x_client_ops flcn_client_ops = {
	.init = flcn_init,
	.exit = flcn_exit,
};

static int flcn_open_channel(struct tegra_drm_client *client,
			     struct tegra_drm_context *context)
{
	struct flcn *flcn = to_flcn(client);
	int err;

	err = flcn_boot(flcn->dev);
	if (err)
		return err;

	context->channel = host1x_channel_get(flcn->channel);
	if (!context->channel)
		return -ENOMEM;

	return 0;
}

static void flcn_close_channel(struct tegra_drm_context *context)
{
	host1x_channel_put(context->channel);
}

static int validate_reg(struct device *dev, u32 offset, int count)
{
	int err = 0;
	struct resource *r;

	r = platform_get_resource(to_platform_device(dev), IORESOURCE_MEM, 0);
	if (!r) {
		dev_err(dev, "failed to get memory resource\n");
		return -ENODEV;
	}

	if ((offset + 4 * count > resource_size(r)) ||
	    (offset + 4 * count < offset))
		err = -EPERM;

	return err;
}

static int flcn_read_module_regs(struct device *dev, u32 offset, int count,
				 u32 *values)
{
	struct flcn *flcn = dev_get_drvdata(dev);
	int err;

	/* verify offset */
	err = validate_reg(dev, offset, count);
	if (err)
		return err;

	while (count--) {
		*(values++) = flcn_readl(flcn, offset);
		offset += 4;
	}
	rmb();

	return 0;
}

static int flcn_write_module_regs(struct device *dev, u32 offset, int count,
				  const u32 *values)
{
	struct flcn *flcn = dev_get_drvdata(dev);
	int err;

	/* verify offset */
	err = validate_reg(dev, offset, count);
	if (err)
		return err;

	while (count--) {
		flcn_writel(flcn, *(values++), offset);
		offset += 4;
	}
	wmb();

	return 0;
}

static int flcn_is_addr_reg(struct device *dev, u32 class, u32 offset)
{
	/* Falcon communicates addresses and commands through the same
	 * method/data registers */

	return 0;
}

static const struct tegra_drm_client_ops flcn_ops = {
	.open_channel = flcn_open_channel,
	.close_channel = flcn_close_channel,
	.is_addr_reg = flcn_is_addr_reg,
	.reset = flcn_reset,
	.submit = tegra_drm_submit,
	.read_regs = flcn_read_module_regs,
	.write_regs = flcn_write_module_regs,
};

static int vic03_finalize_poweron(struct flcn *flcn)
{
	flcn_writel(flcn, NVA0B6_VIDEO_COMPOSITOR_SET_APPLICATION_ID >> 2,
		    VIC_UCLASS_METHOD_OFFSET * 4);
	flcn_writel(flcn, 1, VIC_UCLASS_METHOD_DATA * 4);
	flcn_writel(flcn, NVA0B6_VIDEO_COMPOSITOR_SET_FCE_UCODE_SIZE >> 2,
		    VIC_UCLASS_METHOD_OFFSET * 4);
	flcn_writel(flcn, flcn->fce.size, VIC_UCLASS_METHOD_DATA * 4);
	flcn_writel(flcn, NVA0B6_VIDEO_COMPOSITOR_SET_FCE_UCODE_OFFSET >> 2,
		    VIC_UCLASS_METHOD_OFFSET * 4);
	flcn_writel(flcn, (flcn->ucode_paddr + flcn->fce.data_offset) >> 8,
		    VIC_UCLASS_METHOD_DATA * 4);

	return 0;
}

static const struct flcn_config flcn_vic_t124_config = {
	.ucode_name = "vic03_ucode.bin",
	.clock = "vic03",
	.class_id = HOST1X_CLASS_VIC,
	.finalize_poweron = vic03_finalize_poweron,
	.powergate_id = TEGRA_POWERGATE_VIC,
};

static const struct flcn_config flcn_msenc_t124_config = {
	.ucode_name = "nvhost_msenc031.fw",
	.clock = "msenc",
	.class_id = HOST1X_CLASS_MSENC,
	.powergate_id = TEGRA_POWERGATE_MPE,
};

static const struct of_device_id flcn_match[] = {
	{ .compatible = "nvidia,tegra124-vic",
		.data = &flcn_vic_t124_config },
	{ .compatible = "nvidia,tegra124-msenc",
		.data = &flcn_msenc_t124_config },
	{ },
};

static int flcn_probe(struct platform_device *pdev)
{
	struct flcn_config *flcn_config = NULL;
	struct device *dev = &pdev->dev;
	struct host1x_syncpt **syncpts;
	struct resource *regs;
	struct flcn *flcn;
	int err;

	if (dev->of_node) {
		const struct of_device_id *match;

		match = of_match_device(flcn_match, dev);
		if (match)
			flcn_config = (struct flcn_config *)match->data;
		else
			return -ENXIO;
	}

	flcn = devm_kzalloc(dev, sizeof(*flcn), GFP_KERNEL);
	if (!flcn)
		return -ENOMEM;

	syncpts = devm_kzalloc(dev, sizeof(*syncpts), GFP_KERNEL);
	if (!syncpts)
		return -ENOMEM;

	regs = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!regs) {
		dev_err(&pdev->dev, "failed to get registers\n");
		return -ENXIO;
	}

	flcn->regs = devm_ioremap_resource(&pdev->dev, regs);
	if (IS_ERR(flcn->regs))
		return PTR_ERR(flcn->regs);

	flcn->clk = devm_clk_get(dev, NULL);
	if (IS_ERR(flcn->clk)) {
		char devname[40];

		snprintf(devname, 40,
			 (pdev->id <= 0) ? "tegra_%s" : "tegra_%s.%d",
			 pdev->name, pdev->id);
		flcn->clk = clk_get_sys(devname, flcn_config->clock);
		if (IS_ERR(flcn->clk)) {
			dev_err(&pdev->dev, "clk_get_sys failed");
			return PTR_ERR(flcn->clk);
		}
	}
	flcn->rst = devm_reset_control_get(&pdev->dev, flcn_config->clock);
	if (IS_ERR(flcn->rst)) {
		dev_err(&pdev->dev, "cannot get reset\n");
		return PTR_ERR(flcn->rst);
	}

	platform_set_drvdata(pdev, flcn);

	INIT_LIST_HEAD(&flcn->client.base.list);
	flcn->client.base.ops = &flcn_client_ops;
	flcn->client.base.dev = dev;
	flcn->client.base.class = flcn_config->class_id;
	flcn->client.base.syncpts = syncpts;
	flcn->client.base.num_syncpts = 1;
	flcn->dev = dev;
	flcn->config = flcn_config;

	INIT_LIST_HEAD(&flcn->client.list);
	flcn->client.ops = &flcn_ops;

	err = flcn_power_on(&pdev->dev);
	if (err) {
		dev_err(dev, "cannot turn on the device\n");
		return err;
	}

	err = host1x_client_register(&flcn->client.base);
	if (err < 0) {
		dev_err(dev, "failed to register host1x client: %d\n", err);
		flcn_power_off(&pdev->dev);
		platform_set_drvdata(pdev, NULL);
		return err;
	}

	dev_info(&pdev->dev, "initialized");

	return 0;
}

static int flcn_remove(struct platform_device *pdev)
{
	struct flcn *flcn = platform_get_drvdata(pdev);
	int err;

	err = host1x_client_unregister(&flcn->client.base);
	if (err < 0) {
		dev_err(&pdev->dev, "failed to unregister host1x client: %d\n",
			err);
		return err;
	}

	flcn_power_off(&pdev->dev);

	return 0;
}

struct platform_driver tegra_flcn_driver = {
	.driver = {
		.name = "tegra-flcn",
		.owner = THIS_MODULE,
		.of_match_table = flcn_match,
	},
	.probe = flcn_probe,
	.remove = flcn_remove,
};
