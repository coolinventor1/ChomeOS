#include <linux/device.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/init.h>

#include <linux/interrupt.h>
#include <linux/gpio.h>

#include <linux/i2c.h>

#include <linux/hid.h>
#include <linux/string.h>
#include "EV620_i2c.h"

#include <linux/platform_device.h>
#include <linux/iio/iio.h>
#include <linux/iio/sysfs.h>
#include <linux/iio/buffer.h>
#include <hid-sensor-trigger.h>

#define DRIVER_AUTHOR   "Eddie.lee <eddie.lee@egisvision.com>"
#define DRIVER_DESC     "EV610 HID HPD Sensor"

#define HID_PHY_DEV     "EV610 HPD Sensor (I2C)"

#define CHANNEL_SCAN_INDEX_PRESENCE 0

struct ev610_state {
        struct hid_sensor_hub_callbacks callbacks;
        struct hid_sensor_common common_attributes;
        struct hid_sensor_hub_attribute_info ev610_attr;
        u32 human_presence;
};

static const u32 ev610_sensitivity_addresses[] = {
        HID_USAGE_SENSOR_HUMAN_PRESENCE,
        HID_USAGE_SENSOR_DATA_PRESENCE,
};

/* Channel definitions */
static const struct iio_chan_spec ev610_channels[] = {
        {
                .type = IIO_PROXIMITY,
                .info_mask_separate = BIT(IIO_CHAN_INFO_RAW),
                .info_mask_shared_by_type = BIT(IIO_CHAN_INFO_OFFSET) |
                BIT(IIO_CHAN_INFO_SCALE) |
                BIT(IIO_CHAN_INFO_SAMP_FREQ) |
                BIT(IIO_CHAN_INFO_HYSTERESIS),
                .scan_index = CHANNEL_SCAN_INDEX_PRESENCE,
		.scan_type.sign = 's',
		.scan_type.realbits = 8,
		.scan_type.storagebits = 32,
        }
};

/* Callback handler to send event after all samples are received and captured */
static int ev610_proc_event(struct hid_sensor_hub_device *hsdev,
                                unsigned usage_id,
                                void *priv)
{
	int ret = 0;

	printk("%s Enter\n", __func__);

	return ret;
}

/* Capture samples in local storage */
static int ev610_capture_sample(struct hid_sensor_hub_device *hsdev,
                                unsigned usage_id,
                                size_t raw_len, char *raw_data,
                                void *priv)
{
	int ret = 0;

	printk("%s Enter\n", __func__);

	return ret;
}

/* Channel write_raw handler */
static int ev610_write_raw(struct iio_dev *indio_dev,
                               struct iio_chan_spec const *chan,
                               int val,
                               int val2,
                               long mask)
{
        int ret = 0;

	printk("%s Enter\n", __func__);

        return ret;
}

/* Channel read_raw handler */
static int ev610_read_raw(struct iio_dev *indio_dev,
                              struct iio_chan_spec const *chan,
                              int *val, int *val2,
                              long mask)
{
        int ret = 0;

	printk("%s Enter\n", __func__);

        return ret;
}

static const struct iio_info ev610_info = {
        .read_raw = &ev610_read_raw,
        .write_raw = &ev610_write_raw,
};

static const struct platform_device_id ev610_hpd_ids[] = {
        {
                /* Format: HID-SENSOR-usage_id_in_hex_lowercase */
                .name = "HID-SENSOR-200011",
        },
        { /* sentinel */ }
};
MODULE_DEVICE_TABLE(platform, ev610_hpd_ids);

