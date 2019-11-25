// SPDX-License-Identifier: GPL-2.0
/*
 * Driver for the Intel Broxton PMC
 *
 * (C) Copyright 2014-2015, 2020 Intel Corporation
 *
 * This driver is based on Intel SCU IPC driver(intel_scu_ipc.c) by
 *     Sreedhara DS <sreedhara.ds@intel.com>
 *
 * PMC running in ARC processor communicates with other entity running in IA
 * core through IPC mechanism which in turn messaging between IA core ad PMC.
 */

#include <linux/acpi.h>
#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/interrupt.h>
#include <linux/io-64-nonatomic-lo-hi.h>
#include <linux/mfd/core.h>
#include <linux/mfd/intel_pmc_bxt.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include <asm/intel_scu_ipc.h>

#include <linux/platform_data/itco_wdt.h>

/* Residency with clock rate at 19.2MHz to usecs */
#define S0IX_RESIDENCY_IN_USECS(d, s)		\
({						\
	u64 result = 10ull * ((d) + (s));	\
	do_div(result, 192);			\
	result;					\
})

/* exported resources from IFWI */
#define PLAT_RESOURCE_IPC_INDEX		0
#define PLAT_RESOURCE_IPC_SIZE		0x1000
#define PLAT_RESOURCE_GCR_OFFSET	0x1000
#define PLAT_RESOURCE_GCR_SIZE		0x1000
#define PLAT_RESOURCE_BIOS_DATA_INDEX	1
#define PLAT_RESOURCE_BIOS_IFACE_INDEX	2
#define PLAT_RESOURCE_TELEM_SSRAM_INDEX	3
#define PLAT_RESOURCE_ISP_DATA_INDEX	4
#define PLAT_RESOURCE_ISP_IFACE_INDEX	5
#define PLAT_RESOURCE_GTD_DATA_INDEX	6
#define PLAT_RESOURCE_GTD_IFACE_INDEX	7
#define PLAT_RESOURCE_ACPI_IO_INDEX	0

/*
 * BIOS does not create an ACPI device for each PMC function,
 * but exports multiple resources from one ACPI device(IPC) for
 * multiple functions. This driver is responsible to create a
 * platform device and to export resources for those functions.
 */
#define TCO_DEVICE_NAME			"iTCO_wdt"
#define SMI_EN_OFFSET			0x40
#define SMI_EN_SIZE			4
#define TCO_BASE_OFFSET			0x60
#define TCO_REGS_SIZE			16
#define PUNIT_DEVICE_NAME		"intel_punit_ipc"
#define TELEMETRY_DEVICE_NAME		"intel_telemetry"
#define TELEM_SSRAM_SIZE		240
#define TELEM_PMC_SSRAM_OFFSET		0x1B00
#define TELEM_PUNIT_SSRAM_OFFSET	0x1A00

/* PMC register bit definitions */

/* PMC_CFG_REG bit masks */
#define PMC_CFG_NO_REBOOT_MASK		BIT_MASK(4)
#define PMC_CFG_NO_REBOOT_EN		(1 << 4)
#define PMC_CFG_NO_REBOOT_DIS		(0 << 4)

static struct intel_pmc_dev {
	struct device *dev;

	/* iTCO */
	struct resource tco_res[2];

	/* gcr */
	void __iomem *gcr_mem_base;
	spinlock_t gcr_lock;

	/* punit */
	struct resource punit_res[6];
	unsigned int punit_res_count;

	/* Telemetry */
	struct resource *telem_base;
} pmcdev;

static inline u64 gcr_data_readq(u32 offset)
{
	return readq(pmcdev.gcr_mem_base + offset);
}

static inline int is_gcr_valid(u32 offset)
{
	if (!pmcdev.gcr_mem_base)
		return -EACCES;

	if (offset > PLAT_RESOURCE_GCR_SIZE)
		return -EINVAL;

	return 0;
}

/**
 * intel_pmc_gcr_read64() - Read a 64-bit PMC GCR register
 * @offset:	offset of GCR register from GCR address base
 * @data:	data pointer for storing the register output
 *
 * Reads the 64-bit PMC GCR register at given offset.
 *
 * Return:	negative value on error or 0 on success.
 */
int intel_pmc_gcr_read64(u32 offset, u64 *data)
{
	int ret;

	spin_lock(&pmcdev.gcr_lock);

	ret = is_gcr_valid(offset);
	if (ret < 0) {
		spin_unlock(&pmcdev.gcr_lock);
		return ret;
	}

	*data = readq(pmcdev.gcr_mem_base + offset);

	spin_unlock(&pmcdev.gcr_lock);

	return 0;
}
EXPORT_SYMBOL_GPL(intel_pmc_gcr_read64);

