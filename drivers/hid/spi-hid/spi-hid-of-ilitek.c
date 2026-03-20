// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * ILITEK Touch IC driver
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */
#include <asm/unaligned.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/gpio.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>

#include "spi-hid.h"

/* --------------------------------------------------------------------------
 * Generic states / switches
 * --------------------------------------------------------------------------
 */
#define DISABLE				0
#define ENABLE				1

/* --------------------------------------------------------------------------
 * Logging
 * --------------------------------------------------------------------------
 */
#define ILI_INFO(fmt, arg...)                                                  \
	({ pr_info("ILITEK[INFO]: (%s, %d): " fmt, __func__, __LINE__, ##arg); })

#define ILI_ERR(fmt, arg...)                                                   \
	({ pr_err("ILITEK[ERR]: (%s, %d): " fmt, __func__, __LINE__, ##arg); })

#define ILI_DBG(fmt, arg...)                                                   \
	do {                                                                   \
		if (debug_en)                                                  \
			pr_info("ILITEK: (%s, %d): " fmt, __func__, __LINE__,  \
				##arg);                                        \
	} while (0)

struct ilitek_ts_data {
	struct spi_device *spi;
	struct device *dev;

	/* ops */
	int (*spi_write_then_read)(struct ilitek_ts_data *ilits,
		struct spi_device *spi, const void *txbuf, unsigned int n_tx,
		void *rxbuf, unsigned int n_rx);
	int (*wrapper)(struct ilitek_ts_data *ilits, u8 *wdata, u32 wlen,
		u8 *rdata, u32 rlen, bool spi_irq, bool i2c_irq);
	int (*ice_mode_ctrl)(struct ilitek_ts_data *ilits, bool enable,
		bool mcu, int mode);
	int (*ili_fw_upgrade_handler)(struct ilitek_ts_data *ilits, void *data);
};

struct spi_hid_of_ilitek_config {
	struct spihid_ops ops;

	struct spi_hid_conf property_conf;
	u32 post_power_on_delay_ms;
	u32 minimal_reset_delay_ms;
	struct gpio_desc *reset_gpio;
	struct regulator *supply;
	bool supply_enabled;

	struct ilitek_ts_data ilits;
};

bool debug_en = DISABLE;

static void ili_dev_remove(void *data)
{
	struct ilitek_ts_data *ilits = data;

	if (!ilits)
		return;

	ILI_INFO("Remove TP device\n");
}

static int ilitek_plat_dev_init(struct ilitek_ts_data *ilits, struct spi_device *spi)
{
	int ret;

	if (!spi)
		return -ENODEV;

	ilits->spi = spi;
	ilits->dev = &spi->dev;


	ret = devm_add_action_or_reset(ilits->dev,
			ili_dev_remove,
			ilits);
	if (ret)
		ILI_ERR("Failed to add action for releasing device resources\n");

	return 0;
}

static int spi_hid_of_ilitek_populate_config(struct spi_hid_of_ilitek_config *conf,
				      struct device *dev)
{
	int ret;
	u32 val;

	ret = device_property_read_u32(dev, "input-report-header-address",
									&val);
	if (ret) {
		dev_err(dev, "Input report header address not provided.");
		return -ENODEV;
	}
	conf->property_conf.input_report_header_address = val;

	ret = device_property_read_u32(dev, "input-report-body-address", &val);
	if (ret) {
		dev_err(dev, "Input report body address not provided.");
		return -ENODEV;
	}
	conf->property_conf.input_report_body_address = val;

	ret = device_property_read_u32(dev, "output-report-address", &val);
	if (ret) {
		dev_err(dev, "Output report address not provided.");
		return -ENODEV;
	}
	conf->property_conf.output_report_address = val;

	ret = device_property_read_u32(dev, "read-opcode", &val);
	if (ret) {
		dev_err(dev, "Read opcode not provided.");
		return -ENODEV;
	}
	conf->property_conf.read_opcode = val;

	ret = device_property_read_u32(dev, "write-opcode", &val);
	if (ret) {
		dev_err(dev, "Write opcode not provided.");
		return -ENODEV;
	}
	conf->property_conf.write_opcode = val;

	ret = device_property_read_u32(dev, "post-power-on-delay-ms", &val);
	if (ret) {
		dev_err(dev, "post-power-on-delay-ms not provided, using 10.");
		val = 10;
	}
	conf->post_power_on_delay_ms = val;

	ret = device_property_read_u32(dev, "minimal-reset-delay-ms", &val);
	if (ret) {
		dev_err(dev, "minimal-reset-delay-ms not provided, using 100.");
		val = 100;
	}
	conf->minimal_reset_delay_ms = val;

	/* FIXME: not reading hid-over-spi-flags, multi-SPI not supported */

	conf->supply = devm_regulator_get_optional(dev, "vdd");
	if (IS_ERR(conf->supply)) {
		if (PTR_ERR(conf->supply) == -ENODEV) {
			/* No regulator found; assume the power supply is always on. */
			conf->supply = NULL;
			conf->supply_enabled = true;
			dev_info(dev, "No vdd regulator, assume always powered.\n");
		} else {
			dev_err(dev, "Failed to get regulator: %ld\n",
					PTR_ERR(conf->supply));
			return PTR_ERR(conf->supply);
		}
	} else {
		conf->supply_enabled = false;
	}

	conf->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_LOW);
	if (IS_ERR(conf->reset_gpio)) {
		dev_err(dev, "%s: error getting reset GPIO.", __func__);
		return PTR_ERR(conf->reset_gpio);
	}

	return 0;
}

static int spi_hid_of_ilitek_power_down(struct spihid_ops *ops)
{
	struct spi_hid_of_ilitek_config *conf = container_of(ops,
						      struct spi_hid_of_ilitek_config,
						      ops);
	int ret;

	if (!conf->supply_enabled)
		return 0;

	if (conf->supply) {
		ret = regulator_disable(conf->supply);
		if (ret == 0)
			conf->supply_enabled = false;
		return ret;
	}
	return 0;
}

static int spi_hid_of_ilitek_power_up(struct spihid_ops *ops)
{
	struct spi_hid_of_ilitek_config *conf = container_of(ops,
						      struct spi_hid_of_ilitek_config,
						      ops);
	int ret;

	if (conf->supply_enabled)
		return 0;

	ret = regulator_enable(conf->supply);

	if (ret == 0)
		conf->supply_enabled = true;

	usleep_range(1000 * conf->post_power_on_delay_ms,
			1000 * (conf->post_power_on_delay_ms + 1));

	return ret;
}

static int ilitek_device_reset_request(struct spihid_ops *ops)
{
	struct spi_hid_of_ilitek_config *conf =
					container_of(ops, struct spi_hid_of_ilitek_config, ops);
	struct ilitek_ts_data *ilits = &conf->ilits;
	struct device *dev = &ilits->spi->dev;
	struct spi_transfer transfer;
	struct spi_message message;
	u8 buf[8] = { 0 };
	int ret = 0;

	buf[0] = (conf->property_conf.write_opcode);
	put_unaligned_be24(conf->property_conf.output_report_address, &buf[1]);
	buf[4] = 0xFF;

	memset(&transfer, 0, sizeof(transfer));
	transfer.tx_buf = buf;
	transfer.len = sizeof(buf);

	spi_message_init_with_transfers(&message, &transfer, 1);

	ret = spi_sync(ilits->spi, &message);
	if (ret)
		dev_err(dev, "%s: failed to transfer\n", __func__);

	return ret;
}

static int spi_hid_of_ilitek_assert_reset(struct spihid_ops *ops)
{
	struct spi_hid_of_ilitek_config *conf =
			container_of(ops, struct spi_hid_of_ilitek_config, ops);

	gpiod_set_value(conf->reset_gpio, 0);
	return 0;
}

static int spi_hid_of_ilitek_deassert_reset(struct spihid_ops *ops)
{
	struct spi_hid_of_ilitek_config *conf =
			container_of(ops, struct spi_hid_of_ilitek_config, ops);
	struct ilitek_ts_data *ilits = &conf->ilits;
	int ret = 0;

	if (ilits->ili_fw_upgrade_handler(ilits, NULL) < 0)
		ILI_ERR("Upgrade firmware fail");

	ret = ilitek_device_reset_request(ops);
	if (ret) {
		ILI_ERR("Call ilitek_device_reset_request fail\n");
		return ret;
	}

	return 0;
}

static int spi_hid_of_ilitek_custom_init(struct spihid_ops *ops)
{
	int ret;
	struct spi_hid_of_ilitek_config *conf = container_of(ops,
							struct spi_hid_of_ilitek_config,
							ops);
	struct ilitek_ts_data *ilits = &conf->ilits;

	ret = ilitek_plat_dev_init(ilits, ilits->spi);
	if (ret < 0) {
		ILI_ERR("Ilitek spi plat probe error, remove registered resources\n");
		return ret;
	}

	return 0;
}

static void spi_hid_of_ilitek_sleep_minimal_reset_delay(struct spihid_ops *ops)
{
	struct spi_hid_of_ilitek_config *conf = container_of(ops,
						      struct spi_hid_of_ilitek_config,
						      ops);

	usleep_range(1000 * conf->minimal_reset_delay_ms,
			1000 * (conf->minimal_reset_delay_ms + 1));
}

static int spi_hid_of_ilitek_probe(struct spi_device *spi)
{
	struct spi_hid_of_ilitek_config *conf;
	struct device *dev = &spi->dev;
	u32 quirks = 0;
	int ret;

	conf = devm_kzalloc(dev, sizeof(*conf), GFP_KERNEL);
	if (!conf)
		return -ENOMEM;

	conf->ilits.spi = spi;

	conf->ops.power_up = spi_hid_of_ilitek_power_up;
	conf->ops.power_down = spi_hid_of_ilitek_power_down;
	conf->ops.assert_reset = spi_hid_of_ilitek_assert_reset;
	conf->ops.deassert_reset = spi_hid_of_ilitek_deassert_reset;
	conf->ops.sleep_minimal_reset_delay =
		spi_hid_of_ilitek_sleep_minimal_reset_delay;
	conf->ops.custom_init = spi_hid_of_ilitek_custom_init;

	ret = spi_hid_of_ilitek_populate_config(conf, dev);
	if (ret) {
		dev_err(dev, "%s: unable to populate config data.\n", __func__);
		return ret;
	}

	quirks |= SPI_HID_QUIRK_TRANSFER_DELAY;

	ret = spi_hid_core_probe(spi, &conf->ops, &conf->property_conf, quirks);
	if (ret < 0) {
		ILI_ERR("HID SPI platform probe failed\n");
		return ret;
	}

	return 0;
}

static const struct of_device_id ilitek_spi_hid_of_match[] = {
	{ .compatible = "ilitek,ili79900a" },
	{ },
};
MODULE_DEVICE_TABLE(of, ilitek_spi_hid_of_match);

static struct spi_driver ilitek_spi_hid_ts_driver = {
	.driver = {
		.name	= "spi_hid_of_ilitek",
		.owner	= THIS_MODULE,
		.pm	= &spi_hid_core_pm,
		.of_match_table = of_match_ptr(ilitek_spi_hid_of_match),
		.probe_type = PROBE_PREFER_ASYNCHRONOUS,
	},
	.probe		= spi_hid_of_ilitek_probe,
	.remove		= spi_hid_core_remove,
};

module_spi_driver(ilitek_spi_hid_ts_driver);

MODULE_AUTHOR("Ilitek Inc.");
MODULE_DESCRIPTION("Ilitek spi-hid touchscreen driver");
MODULE_LICENSE("GPL");
