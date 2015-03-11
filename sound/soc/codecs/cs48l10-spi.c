/*
 * CS48L10 SPI driver
 *
 * Copyright 2010 Cirrus Logic, Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 */

#include <linux/init.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/spi/spi.h>

#include "cs48l10.h"

#define CS48L10_SPI_PREBOOT_FREQ	2000000
#define CS48L10_SPI_BOOT_FREQ		2000000
#define CS48L10_SPI_RUNTIME_FREQ	4000000

#define CS48L10_WRITE_CMD		0x80
#define CS48L10_READ_CMD		0x81

static inline struct spi_device *cs48l10_to_spi(struct cs48l10 *cs48l10)
{
	return to_spi_device(cs48l10->dev);
}

static int cs48l10_spi_read_word(struct cs48l10 *cs48l10, u32 *val)
{
	struct spi_device *spi = cs48l10_to_spi(cs48l10);
	u8 stx = CS48L10_READ_CMD;
	int ret;

	ret = spi_write_then_read(spi, &stx, sizeof(stx), val, sizeof(*val));
	if (ret < 0) {
		dev_err(cs48l10->dev, "SPI transfer failed: %d\n", ret);
		return ret;
	}

	return 0;
}

static int cs48l10_spi_write_word(struct cs48l10 *cs48l10, const u32 *val)
{
	struct spi_device *spi = cs48l10_to_spi(cs48l10);
	u8 xfer[sizeof(*val) + 1];
	int ret;

	xfer[0] = CS48L10_WRITE_CMD;
	memcpy(&xfer[1], val, sizeof(*val));
	ret = spi_write(spi, xfer, sizeof(xfer));
	if (ret < 0) {
		dev_err(cs48l10->dev, "SPI transfer failed: %d\n", ret);
		return ret;
	}

	return 0;
}

static void cs48l10_spi_set_state(struct cs48l10 *cs48l10,
				  enum cs48l10_state state)
{
	struct spi_device *spi = cs48l10_to_spi(cs48l10);

	switch (state) {
	case CS48L10_PREBOOT:
		spi->max_speed_hz = CS48L10_SPI_PREBOOT_FREQ;
		break;
	case CS48L10_BOOT:
		spi->max_speed_hz = CS48L10_SPI_BOOT_FREQ;
		break;
	case CS48L10_RUNTIME:
		spi->max_speed_hz = CS48L10_SPI_RUNTIME_FREQ;
		break;
	default:
		dev_err(cs48l10->dev, "Invalid state: %u\n", state);
		break;
	}
}

static const struct cs48l10_ops cs48l10_spi_ops = {
	.read_word = cs48l10_spi_read_word,
	.write_word = cs48l10_spi_write_word,
	.set_state = cs48l10_spi_set_state,
};

static int cs48l10_spi_probe(struct spi_device *spi)
{
	return cs48l10_probe(&spi->dev, &cs48l10_spi_ops);
}

static int cs48l10_spi_remove(struct spi_device *spi)
{
	cs48l10_remove(&spi->dev);
	return 0;
}

static const struct spi_device_id cs48l10_spi_id[] = {
	{ "cs48l10", },
	{ },
};
MODULE_DEVICE_TABLE(spi, cs48l10_spi_id);

static const struct of_device_id cs48l10_of_match[] = {
	{ .compatible = "cirrus,cs48l10", },
	{ }
};
MODULE_DEVICE_TABLE(of, cs48l10_of_match);

static struct spi_driver cs48l10_spi_driver = {
	.probe = cs48l10_spi_probe,
	.remove = cs48l10_spi_remove,
	.id_table = cs48l10_spi_id,
	.driver = {
		.name = "cs48l10",
		.of_match_table = cs48l10_of_match,
	},
};
module_spi_driver(cs48l10_spi_driver);

MODULE_DESCRIPTION("Cirrus Logic CS48L10 DSP driver - SPI");
MODULE_AUTHOR("Andrew Bresticker <abrestic@chromium.org>");
MODULE_LICENSE("GPL v2");
