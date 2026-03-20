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
 * Buffer / size / timeout
 * --------------------------------------------------------------------------
 */
#define SPI_RX_BUF_SIZE			(10 * SZ_1K)
#define SPI_TX_BUF_SIZE			(6 * SZ_1K)

/* --------------------------------------------------------------------------
 * SPI
 * --------------------------------------------------------------------------
 */
#define DMA_TRANSFER_MAX_CHUNK	4			/* number of chunks */
#define DMA_TRANSFER_MAX_LEN	(4 * SZ_1K)	/* length of a chunk */

#define SPI_ACK					0xA3
#define SPI_CLK					4			/* follow by clk list */
#define SPI_READ				0x83
#define SPI_WRITE				0x82
#define SPI_WRITE_SLAVE0		0x87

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

	/* transfer buffer */
	u8 *spi_tx;
	u8 *spi_rx;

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

static int ili_spi_write_then_read_split(struct ilitek_ts_data *ilits, struct spi_device *spi,
		const void *txbuf, unsigned int n_tx,
		void *rxbuf, unsigned int n_rx)
{
	int status = -1, duplex_len = 0;
	int xfercnt = 0, xferlen = 0, xferloop = 0;
	int offset = 0;
	u8 cmd = 0;
	struct spi_message message;
	struct spi_transfer xfer[DMA_TRANSFER_MAX_CHUNK];

	if (n_rx > SPI_RX_BUF_SIZE) {
		ILI_ERR("Rx length is greater than spi local buf, abort\n");
		status = -ENOMEM;
		goto out;
	}

	spi_message_init(&message);
	memset(xfer, 0, sizeof(xfer));
	memset(ilits->spi_tx, 0x0, SPI_TX_BUF_SIZE);
	memset(ilits->spi_rx, 0x0, SPI_RX_BUF_SIZE);

	if ((n_tx > 0) && (n_rx > 0))
		cmd = SPI_READ;
	else
		cmd = SPI_WRITE;

	switch (cmd) {
	case SPI_WRITE:
		if (n_tx % DMA_TRANSFER_MAX_LEN)
			xferloop = (n_tx / DMA_TRANSFER_MAX_LEN) + 1;
		else
			xferloop = n_tx / DMA_TRANSFER_MAX_LEN;

		if (xferloop > DMA_TRANSFER_MAX_CHUNK) {
			ILI_ERR("xferloop = %d > %d\n", xferloop, DMA_TRANSFER_MAX_CHUNK);
			status = -EINVAL;
			break;
		}

		xferlen = n_tx;
		memcpy(ilits->spi_tx, (u8 *)txbuf, xferlen);

		for (xfercnt = 0; xfercnt < xferloop; xfercnt++) {
			if (xferlen > DMA_TRANSFER_MAX_LEN)
				xferlen = DMA_TRANSFER_MAX_LEN;

			xfer[xfercnt].len = xferlen;
			xfer[xfercnt].tx_buf = ilits->spi_tx + xfercnt * DMA_TRANSFER_MAX_LEN;
			spi_message_add_tail(&xfer[xfercnt], &message);
			xferlen = n_tx - (xfercnt+1) * DMA_TRANSFER_MAX_LEN;
		}
		status = spi_sync(spi, &message);
		break;
	case SPI_READ:
		if (n_tx > DMA_TRANSFER_MAX_LEN) {
			ILI_ERR("Tx length must be lower than dma length (%d).\n",
				DMA_TRANSFER_MAX_LEN);
			status = -EINVAL;
			break;
		}

		memcpy(ilits->spi_tx, txbuf, n_tx);
		duplex_len = n_tx + n_rx + offset;

		if (duplex_len % DMA_TRANSFER_MAX_LEN)
			xferloop = (duplex_len / DMA_TRANSFER_MAX_LEN) + 1;
		else
			xferloop = duplex_len / DMA_TRANSFER_MAX_LEN;

		if (xferloop > DMA_TRANSFER_MAX_CHUNK) {
			ILI_ERR("xferloop = %d > %d\n", xferloop, DMA_TRANSFER_MAX_CHUNK);
			status = -EINVAL;
			break;
		}

		xferlen = duplex_len;
		for (xfercnt = 0; xfercnt < xferloop; xfercnt++) {
			if (xferlen > DMA_TRANSFER_MAX_LEN)
				xferlen = DMA_TRANSFER_MAX_LEN;

			xfer[xfercnt].len = xferlen;
			xfer[xfercnt].tx_buf = ilits->spi_tx;
			xfer[xfercnt].rx_buf = ilits->spi_rx + xfercnt * DMA_TRANSFER_MAX_LEN;
			spi_message_add_tail(&xfer[xfercnt], &message);
			xferlen = duplex_len - (xfercnt + 1) * DMA_TRANSFER_MAX_LEN;
		}

		status = spi_sync(spi, &message);
		if (status == 0) {
			if (ilits->spi_rx[1] != SPI_ACK) {
				ILI_ERR("Do spi recovery: rxbuf[1] = 0x%x\n",
					ilits->spi_rx[1]);
				break;
			}

			memcpy((u8 *)rxbuf, ilits->spi_rx + offset + 1, n_rx);
		} else {
			ILI_ERR("spi read fail, status = %d\n", status);
		}
		break;
	default:
		ILI_INFO("Unknown command 0x%x\n", cmd);
		break;
	}

out:
	return status;
}