/**
 * intel_pmc_gcr_update() - Update PMC GCR register bits
 * @offset:	offset of GCR register from GCR address base
 * @mask:	bit mask for update operation
 * @val:	update value
 *
 * Updates the bits of given GCR register as specified by
 * @mask and @val.
 *
 * Return:	negative value on error or 0 on success.
 */
static int intel_pmc_gcr_update(u32 offset, u32 mask, u32 val)
{
	u32 new_val;
	int ret = 0;

	spin_lock(&pmcdev.gcr_lock);

	ret = is_gcr_valid(offset);
	if (ret < 0)
		goto gcr_unlock;

	new_val = readl(pmcdev.gcr_mem_base + offset);

	new_val &= ~mask;
	new_val |= val & mask;

	writel(new_val, pmcdev.gcr_mem_base + offset);

	new_val = readl(pmcdev.gcr_mem_base + offset);

	/* check whether the bit update is successful */
	if ((new_val & mask) != (val & mask)) {
		ret = -EIO;
		goto gcr_unlock;
	}

gcr_unlock:
	spin_unlock(&pmcdev.gcr_lock);
	return ret;
}

static int update_no_reboot_bit(void *priv, bool set)
{
	u32 value = set ? PMC_CFG_NO_REBOOT_EN : PMC_CFG_NO_REBOOT_DIS;

	return intel_pmc_gcr_update(PMC_GCR_PMC_CFG_REG,
				    PMC_CFG_NO_REBOOT_MASK, value);
}

static ssize_t intel_pmc_simple_cmd_store(struct device *dev,
					  struct device_attribute *attr,
					  const char *buf, size_t count)
{
	struct intel_scu_ipc_dev *scu = dev_get_drvdata(dev);
	int subcmd;
	int cmd;
	int ret;

	ret = sscanf(buf, "%d %d", &cmd, &subcmd);
	if (ret != 2) {
		dev_err(dev, "Error args\n");
		return -EINVAL;
	}

	ret = intel_scu_ipc_dev_simple_command(scu, cmd, subcmd);
	if (ret) {
		dev_err(dev, "command %d error with %d\n", cmd, ret);
		return ret;
	}
	return (ssize_t)count;
}
static DEVICE_ATTR(simplecmd, 0200, NULL, intel_pmc_simple_cmd_store);

static ssize_t intel_pmc_northpeak_store(struct device *dev,
					 struct device_attribute *attr,
					 const char *buf, size_t count)
{
	struct intel_scu_ipc_dev *scu = dev_get_drvdata(dev);
	unsigned long val;
	int subcmd;
	int ret;

	if (kstrtoul(buf, 0, &val))
		return -EINVAL;

	if (val)
		subcmd = 1;
	else
		subcmd = 0;
	ret = intel_scu_ipc_dev_simple_command(scu, PMC_IPC_NORTHPEAK_CTRL, subcmd);
	if (ret) {
		dev_err(dev, "command north %d error with %d\n", subcmd, ret);
		return ret;
	}
	return (ssize_t)count;
}
static DEVICE_ATTR(northpeak, 0200, NULL, intel_pmc_northpeak_store);

static struct attribute *intel_pmc_attrs[] = {
	&dev_attr_northpeak.attr,
	&dev_attr_simplecmd.attr,
	NULL
};

static const struct attribute_group intel_pmc_group = {
	.attrs = intel_pmc_attrs,
};

static const struct attribute_group *intel_pmc_groups[] = {
	&intel_pmc_group,
	NULL
};

static int pmc_create_punit_device(void)
{
	struct mfd_cell punit = {
		.name = PUNIT_DEVICE_NAME,
		.resources = pmcdev.punit_res,
		.num_resources = pmcdev.punit_res_count,
	};

	if (!pmcdev.punit_res_count)
		return 0;

	return devm_mfd_add_devices(pmcdev.dev, PLATFORM_DEVID_AUTO, &punit, 1,
				    NULL, 0, NULL);
}

static int pmc_create_tco_device(void)
{
	struct itco_wdt_platform_data tco_info = {
		.name = "Apollo Lake SoC",
		.version = 5,
		.no_reboot_priv = &pmcdev,
		.update_no_reboot_bit = update_no_reboot_bit,
	};
	struct mfd_cell tco = {
		.name = TCO_DEVICE_NAME,
		.ignore_resource_conflicts = true,
		.platform_data = &tco_info,
		.pdata_size = sizeof(tco_info),
		.resources = pmcdev.tco_res,
		.num_resources = ARRAY_SIZE(pmcdev.tco_res),
	};

	if (!pmcdev.tco_res[0].start)
		return 0;

	return devm_mfd_add_devices(pmcdev.dev, PLATFORM_DEVID_AUTO, &tco, 1,
				    NULL, 0, NULL);
}

