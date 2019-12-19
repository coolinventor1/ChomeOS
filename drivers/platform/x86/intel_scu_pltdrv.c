// SPDX-License-Identifier: GPL-2.0
/*
 * Platform driver for the Intel SCU.
 *
 * Copyright (C) 2019, Intel Corporation
 * Authors : Divya Sasidharan <divya.s.sasidharan@intel.com>
 *	     Mika Westerberg <mika.westerberg@linux.intel.com>
 *	     Rajmohan Mani <rajmohan.mani@intel.com>
 */

#include <linux/acpi.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include <asm/intel_scu_ipc.h>

static int intel_scu_platform_probe(struct platform_device *pdev)
{
	struct intel_scu_ipc_pdata pdata;
	struct intel_scu_ipc_dev *scu;

	memset(&pdata, 0, sizeof(pdata));

	pdata.irq = platform_get_irq(pdev, 0);
	pdata.ipc_regs = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(pdata.ipc_regs))
		return PTR_ERR(pdata.ipc_regs);

	scu = intel_scu_ipc_probe(&pdev->dev, &pdata);
	if (IS_ERR(scu))
		return PTR_ERR(scu);

	platform_set_drvdata(pdev, scu);
	return 0;
}

static int intel_scu_platform_remove(struct platform_device *pdev)
{
	intel_scu_ipc_remove(platform_get_drvdata(pdev));
	return 0;
}

static const struct acpi_device_id intel_scu_acpi_ids[] = {
	{ "INTC1026" },
	{}
};
MODULE_DEVICE_TABLE(acpi, intel_scu_acpi_ids);

static struct platform_driver intel_scu_platform_driver = {
	.probe = intel_scu_platform_probe,
	.remove = intel_scu_platform_remove,
	.driver = {
		.name = "intel_scu",
		.acpi_match_table = intel_scu_acpi_ids,
	},
};

module_platform_driver(intel_scu_platform_driver);

MODULE_AUTHOR("Divya Sasidharan <divya.s.sasidharan@intel.com>");
MODULE_AUTHOR("Mika Westerberg <mika.westerberg@linux.intel.com");
MODULE_AUTHOR("Rajmohan Mani <rajmohan.mani@intel.com>");
MODULE_DESCRIPTION("Intel SCU platform driver");
MODULE_LICENSE("GPL v2");
