/*
 * CS48L10 I2C driver
 *
 * Copyright 2010 Cirrus Logic, Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 */

#include <linux/i2c.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/module.h>

#include "cs48l10.h"

static inline struct i2c_client *cs48l10_to_i2c(struct cs48l10 *cs48l10)
{
	return to_i2c_client(cs48l10->dev);
}

static int cs48l10_i2c_read_word(struct cs48l10 *cs48l10, u32 *val)
{
	struct i2c_client *i2c = cs48l10_to_i2c(cs48l10);
	int ret;

	ret = i2c_master_recv(i2c, (char *)val, sizeof(*val));
	if (ret < 0) {
		dev_err(cs48l10->dev, "I2C transfer failed: %d\n", ret);
		return ret;
	}

	return 0;
}

static int cs48l10_i2c_write_word(struct cs48l10 *cs48l10, const u32 *val)
{
	struct i2c_client *i2c = cs48l10_to_i2c(cs48l10);
	int ret;

	ret = i2c_master_send(i2c, (const char *)val, sizeof(*val));
	if (ret < 0) {
		dev_err(cs48l10->dev, "I2C transfer failed: %d\n", ret);
		return ret;
	}

	return 0;
}

static void cs48l10_i2c_set_state(struct cs48l10 *cs48l10,
				  enum cs48l10_state state)
{
}

static const struct cs48l10_ops cs48l10_i2c_ops = {
	.read_word = cs48l10_i2c_read_word,
	.write_word = cs48l10_i2c_write_word,
	.set_state = cs48l10_i2c_set_state,
};

static int cs48l10_i2c_probe(struct i2c_client *i2c,
			     const struct i2c_device_id *id)
{
	return cs48l10_probe(&i2c->dev, &cs48l10_i2c_ops);
}

static int cs48l10_i2c_remove(struct i2c_client *i2c)
{
	cs48l10_remove(&i2c->dev);
	return 0;
}

static const struct i2c_device_id cs48l10_i2c_id[] = {
	{ "cs48l10", },
	{ }
};
MODULE_DEVICE_TABLE(i2c, cs48l10_i2c_id);

static const struct of_device_id cs48l10_of_match[] = {
	{ .compatible = "cirrus,cs48l10", },
	{ }
};
MODULE_DEVICE_TABLE(of, cs48l10_of_match);

static struct i2c_driver cs48l10_i2c_driver = {
	.probe = cs48l10_i2c_probe,
	.remove = cs48l10_i2c_remove,
	.id_table = cs48l10_i2c_id,
	.driver = {
		.name = "cs48l10",
		.of_match_table = cs48l10_of_match,
	},
};
module_i2c_driver(cs48l10_i2c_driver);

MODULE_DESCRIPTION("Cirrus Logic CS48L10 DSP driver - I2C");
MODULE_AUTHOR("Andrew Bresticker <abrestic@chromium.org>");
MODULE_LICENSE("GPL v2");