/* Function to initialize the processing for usage id */
static int ev610_hpd_probe(struct platform_device *pdev)
{
	int ret = 0;
	struct iio_dev *indio_dev;
	struct ev610_state *ev610_state;
	struct hid_sensor_hub_device *hsdev = pdev->dev.platform_data;

	printk("%s Enter name: %s\n", __func__, pdev->name);	
	printk("%s Enter Vendor ID: 0x%04X, Product ID: 0x%04X\n", __func__, hsdev->vendor_id, hsdev->product_id);
	printk("%s Enter usage: 0x%04X\n", __func__, hsdev->usage);

	indio_dev = devm_iio_device_alloc(&pdev->dev, sizeof(struct ev610_state));
	platform_set_drvdata(pdev, indio_dev);

	ev610_state = iio_priv(indio_dev);
	ev610_state->common_attributes.hsdev = hsdev;
	ev610_state->common_attributes.pdev = pdev;
#if 1 
	ret = hid_sensor_parse_common_attributes(hsdev, hsdev->usage,
			&ev610_state->common_attributes, NULL, 0);
#else
	ret = hid_sensor_parse_common_attributes(hsdev, HID_USAGE_SENSOR_PROX,
			&ev610_state->common_attributes);
#endif
	if (ret) {
		dev_err(&pdev->dev, "failed to setup common attributes\n");
		return ret;
	}

	indio_dev->channels = devm_kmemdup(&pdev->dev, ev610_channels, sizeof(ev610_channels), GFP_KERNEL);
	if (!indio_dev->channels) {
		dev_err(&pdev->dev, "failed to duplicate channels\n");
		return -ENOMEM;
	}

	ret = sensor_hub_input_get_attribute_info(hsdev, HID_INPUT_REPORT,
                        hsdev->usage,
                        HID_USAGE_SENSOR_HUMAN_PRESENCE,
                        &ev610_state->ev610_attr);
	printk("%s attrib: 0x%04X, report id: %X, index: %d, size: %4X\n", __func__, 
			ev610_state->ev610_attr.attrib_id, 
			ev610_state->ev610_attr.report_id,
			ev610_state->ev610_attr.index,	
			ev610_state->ev610_attr.size);

	indio_dev->num_channels = ARRAY_SIZE(ev610_channels);
	indio_dev->name = "Egis";
	indio_dev->info = &ev610_info;
	indio_dev->modes = INDIO_DIRECT_MODE;

	atomic_set(&ev610_state->common_attributes.data_ready, 0);

	ret = hid_sensor_setup_trigger(indio_dev, "Egis", &ev610_state->common_attributes);

	ret = iio_device_register(indio_dev);
	if (ret) {
		dev_err(&pdev->dev, "device register failed\n");
		goto error_remove_trigger;
	}

	ev610_state->callbacks.send_event = ev610_proc_event;
	ev610_state->callbacks.capture_sample = ev610_capture_sample;
	ev610_state->callbacks.pdev = pdev;
	ret = sensor_hub_register_callback(hsdev, hsdev->usage, &ev610_state->callbacks);
	if (ret < 0) {
		dev_err(&pdev->dev, "callback reg failed\n");
		goto error_iio_unreg;
	}

	return ret;

error_iio_unreg:
	iio_device_unregister(indio_dev);
error_remove_trigger:
	hid_sensor_remove_trigger(indio_dev, &ev610_state->common_attributes);

	return ret;
}

/* Function to deinitialize the processing for usage id */
static int ev610_hpd_remove(struct platform_device *pdev)
{
	int ret = 0;
	struct hid_sensor_hub_device *hsdev = pdev->dev.platform_data;
	struct iio_dev *indio_dev = platform_get_drvdata(pdev);
	struct ev610_state *ev610_state = iio_priv(indio_dev);

	printk("%s Enter\n", __func__);

	sensor_hub_remove_callback(hsdev, hsdev->usage);
	iio_device_unregister(indio_dev);
	hid_sensor_remove_trigger(indio_dev, &ev610_state->common_attributes);

	return ret;
}

static struct platform_driver ev610_hpd_platform_driver = {
        .id_table = ev610_hpd_ids,
        .driver = {
                .name   = KBUILD_MODNAME,
//		.pm     = &hid_sensor_pm_ops,
        },
        .probe          = ev610_hpd_probe,
        .remove         = ev610_hpd_remove,
};
module_platform_driver(ev610_hpd_platform_driver);

/****************************************************************************/
/* Module licensing/description block.                                      */
/****************************************************************************/
MODULE_LICENSE("GPL");
MODULE_AUTHOR(DRIVER_AUTHOR);
MODULE_DESCRIPTION(DRIVER_DESC);
MODULE_IMPORT_NS(IIO_HID);
