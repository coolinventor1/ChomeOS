/*
 * Copyright (C) 2017 Linaro Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/device.h>
#include <linux/firmware.h>
#include <linux/iommu.h>
#include <linux/delay.h>
#include <linux/kernel.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_platform.h>
#include <linux/qcom_scm.h>
#include <linux/sizes.h>
#include <linux/soc/qcom/mdt_loader.h>

#include "core.h"
#include "firmware.h"
#include "hfi_venus_io.h"

void venus_reset_hw(struct venus_core *core) {

	void __iomem *reg_base = core->base;
	writel(0, reg_base + WRAPPER_FW_START_ADDR);
	writel(VENUS_FW_MEM_SIZE, reg_base + WRAPPER_FW_END_ADDR);
	writel(0, reg_base + WRAPPER_CPA_START_ADDR);
	writel(VENUS_FW_MEM_SIZE, reg_base + WRAPPER_CPA_END_ADDR);
	writel(0x0, reg_base + WRAPPER_CPU_CGC_DIS);
	writel(0x0, reg_base + WRAPPER_CPU_CLOCK_CONFIG);
	writel(VENUS_FW_MEM_SIZE + 0x10000000, reg_base + WRAPPER_NonPix_START_ADDR);
	writel(VENUS_FW_MEM_SIZE + 0x20000000, reg_base + WRAPPER_NonPix_END_ADDR);

    /* Make sure all register writes are committed. */
    mb();

	/*
	 * Need to wait 10 cycles of internal clocks before bringing ARM9
	 * out of reset.
	 */
	udelay(1);

	/* Bring Arm9 out of reset */
	writel_relaxed(0, reg_base + WRAPPER_A9SS_SW_RESET);
}

int venus_boot(struct device *dev, const char *fwname){
	const struct firmware *mdt;
	struct device_node *node;
	phys_addr_t mem_phys;
	struct resource r;
	ssize_t fw_size;
	size_t mem_size;
	void *mem_va;
	int ret;
	if (!IS_ENABLED(CONFIG_QCOM_MDT_LOADER) || !qcom_scm_is_available())
		return -EPROBE_DEFER;
	node = of_parse_phandle(dev->of_node, "memory-region", 0);
	if (!node) {
		dev_err(dev, "no memory-region specified\n");
		return -EINVAL;
	}
	ret = of_address_to_resource(node, 0, &r);
	if (ret)
		return ret;
	mem_phys = r.start;
	mem_size = resource_size(&r);
	if (mem_size < VENUS_FW_MEM_SIZE)
		return -EINVAL;
	mem_va = memremap(r.start, mem_size, MEMREMAP_WC);
	if (!mem_va) {
		dev_err(dev, "unable to map memory region: %pa+%zx\n",
			&r.start, mem_size);
		return -ENOMEM;
	}
	ret = request_firmware(&mdt, fwname, dev);
	if (ret < 0)
		goto err_unmap;
	fw_size = qcom_mdt_get_size(mdt);
	if (fw_size < 0) {
		ret = fw_size;
		release_firmware(mdt);
		goto err_unmap;
	}
	ret = qcom_mdt_load(dev, mdt, fwname, VENUS_PAS_ID, mem_va, mem_phys,
		mem_size);
	release_firmware(mdt);
	if (ret)
		goto err_unmap;
	ret = qcom_scm_pas_auth_and_reset(VENUS_PAS_ID);
	if (ret)
		goto err_unmap;
err_unmap:
	memunmap(mem_va);
	return ret;
}

int venus_shutdown(struct device *dev){
	return qcom_scm_pas_shutdown(VENUS_PAS_ID);
}

static const struct of_device_id firmware_dt_match[] = {
	{ .compatible = "sdm845-venus-noTZ" },
	{ }
};
MODULE_DEVICE_TABLE(of, firmware_dt_match);