static int pmc_create_telemetry_device(void)
{
	struct resource telem_res[] = {
		DEFINE_RES_MEM(TELEM_PUNIT_SSRAM_OFFSET, TELEM_SSRAM_SIZE),
		DEFINE_RES_MEM(TELEM_PMC_SSRAM_OFFSET, TELEM_SSRAM_SIZE),
	};
	struct mfd_cell telem  = {
		.name = TELEMETRY_DEVICE_NAME,
		.resources = telem_res,
		.num_resources = ARRAY_SIZE(telem_res),
	};

	if (!pmcdev.telem_base)
		return 0;

	return devm_mfd_add_devices(pmcdev.dev, PLATFORM_DEVID_AUTO, &telem, 1,
				    pmcdev.telem_base, 0, NULL);
}

static int pmc_create_devices(void)
{
	int ret;

	/* If we have ACPI based watchdog use that instead */
	if (!acpi_has_watchdog()) {
		ret = pmc_create_tco_device();
		if (ret) {
			dev_err(pmcdev.dev, "Failed to add tco platform device\n");
			return ret;
		}
	}

	ret = pmc_create_punit_device();
	if (ret) {
		dev_err(pmcdev.dev, "Failed to add punit platform device\n");
		return ret;
	}

	ret = pmc_create_telemetry_device();
	if (ret)
		dev_warn(pmcdev.dev, "Failed to add telemetry platform device\n");

	return ret;
}

static int pmc_plat_get_res(struct platform_device *pdev,
			    struct intel_scu_ipc_pdata *pdata)
{
	struct resource *res, *punit_res = pmcdev.punit_res;
	struct resource *tco_res = pmcdev.tco_res;
	void __iomem *addr;
	int size;

	res = platform_get_resource(pdev, IORESOURCE_IO,
				    PLAT_RESOURCE_ACPI_IO_INDEX);
	if (!res) {
		dev_err(&pdev->dev, "Failed to get IO resource\n");
		return -ENXIO;

	}
	tco_res[0].flags = IORESOURCE_IO;
	tco_res[0].start = res->start + TCO_BASE_OFFSET;
	tco_res[0].end = tco_res[0].start + TCO_REGS_SIZE - 1;
	tco_res[1].flags = IORESOURCE_IO;
	tco_res[1].start = res->start + SMI_EN_OFFSET;
	tco_res[1].end = tco_res[1].start + SMI_EN_SIZE - 1;
	dev_dbg(&pdev->dev, "IO: %pR\n", res);

	pmcdev.punit_res_count = 0;

	/* This is index 0 to cover BIOS data register */
	res = platform_get_resource(pdev, IORESOURCE_MEM,
				    PLAT_RESOURCE_BIOS_DATA_INDEX);
	if (!res) {
		dev_err(&pdev->dev, "Failed to get res of P-unit BIOS data\n");
		return -ENXIO;
	}
	punit_res[pmcdev.punit_res_count++] = *res;
	dev_dbg(&pdev->dev, "P-unit BIOS data: %pR\n", res);

	/* This is index 1 to cover BIOS interface register */
	res = platform_get_resource(pdev, IORESOURCE_MEM,
				    PLAT_RESOURCE_BIOS_IFACE_INDEX);
	if (!res) {
		dev_err(&pdev->dev, "Failed to get res of P-unit BIOS iface\n");
		return -ENXIO;
	}
	punit_res[pmcdev.punit_res_count++] = *res;
	dev_dbg(&pdev->dev, "P-unit BIOS interface: %pR\n", res);

	/* This is index 2 to cover ISP data register, optional */
	res = platform_get_resource(pdev, IORESOURCE_MEM,
				    PLAT_RESOURCE_ISP_DATA_INDEX);
	if (res) {
		punit_res[pmcdev.punit_res_count++] = *res;
		dev_dbg(&pdev->dev, "P-unit ISP data: %pR\n", res);
	}

	/* This is index 3 to cover ISP interface register, optional */
	res = platform_get_resource(pdev, IORESOURCE_MEM,
				    PLAT_RESOURCE_ISP_IFACE_INDEX);
	if (res) {
		punit_res[pmcdev.punit_res_count++] = *res;
		dev_dbg(&pdev->dev, "P-unit ISP interface: %pR\n", res);
	}

	/* This is index 4 to cover GTD data register, optional */
	res = platform_get_resource(pdev, IORESOURCE_MEM,
				    PLAT_RESOURCE_GTD_DATA_INDEX);
	if (res) {
		punit_res[pmcdev.punit_res_count++] = *res;
		dev_dbg(&pdev->dev, "P-unit GTD data: %pR\n", res);
	}

