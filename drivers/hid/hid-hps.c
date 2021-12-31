// SPDX-License-Identifier: GPL-2.0
/*
 * HID driver for the anti-snooping sensor (HPS).
 *
 * The driver exposes HPS as a HID device, although currently no input or output
 * reports are supported. Instead, the driver only controls the power state of
 * the sensor, keeping it on only while userspace holds a reference to the HPS
 * HID device.
 *
 * Copyright 2022 Google LLC.
 */

#include <linux/acpi.h>
#include <linux/hid.h>
#include <linux/i2c.h>
//#include <linux/input/mt.h>
#include <linux/module.h>
#include <linux/gpio/consumer.h>

// TODO: Remove
#include "../gpio/gpiolib.h"

#include "hid-ids.h"

#define HPS_ACPI_ID	"GOOG0020"

struct hps_drvdata {
	struct i2c_client *client;
	struct hid_device *hdev;
	
	struct gpio_desc *enable_gpio;
};

static const char hps_hid_desc[] = {
	0x06, 0x20, 0x00,  /* Usage Page (Biometric) */
        0x09, 0x11,        /* Usage (BiometricHumanPresence) */
	/* Note: no input or output reports currently defined. */
};

static void hps_power_on(struct hps_drvdata *hps)
{
	pr_err("%s\n", __func__);
	if (!IS_ERR_OR_NULL(hps->enable_gpio)) {
		gpiod_set_value_cansleep(hps->enable_gpio, 1);
	}
}

static void hps_power_off(struct hps_drvdata *hps)
{
	pr_err("%s\n", __func__);
	if (!IS_ERR_OR_NULL(hps->enable_gpio)) {
		gpiod_set_value_cansleep(hps->enable_gpio, 0);
	}
}


static int hps_ll_start(struct hid_device *hdev)
{
	/* No-op. */
	pr_err("%s\n", __func__);
	return 0;
}

static void hps_ll_stop(struct hid_device *hdev)
{
	/* No-op. */
	pr_err("%s\n", __func__);
}

static int hps_ll_open(struct hid_device *hdev)
{
	/*
	 * HID will only call open() and close() for the first and last clients
	 * respectively, so we don't need a refcount here.
	 */
	pr_err("%s\n", __func__);
	//struct hps_drvdata *hps = hdev->driver_data;
	hps_power_on(hdev->driver_data);
	return 0;
}

static void hps_ll_close(struct hid_device *hdev)
{
	pr_err("%s\n", __func__);
	//struct hps_drvdata *hps = hdev->driver_data;
	//if (!IS_ERR_OR_NULL(hps->enable_gpio)) {
	//	gpiod_set_value_cansleep(ts->enable_gpio, 0);
	//}
	hps_power_off(hdev->driver_data);
}

static int hps_ll_parse(struct hid_device *hdev)
{
	pr_err("%s\n", __func__);
	return hid_parse_report(hdev, hps_hid_desc, sizeof(hps_hid_desc));
}

static int hps_ll_raw_request(struct hid_device *hdev,
			      unsigned char reportnum, u8 *buf,
			      size_t count, unsigned char report_type,
			      int reqtype)
{
	pr_err("%s\n", __func__);
	/* No operations are currently supported. */
	return -ENODEV;
}

static struct hid_ll_driver hps_ll_driver = {
	.parse = hps_ll_parse,
	.start = hps_ll_start,
	.stop = hps_ll_stop,
	.open = hps_ll_open,
	.close = hps_ll_close,
	.raw_request = hps_ll_raw_request,
};

static int hps_i2c_probe(struct i2c_client *client,
			 const struct i2c_device_id *id)
{
	struct hps_drvdata *hps;
	struct hid_device *hdev;
	int ret = 0;

	pr_err("hid hps_i2c_probe: %x\n", client->addr);

	hps = devm_kzalloc(&client->dev, sizeof(struct hps_drvdata), GFP_KERNEL);
	if (!hps)
		return -ENOMEM;

	hps->client = client;
	hps->enable_gpio = devm_gpiod_get(&client->dev, "enable", GPIOD_OUT_HIGH);
	if (IS_ERR(hps->enable_gpio)) {
		ret = PTR_ERR(hps->enable_gpio);
		dev_err(&client->dev, "failed to get enable gpio: %d\n", ret);
		return ret;
	} else {
		pr_err("hid hps_i2c_probe: [%s] [%s]\n", hps->enable_gpio->label, hps->enable_gpio->name);
	}

	// TODO: error = devm_add_action(&client->dev, elants_i2c_power_off, ts);

	hdev = hid_allocate_device();
	if (IS_ERR(hdev))
		return PTR_ERR(hdev);

	strncpy(hdev->name, "HPS", sizeof(hdev->name));
	snprintf(hdev->phys, sizeof(hdev->phys), "%s:%d", client->adapter->name,
		 client->addr);
	/* TODO: Read serial number */
	hdev->ll_driver = &hps_ll_driver;
	hdev->bus = BUS_I2C;
	hdev->vendor = USB_VENDOR_ID_GOOGLE;
	hdev->driver_data = hps;

	ret = hid_add_device(hdev);
	if (ret) {
		hid_err(hdev, "%s: failed adding hid device\n", __func__);
		goto hid_add_device_fail;
	}

	hps->hdev = hdev;
	pr_err("hid hps_i2c_probe: allocated hid device\n");

	hps_power_off(hps);
	return ret;

hid_add_device_fail:
	hid_destroy_device(hdev);
	return ret;
}

static int hps_i2c_remove(struct i2c_client *client)
{
	struct hps_drvdata *hps = i2c_get_clientdata(client);
	pr_err("%s\n", __func__);
	if (hps->hdev) {
		hid_destroy_device(hps->hdev);
		hps->hdev = NULL;
	}
	return 0;
}

static int __maybe_unused hps_suspend(struct device *dev)
{
	/* TODO: Turn power off */
	pr_err("%s\n", __func__);
	return 0;
}

static int __maybe_unused hps_resume(struct device *dev)
{
	/* TODO: Turn power on */
	pr_err("%s\n", __func__);
	return 0;
}

static const struct dev_pm_ops hps_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(hps_suspend, hps_resume)
};

static const struct i2c_device_id hps_i2c_id[] = {
	{ "hps", 0 },
	{ }
};
MODULE_DEVICE_TABLE(i2c, hps_i2c_id);

#ifdef CONFIG_ACPI
static const struct acpi_device_id hps_acpi_id[] = {
	{ HPS_ACPI_ID, 0 },
	{ }
};
MODULE_DEVICE_TABLE(acpi, hps_acpi_id);
#endif

static struct i2c_driver hps_i2c_driver = {
	.probe = hps_i2c_probe,
	.remove = hps_i2c_remove,
	.id_table = hps_i2c_id,
	.driver = {
		.name = "hps",
		.pm = &hps_pm_ops,
		.acpi_match_table = ACPI_PTR(hps_acpi_id),
	},
};
module_i2c_driver(hps_i2c_driver);

MODULE_ALIAS("acpi:" HPS_ACPI_ID);
MODULE_AUTHOR("Sami Kyöstilä");
MODULE_DESCRIPTION("Driver for HPS");
MODULE_LICENSE("GPL");