int venus_boot_noTZ(struct venus_core *core, const char *fwname) {
	const struct firmware *mdt;
	struct device_node *node;
	phys_addr_t mem_phys;
	struct resource r;
	ssize_t fw_size;
	size_t mem_size;
	void *mem_va;
	int ret;
	struct iommu_domain *iommu;
	struct device *dev;


	ret = of_platform_populate(core->dev->of_node, firmware_dt_match, NULL, core->dev);
	if (ret) {
		printk("%s error %d probing firmware\n", __func__, ret);
		return ret;
	}
	dev = core->dev_fw;

	if (!dev)
		return -EPROBE_DEFER;

	if (!IS_ENABLED(CONFIG_QCOM_MDT_LOADER) || !qcom_scm_is_available())
			dev_err(dev, "SCM not available\n");

	node = of_parse_phandle(dev->of_node, "memory-region", 0);
	if (!node) {
		dev_err(dev, "no memory-region specified\n");
		return -EINVAL;
	}

	ret = of_address_to_resource(node, 0, &r);
	if (ret)
		return ret;

	mem_phys = r.start;
	mem_size = resource_size(&r);

	if (mem_size < VENUS_FW_MEM_SIZE)
		return -EINVAL;

	mem_va = memremap(r.start, mem_size, MEMREMAP_WC);
	if (!mem_va) {
		dev_err(dev, "unable to map memory region: %pa+%zx\n",
			&r.start, mem_size);
		return -ENOMEM;
	}

	ret = request_firmware(&mdt, fwname, dev);
	if (ret < 0)
		goto err_unmap;

	fw_size = qcom_mdt_get_size(mdt);
	if (fw_size < 0) {
		ret = fw_size;
		release_firmware(mdt);
		goto err_unmap;
	}

	ret = qcom_mdt_load(dev, mdt, fwname, VENUS_PAS_ID, mem_va, mem_phys,
			    mem_size);

	release_firmware(mdt);

	if (ret)
		goto err_unmap;

	iommu = iommu_get_domain_for_dev(dev);
	if (!iommu)
		goto err_unmap;

	iommu->geometry.aperture_start = 0x0;
	iommu->geometry.aperture_end = VENUS_FW_MEM_SIZE;

	ret = iommu_attach_device(iommu, dev);
	if (ret)
		goto err_unmap;

	ret = iommu_map(iommu, core->fw_iova, mem_phys, mem_size,
			IOMMU_READ|IOMMU_WRITE|IOMMU_PRIV);
	if (ret) {
		iommu_detach_device(iommu, dev);
		goto err_unmap;
	}

	venus_reset_hw(core);

err_unmap:
	memunmap(mem_va);
	return 0;
}
EXPORT_SYMBOL_GPL(venus_boot_noTZ);

int venus_shutdown_noTZ(struct venus_core *core)
{
	struct iommu_domain *iommu;
	struct device *dev;
	u32 reg;
	void __iomem *reg_base = core->base;
	dev = core->dev_fw;
	/* Assert the reset to ARM9 */
	reg = readl_relaxed(reg_base + WRAPPER_A9SS_SW_RESET);
	reg |= BIT(4);
	writel_relaxed(reg, reg_base + WRAPPER_A9SS_SW_RESET);

	/* Make sure reset is asserted before the mapping is removed */
	mb();

	iommu = iommu_get_domain_for_dev(dev);
	if (!iommu)
		return -EINVAL;
	iommu_unmap(iommu, core->fw_iova, VENUS_FW_MEM_SIZE);
	iommu_detach_device(iommu, dev);
	return 0;
}
EXPORT_SYMBOL_GPL(venus_shutdown_noTZ);

static int probe_firmware_noTZ(struct platform_device *pdev)
{
	struct venus_core *core;
	struct device *dev = &pdev->dev;

	if (!dev->parent)
		return -EPROBE_DEFER;

	core = dev_get_drvdata(dev->parent);
	core->dev_fw = dev;

	return 0;
}

static struct platform_driver qcom_video_firmware_driver = {
	.probe = probe_firmware_noTZ,
	.driver = {
		.name = "qcom-video-firmware",
		.of_match_table = firmware_dt_match,
	},
};
module_platform_driver(qcom_video_firmware_driver);

MODULE_ALIAS("platform:qcom-video-firmware");
MODULE_DESCRIPTION("Qualcomm Venus firmware driver");
MODULE_LICENSE("GPL v2");