	/* This is index 5 to cover GTD interface register, optional */
	res = platform_get_resource(pdev, IORESOURCE_MEM,
				    PLAT_RESOURCE_GTD_IFACE_INDEX);
	if (res) {
		punit_res[pmcdev.punit_res_count++] = *res;
		dev_dbg(&pdev->dev, "P-unit GTD interface: %pR\n", res);
	}

	res = platform_get_resource(pdev, IORESOURCE_MEM,
				    PLAT_RESOURCE_IPC_INDEX);
	if (!res) {
		dev_err(&pdev->dev, "Failed to get IPC resource\n");
		return -ENXIO;
	}
	size = PLAT_RESOURCE_IPC_SIZE + PLAT_RESOURCE_GCR_SIZE;
	res->end = res->start + size - 1;

	addr = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(addr))
		return PTR_ERR(addr);

	pdata->ipc_regs = addr;

	pmcdev.gcr_mem_base = addr + PLAT_RESOURCE_GCR_OFFSET;
	dev_dbg(&pdev->dev, "IPC: %pR\n", res);

	res = platform_get_resource(pdev, IORESOURCE_MEM,
				    PLAT_RESOURCE_TELEM_SSRAM_INDEX);
	if (!res) {
		dev_err(&pdev->dev, "Failed to get telemetry SSRAM resource\n");
	} else {
		dev_dbg(&pdev->dev, "Telemetry SSRAM: %pR\n", res);
		pmcdev.telem_base = res;
	}

	return 0;
}

/**
 * intel_pmc_s0ix_counter_read() - Read S0ix residency.
 * @data: Out param that contains current S0ix residency count.
 *
 * Return: an error code or 0 on success.
 */
int intel_pmc_s0ix_counter_read(u64 *data)
{
	u64 deep, shlw;

	if (!pmcdev.gcr_mem_base)
		return -EACCES;

	deep = gcr_data_readq(PMC_GCR_TELEM_DEEP_S0IX_REG);
	shlw = gcr_data_readq(PMC_GCR_TELEM_SHLW_S0IX_REG);

	*data = S0IX_RESIDENCY_IN_USECS(deep, shlw);

	return 0;
}
EXPORT_SYMBOL_GPL(intel_pmc_s0ix_counter_read);

static const struct acpi_device_id intel_pmc_acpi_ids[] = {
	{ "INT34D2", 0},
	{ }
};
MODULE_DEVICE_TABLE(acpi, intel_pmc_acpi_ids);

static int intel_pmc_probe(struct platform_device *pdev)
{
	struct intel_scu_ipc_pdata pdata;
	struct intel_scu_ipc_dev *scu;
	int ret;

	memset(&pdata, 0, sizeof(pdata));
	pdata.irq = platform_get_irq(pdev, 0);
	if (pdata.irq < 0)
		return -EINVAL;

	pmcdev.dev = &pdev->dev;
	spin_lock_init(&pmcdev.gcr_lock);

	ret = pmc_plat_get_res(pdev, &pdata);
	if (ret) {
		dev_err(&pdev->dev, "Failed to request resource\n");
		return ret;
	}

	scu = intel_scu_ipc_probe(&pdev->dev, &pdata);
	if (IS_ERR(scu))
		return PTR_ERR(scu);

	platform_set_drvdata(pdev, scu);

	ret = pmc_create_devices();
	if (ret) {
		dev_err(&pdev->dev, "Failed to create pmc devices\n");
		goto err_ipc;
	}

	return 0;

err_ipc:
	intel_scu_ipc_remove(scu);

	return ret;
}

static int intel_pmc_remove(struct platform_device *pdev)
{
	intel_scu_ipc_remove(platform_get_drvdata(pdev));
	pmcdev.dev = NULL;
	return 0;
}

static struct platform_driver intel_pmc_driver = {
	.remove = intel_pmc_remove,
	.probe = intel_pmc_probe,
	.driver = {
		.name = "intel_pmc_bxt",
		.acpi_match_table = ACPI_PTR(intel_pmc_acpi_ids),
		.dev_groups = intel_pmc_groups,
	},
};

static int __init intel_pmc_init(void)
{
	return platform_driver_register(&intel_pmc_driver);
}

static void __exit intel_pmc_exit(void)
{
	platform_driver_unregister(&intel_pmc_driver);
}

MODULE_AUTHOR("Zha Qipeng <qipeng.zha@intel.com>");
MODULE_DESCRIPTION("Intel Broxton PMC driver");
MODULE_LICENSE("GPL v2");

/* Some modules are dependent on this, so init earlier */
fs_initcall(intel_pmc_init);
module_exit(intel_pmc_exit);