static int ili_spi_wrapper(struct ilitek_ts_data *ilits,
		u8 *txbuf, u32 wlen, u8 *rxbuf, u32 rlen, bool spi_irq, bool i2c_irq)
{
	int ret = 0;
	int mode = 0, index = 0;
	u8 wdata[128] = { 0 };

	if (wlen > 0) {
		if (!txbuf) {
			ILI_ERR("txbuf is null\n");
			return -ENOMEM;
		}

		/* 3 bytes data consist of length and header */
		if (((wlen + 4) > sizeof(wdata)) || (wlen > (UINT_MAX - 4))) {
			ILI_ERR("WARNING! wlen(%d) > wdata(%d), using wdata length to transfer\n",
				wlen,
				(int)sizeof(wdata));
			wlen = sizeof(wdata) - 4;
		}
	}

	if (rlen > 0) {
		if (!rxbuf) {
			ILI_ERR("rxbuf is null\n");
			return -ENOMEM;
		}
	}

	if (rlen > 0 && !wlen)
		mode = SPI_READ;
	else
		mode = SPI_WRITE;

	if (spi_irq) {
		ILI_ERR("no support spi irq\n");
		return -EINVAL;
	}

	switch (mode) {
	case SPI_WRITE:

		wdata[0] = SPI_WRITE;
			put_unaligned_be16(wlen, &wdata[1]);
			index = 3;

		memcpy(&wdata[index], txbuf, wlen);

		wlen += index;

		ILI_DBG("send cmd delay 2ms\n");
		mdelay(2);

		ret = ilits->spi_write_then_read(ilits, ilits->spi, wdata, wlen, txbuf, 0);

		if (ret < 0) {
			ILI_INFO("spi-wrapper write error\n");
			break;
		}

		/* Won't break if it needs to read data following with writing. */
		if (!rlen)
			break;

		if (spi_irq) {
			ILI_ERR("no support spi irq\n");
			return -EINVAL;
		}

		mdelay(2);
		wdata[0] = SPI_READ;
		ret = ilits->spi_write_then_read(ilits, ilits->spi, wdata, 1, rxbuf, rlen);
		if (ret < 0)
			ILI_ERR("spi-wrapper read error\n");

		break;
	case SPI_READ:
		if (spi_irq) {
			ILI_ERR("no support spi irq\n");
			return -EINVAL;
		}

		wdata[0] = SPI_READ;

		ret = ilits->spi_write_then_read(ilits, ilits->spi, wdata, 1, rxbuf, rlen);
		if (ret < 0)
			ILI_ERR("spi-wrapper read error\n");

		break;
	default:
		ILI_ERR("Unknown spi mode (%d)\n", mode);
		ret = -EINVAL;
		break;
	}

	if (spi_irq) {
		ILI_ERR("no support spi irq\n");
		return -EINVAL;
	}

	return ret;
}

static int ili_core_spi_setup(struct ilitek_ts_data *ilits, int num)
{
	u32 freq[] = {
		1000000, 2000000, 3000000, 4000000, 5000000,
		6000000, 7000000, 8000000, 9000000, 10000000,
		11000000, 12000000, 13000000, 14000000, 15000000,
	};

	if (num >= ARRAY_SIZE(freq)) {
		ILI_ERR("Invalid clk freq, set default clk freq\n");
		num = 7;
	}

	ILI_INFO("spi clock = %d\n", freq[num]);

	ilits->spi->mode = SPI_MODE_0;
	ilits->spi->bits_per_word = 8;
	ilits->spi->max_speed_hz = freq[num];

	if (spi_setup(ilits->spi) < 0) {
		ILI_ERR("Failed to setup spi device\n");
		return -ENODEV;
	}

	ILI_INFO("name = %s, bus_num = %d,cs = %d, mode = %d, speed = %d\n",
			ilits->spi->modalias,
			ilits->spi->master->bus_num,
			ilits->spi->chip_select,
			ilits->spi->mode,
			ilits->spi->max_speed_hz);

	return 0;
}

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

	ilits->spi_tx = devm_kzalloc(ilits->dev, SPI_TX_BUF_SIZE, GFP_KERNEL);
	if (!ilits->spi_tx)
		return -ENOMEM;

	ilits->spi_rx = devm_kzalloc(ilits->dev, SPI_RX_BUF_SIZE, GFP_KERNEL);
	if (!ilits->spi_rx)
		return -ENOMEM;

	ilits->wrapper = ili_spi_wrapper;
	ilits->spi_write_then_read = ili_spi_write_then_read_split;

	ret = ili_core_spi_setup(ilits, SPI_CLK);
	if (ret < 0)
		return ret;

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
