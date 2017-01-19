/*
 * cros_ec_tbsw - LPC access to the Chrome OS Embedded Controller
 *
 * Copyright (C) 2012-2015 Google, Inc
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * This driver uses the Chrome OS EC byte-level message-based protocol for
 * communicating the keyboard state (which keys are pressed) from a keyboard EC
 * to the AP over some bus (such as i2c, lpc, spi).  The EC does debouncing,
 * but everything else (including deghosting) is done here.  The main
 * motivation for this is to keep the EC firmware as simple as possible, since
 * it cannot be easily upgraded and EC flash/IRAM space is relatively
 * expensive.
 */

#include <linux/acpi.h>
#include <linux/dmi.h>
#include <linux/input.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/printk.h>

#define DRV_NAME "cros_ec_tbsw"
#define ACPI_DRV_NAME "GOOG0006"

/* True if ACPI device is present */
static bool cros_ec_tbsw_acpi_device_found;

static int cros_ec_tbsw_query_switch(struct acpi_device *adev,
				     struct input_dev *idev)
{
	unsigned long long state;
	acpi_status status;

	status = acpi_evaluate_integer(adev->handle, "_TBL", NULL, &state);
	if (ACPI_FAILURE(status))
		return -ENODEV;

	/* input layer checks if event is redundant */
	input_report_switch(idev, SW_TABLET_MODE, state);
	input_sync(idev);

	return 0;
}

static void cros_ec_tbsw_acpi_notify(acpi_handle device, u32 value, void *data)
{
	struct input_dev *idev = data;
	struct acpi_device *adev = ACPI_COMPANION(idev->dev.parent);

	cros_ec_tbsw_query_switch(adev, idev);
}

static int cros_ec_tbsw_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct acpi_device *adev = ACPI_COMPANION(dev);
	struct input_dev *idev;
	acpi_status status;
	const char *phys;
	int ret;

	phys = devm_kasprintf(dev, GFP_KERNEL, "%s/input0",
			      acpi_device_hid(adev));
	if (!phys)
		return -ENOMEM;

	idev = devm_input_allocate_device(dev);
	if (!idev)
		return -ENOMEM;

	idev->name = acpi_device_name(adev);
	idev->phys = phys;
	__set_bit(EV_REP, idev->evbit);

	idev->id.bustype = BUS_VIRTUAL;
	idev->id.version = 1;
	idev->id.product = 0;
	idev->dev.parent = dev;

	input_set_capability(idev, EV_SW, SW_TABLET_MODE);
	ret = cros_ec_tbsw_query_switch(adev, idev);
	if (ret) {
		dev_err(dev, "cannot query switches\n");
		return ret;
	}

	ret = input_register_device(idev);
	if (ret) {
		dev_err(dev, "cannot register input device\n");
		return ret;
	}
	cros_ec_tbsw_query_switch(adev, idev);
	/*
	 * If we have a companion ACPI device connect a notify handler to
	 * process tablet events.
	 */
	if (adev) {
		status = acpi_install_notify_handler(adev->handle,
				ACPI_ALL_NOTIFY,
				cros_ec_tbsw_acpi_notify, idev);
		if (ACPI_FAILURE(status))
			dev_warn(dev, "Failed to register notifier %08x\n",
				 status);
	}
	return 0;
}

static int cros_ec_tbsw_remove(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct acpi_device *adev = ACPI_COMPANION(dev);

	if (adev)
		acpi_remove_notify_handler(adev->handle, ACPI_SYSTEM_NOTIFY,
					   cros_ec_tbsw_acpi_notify);

	return 0;
}

static const struct acpi_device_id cros_ec_tbsw_acpi_device_ids[] = {
	{ ACPI_DRV_NAME, 0 },
	{ }
};
MODULE_DEVICE_TABLE(acpi, cros_ec_tbsw_acpi_device_ids);

static struct dmi_system_id cros_ec_tbsw_dmi_table[] __initdata = {
	{
		.matches = {
			DMI_MATCH(DMI_BIOS_VENDOR, "coreboot"),
			DMI_MATCH(DMI_BIOS_VERSION, "Google_"),
		},
	},
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(dmi, cros_ec_tbsw_dmi_table);

static struct platform_driver cros_ec_tbsw_driver = {
	.driver = {
		.name = DRV_NAME,
		.acpi_match_table = cros_ec_tbsw_acpi_device_ids,
	},
	.probe = cros_ec_tbsw_probe,
	.remove = cros_ec_tbsw_remove,
};

static struct platform_device cros_ec_tbsw_device = {
	.name = DRV_NAME
};

static acpi_status cros_ec_tbsw_parse_device(acpi_handle handle, u32 level,
					    void *context, void **retval)
{
	*(bool *)context = true;
	return AE_CTRL_TERMINATE;
}

static int __init cros_ec_tbsw_init(void)
{
	int ret;
	acpi_status status;

	if (!dmi_check_system(cros_ec_tbsw_dmi_table)) {
		pr_err(DRV_NAME ": unsupported system.\n");
		return -ENODEV;
	}

	/* Register the driver */
	ret = platform_driver_register(&cros_ec_tbsw_driver);
	if (ret) {
		pr_err(DRV_NAME ": can't register driver: %d\n", ret);
		return ret;
	}

	status = acpi_get_devices(ACPI_DRV_NAME, cros_ec_tbsw_parse_device,
				  &cros_ec_tbsw_acpi_device_found, NULL);
	if (ACPI_FAILURE(status))
		pr_warn(DRV_NAME ": Looking for %s failed\n", ACPI_DRV_NAME);

	if (!cros_ec_tbsw_acpi_device_found) {
		/* Register the device, and it'll get hooked up automatically */
		ret = platform_device_register(&cros_ec_tbsw_device);
		if (ret) {
			pr_err(DRV_NAME ": can't register device: %d\n", ret);
			platform_driver_unregister(&cros_ec_tbsw_driver);
		}
	}

	return ret;
}

static void __exit cros_ec_tbsw_exit(void)
{
	if (!cros_ec_tbsw_acpi_device_found)
		platform_device_unregister(&cros_ec_tbsw_device);
	platform_driver_unregister(&cros_ec_tbsw_driver);
}

module_init(cros_ec_tbsw_init);
module_exit(cros_ec_tbsw_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("ChromeOS EC LPC driver");
