/*
 * Copyright (c) 2014 Intel Corporation
 *
 * Driver for Semtech's SX9311 capacitive proximity/button solution.
 * Datasheet available at
 * <http://www.semtech.com/images/datasheet/sx9311.pdf>.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License version 2 as published by
 * the Free Software Foundation.
 */

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/irq.h>
#include <linux/acpi.h>
#include <linux/gpio/consumer.h>
#include <linux/regmap.h>
#include <linux/pm.h>
#include <linux/delay.h>

#include <linux/iio/iio.h>
#include <linux/iio/buffer.h>
#include <linux/iio/sysfs.h>
#include <linux/iio/events.h>
#include <linux/iio/trigger.h>
#include <linux/iio/triggered_buffer.h>
#include <linux/iio/trigger_consumer.h>

#define SX9311_DRIVER_NAME		"sx9311"
#define SX9311_IRQ_NAME			"sx9311_event"

#define SX9311_GPIO_INT			"interrupt"

/* Register definitions. */
#define SX9311_IRQSTAT_REG    	0x00
#define SX9311_STAT0_REG    	0x01
#define SX9311_STAT1_REG    	0x02
#define SX9311_IRQ_MSK_REG		0x03
#define SX9311_IRQFUNC_REG		0x04

#define SX9311_CPS_CTRL0_REG    0x10
#define SX9311_CPS_CTRL1_REG    0x11
#define SX9311_CPS_CTRL2_REG    0x12
#define SX9311_CPS_CTRL3_REG    0x13
#define SX9311_CPS_CTRL4_REG    0x14
#define SX9311_CPS_CTRL5_REG    0x15
#define SX9311_CPS_CTRL6_REG    0x16
#define SX9311_CPS_CTRL7_REG    0x17
#define SX9311_CPS_CTRL8_REG    0x18
#define SX9311_CPS_CTRL9_REG	0x19
#define SX9311_CPS_CTRL10_REG	0x1A
#define SX9311_CPS_CTRL11_REG	0x1B
#define SX9311_CPS_CTRL12_REG	0x1C
#define SX9311_CPS_CTRL13_REG	0x1D
#define SX9311_CPS_CTRL14_REG	0x1E
#define SX9311_CPS_CTRL15_REG	0x1F
#define SX9311_CPS_CTRL16_REG	0x20
#define SX9311_CPS_CTRL17_REG	0x21
#define SX9311_CPS_CTRL18_REG	0x22
#define SX9311_CPS_CTRL19_REG	0x23
#define SX9311_SAR_CTRL0_REG	0x2A
#define SX9311_SAR_CTRL1_REG	0x2B
#define SX9311_SAR_CTRL2_REG	0x2C
/*      Sensor Readback */
#define SX9311_CPSRD          	0x30
#define SX9311_USEMSB         	0x31
#define SX9311_USELSB         	0x32
#define SX9311_AVGMSB         	0x33
#define SX9311_AVGLSB         	0x34
#define SX9311_DIFFMSB        	0x35
#define SX9311_DIFFLSB        	0x36
#define SX9311_OFFSETMSB		0x37
#define SX9311_OFFSETLSB		0x38
#define SX9311_SARMSB			0x39
#define SX9311_SARLSB			0x3A

#define SX9311_WHOAMI_REG		0x42
#define SX9311_SOFTRESET_REG  	0x7F

/* Write this to REG_RESET to do a soft reset. */
#define SX9311_SOFT_RESET_CMD	0xde

#define SX9311_SCAN_PERIOD_MASK		GENMASK(6, 4)
#define SX9311_SCAN_PERIOD_SHIFT	4

/*
 * These serve for identifying IRQ source in the IRQ_SRC register, and
 * also for masking the IRQs in the IRQ_MSK register.
 */
#define SX9311_CLOSE_IRQ		BIT(6)
#define SX9311_FAR_IRQ			BIT(5)
#define SX9311_CONVDONE_IRQ		BIT(3)

#define SX9311_PROXSTAT_SHIFT		4
#define SX9311_COMPSTAT_MASK		GENMASK(3, 0)

#define SX9311_NUM_CHANNELS		4
#define SX9311_CHAN_MASK		GENMASK(SX9311_NUM_CHANNELS - 1, 0)

struct sx9311_data {
	struct mutex mutex;
	struct i2c_client *client;
	struct iio_trigger *trig;
	struct regmap *regmap;
	/*
	 * Last reading of the proximity status for each channel.  We
	 * only send an event to user space when this changes.
	 */
	bool prox_stat[SX9311_NUM_CHANNELS];
	bool event_enabled[SX9311_NUM_CHANNELS];
	bool trigger_enabled;
	u16 *buffer;
	/* Remember enabled channels and sample rate during suspend. */
	unsigned int suspend_ctrl0;
	struct completion completion;
	int data_rdy_users, close_far_users;
	int channel_users[SX9311_NUM_CHANNELS];
};

static const struct iio_event_spec sx9311_events[] = {
	{
		.type = IIO_EV_TYPE_THRESH,
		.dir = IIO_EV_DIR_EITHER,
		.mask_separate = BIT(IIO_EV_INFO_ENABLE),
	},
};

#define SX9311_CHANNEL(idx)					\
	{							\
		.type = IIO_PROXIMITY,				\
		.info_mask_separate = BIT(IIO_CHAN_INFO_RAW),	\
		.info_mask_shared_by_all = BIT(IIO_CHAN_INFO_SAMP_FREQ), \
		.indexed = 1,					\
		.channel = idx,					\
		.event_spec = sx9311_events,			\
		.num_event_specs = ARRAY_SIZE(sx9311_events),	\
		.scan_index = idx,				\
		.scan_type = {					\
			.sign = 'u',				\
			.realbits = 16,				\
			.storagebits = 16,			\
			.shift = 0,				\
		},						\
	}

static const struct iio_chan_spec sx9311_channels[] = {
	SX9311_CHANNEL(0),
	SX9311_CHANNEL(1),
	SX9311_CHANNEL(2),
	SX9311_CHANNEL(3),
	IIO_CHAN_SOFT_TIMESTAMP(4),
};

static const struct {
	int val;
	int val2;
} sx9311_samp_freq_table[] = {
	{66, 666666},
	{33, 333333},
	{22, 222222},
	{16, 666666},
	{11, 111111},
	{8, 111111},
	{5, 0},
	{2, 222222},
	{1, 500000},
	{1, 500000},
	{1, 500000},
	{1, 500000},
	{1, 500000},
	{1, 500000},
};

static const unsigned int sx9311_scan_period_table[] = {
	0, 15, 30, 45, 60, 90, 120, 200, 400, 600, 800, 1000, 2000, 3000, 4000, 5000,
};

static const struct regmap_range sx9311_writable_reg_ranges[] = {
	regmap_reg_range(SX9311_IRQ_MSK_REG, SX9311_IRQFUNC_REG),
	regmap_reg_range(SX9311_CPS_CTRL0_REG, SX9311_CPS_CTRL19_REG),
	regmap_reg_range(SX9311_SAR_CTRL0_REG, SX9311_SAR_CTRL2_REG),
	regmap_reg_range(SX9311_CPSRD, SX9311_CPSRD),
	regmap_reg_range(SX9311_OFFSETMSB, SX9311_OFFSETLSB),
	regmap_reg_range(SX9311_SOFTRESET_REG, SX9311_SOFTRESET_REG),
};

static const struct regmap_access_table sx9311_writeable_regs = {
	.yes_ranges = sx9311_writable_reg_ranges,
	.n_yes_ranges = ARRAY_SIZE(sx9311_writable_reg_ranges),
};

/*
 * All allocated registers are readable, so we just list unallocated
 * ones.
 */
static const struct regmap_range sx9311_non_readable_reg_ranges[] = {
	regmap_reg_range(SX9311_IRQFUNC_REG + 1, SX9311_CPS_CTRL0_REG - 1),
	regmap_reg_range(SX9311_CPS_CTRL19_REG + 1, SX9311_SAR_CTRL0_REG - 1),
	regmap_reg_range(SX9311_SAR_CTRL2_REG + 1, SX9311_CPSRD - 1),
	regmap_reg_range(SX9311_SARLSB + 1, SX9311_WHOAMI_REG - 1),
	regmap_reg_range(SX9311_WHOAMI_REG + 1, SX9311_SOFTRESET_REG - 1),
};

static const struct regmap_access_table sx9311_readable_regs = {
	.no_ranges = sx9311_non_readable_reg_ranges,
	.n_no_ranges = ARRAY_SIZE(sx9311_non_readable_reg_ranges),
};

static const struct regmap_range sx9311_volatile_reg_ranges[] = {
	regmap_reg_range(SX9311_IRQSTAT_REG, SX9311_STAT1_REG),
	regmap_reg_range(SX9311_USEMSB, SX9311_SARLSB),
	regmap_reg_range(SX9311_SOFTRESET_REG, SX9311_SOFTRESET_REG),
};

static const struct regmap_access_table sx9311_volatile_regs = {
	.yes_ranges = sx9311_volatile_reg_ranges,
	.n_yes_ranges = ARRAY_SIZE(sx9311_volatile_reg_ranges),
};

static const struct regmap_config sx9311_regmap_config = {
	.reg_bits = 8,
	.val_bits = 8,

	.max_register = SX9311_SOFTRESET_REG,
	.cache_type = REGCACHE_RBTREE,

	.wr_table = &sx9311_writeable_regs,
	.rd_table = &sx9311_readable_regs,
	.volatile_table = &sx9311_volatile_regs,
};

static int sx9311_inc_users(struct sx9311_data *data, int *counter,
			    unsigned int reg, unsigned int bitmask)
{
	(*counter)++;
	if (*counter != 1)
		/* Bit is already active, nothing to do. */
		return 0;

	return regmap_update_bits(data->regmap, reg, bitmask, bitmask);
}

static int sx9311_dec_users(struct sx9311_data *data, int *counter,
			    unsigned int reg, unsigned int bitmask)
{
	(*counter)--;
	if (*counter != 0)
		/* There are more users, do not deactivate. */
		return 0;

	return regmap_update_bits(data->regmap, reg, bitmask, 0);
}

static int sx9311_inc_chan_users(struct sx9311_data *data, int chan)
{
	return sx9311_inc_users(data, &data->channel_users[chan],
				SX9311_CPS_CTRL0_REG, BIT(chan));
}

static int sx9311_dec_chan_users(struct sx9311_data *data, int chan)
{
	return sx9311_dec_users(data, &data->channel_users[chan],
				SX9311_CPS_CTRL0_REG, BIT(chan));
}

static int sx9311_inc_data_rdy_users(struct sx9311_data *data)
{
	return sx9311_inc_users(data, &data->data_rdy_users,
				SX9311_IRQ_MSK_REG, SX9311_CONVDONE_IRQ);
}

static int sx9311_dec_data_rdy_users(struct sx9311_data *data)
{
	return sx9311_dec_users(data, &data->data_rdy_users,
				SX9311_IRQ_MSK_REG, SX9311_CONVDONE_IRQ);
}

static int sx9311_inc_close_far_users(struct sx9311_data *data)
{
	return sx9311_inc_users(data, &data->close_far_users,
				SX9311_IRQ_MSK_REG,
				SX9311_CLOSE_IRQ | SX9311_FAR_IRQ);
}

static int sx9311_dec_close_far_users(struct sx9311_data *data)
{
	return sx9311_dec_users(data, &data->close_far_users,
				SX9311_IRQ_MSK_REG,
				SX9311_CLOSE_IRQ | SX9311_FAR_IRQ);
}

static int sx9311_read_prox_data(struct sx9311_data *data,
				 const struct iio_chan_spec *chan,
				 int *val)
{
	int ret;
	__be16 regval;

	ret = regmap_write(data->regmap, SX9311_CPSRD, chan->channel);
	if (ret < 0)
		return ret;

	ret = regmap_bulk_read(data->regmap, SX9311_USEMSB, &regval, 2);
	if (ret < 0)
		return ret;

	*val = be16_to_cpu(regval);

	return IIO_VAL_INT;
}

/*
 * If we have no interrupt support, we have to wait for a scan period
 * after enabling a channel to get a result.
 */
static int sx9311_wait_for_sample(struct sx9311_data *data)
{
	int ret;
	unsigned int val;

	ret = regmap_read(data->regmap, SX9311_CPS_CTRL0_REG, &val);
	if (ret < 0)
		return ret;

	val = (val & SX9311_SCAN_PERIOD_MASK) >> SX9311_SCAN_PERIOD_SHIFT;

	msleep(sx9311_scan_period_table[val]);

	return 0;
}

static int sx9311_read_proximity(struct sx9311_data *data,
				 const struct iio_chan_spec *chan,
				 int *val)
{
	int ret;

	mutex_lock(&data->mutex);

	ret = sx9311_inc_chan_users(data, chan->channel);
	if (ret < 0)
		goto out;

	ret = sx9311_inc_data_rdy_users(data);
	if (ret < 0)
		goto out_dec_chan;

	mutex_unlock(&data->mutex);

	if (data->client->irq > 0)
		ret = wait_for_completion_interruptible(&data->completion);
	else
		ret = sx9311_wait_for_sample(data);

	mutex_lock(&data->mutex);

	if (ret < 0)
		goto out_dec_data_rdy;

	ret = sx9311_read_prox_data(data, chan, val);
	if (ret < 0)
		goto out_dec_data_rdy;

	ret = sx9311_dec_data_rdy_users(data);
	if (ret < 0)
		goto out_dec_chan;

	ret = sx9311_dec_chan_users(data, chan->channel);
	if (ret < 0)
		goto out;

	ret = IIO_VAL_INT;

	goto out;

out_dec_data_rdy:
	sx9311_dec_data_rdy_users(data);
out_dec_chan:
	sx9311_dec_chan_users(data, chan->channel);
out:
	mutex_unlock(&data->mutex);
	reinit_completion(&data->completion);

	return ret;
}

static int sx9311_read_samp_freq(struct sx9311_data *data,
				 int *val, int *val2)
{
	int ret;
	unsigned int regval;

	mutex_lock(&data->mutex);
	ret = regmap_read(data->regmap, SX9311_CPS_CTRL0_REG, &regval);
	mutex_unlock(&data->mutex);

	if (ret < 0)
		return ret;

	regval = (regval & SX9311_SCAN_PERIOD_MASK) >> SX9311_SCAN_PERIOD_SHIFT;
	*val = sx9311_samp_freq_table[regval].val;
	*val2 = sx9311_samp_freq_table[regval].val2;

	return IIO_VAL_INT_PLUS_MICRO;
}

static int sx9311_read_raw(struct iio_dev *indio_dev,
			   const struct iio_chan_spec *chan,
			   int *val, int *val2, long mask)
{
	struct sx9311_data *data = iio_priv(indio_dev);
	int ret;

	switch (chan->type) {
	case IIO_PROXIMITY:
		switch (mask) {
		case IIO_CHAN_INFO_RAW:
			ret = iio_device_claim_direct_mode(indio_dev);
			if (ret)
				return ret;
			ret = sx9311_read_proximity(data, chan, val);
			iio_device_release_direct_mode(indio_dev);
			return ret;
		case IIO_CHAN_INFO_SAMP_FREQ:
			return sx9311_read_samp_freq(data, val, val2);
		default:
			return -EINVAL;
		}
	default:
		return -EINVAL;
	}
}

static int sx9311_set_samp_freq(struct sx9311_data *data,
				int val, int val2)
{
	int i, ret;

	for (i = 0; i < ARRAY_SIZE(sx9311_samp_freq_table); i++)
		if (val == sx9311_samp_freq_table[i].val &&
		    val2 == sx9311_samp_freq_table[i].val2)
			break;

	if (i == ARRAY_SIZE(sx9311_samp_freq_table))
		return -EINVAL;

	mutex_lock(&data->mutex);

	ret = regmap_update_bits(data->regmap, SX9311_CPS_CTRL0_REG,
				 SX9311_SCAN_PERIOD_MASK,
				 i << SX9311_SCAN_PERIOD_SHIFT);

	mutex_unlock(&data->mutex);

	return ret;
}

static int sx9311_write_raw(struct iio_dev *indio_dev,
			    const struct iio_chan_spec *chan,
			    int val, int val2, long mask)
{
	struct sx9311_data *data = iio_priv(indio_dev);

	switch (chan->type) {
	case IIO_PROXIMITY:
		switch (mask) {
		case IIO_CHAN_INFO_SAMP_FREQ:
			return sx9311_set_samp_freq(data, val, val2);
		default:
			return -EINVAL;
		}
	default:
		return -EINVAL;
	}
}

static irqreturn_t sx9311_irq_handler(int irq, void *private)
{
	struct iio_dev *indio_dev = private;
	struct sx9311_data *data = iio_priv(indio_dev);

	if (data->trigger_enabled)
		iio_trigger_poll(data->trig);

	/*
	 * Even if no event is enabled, we need to wake the thread to
	 * clear the interrupt state by reading SX9311_REG_IRQ_SRC.  It
	 * is not possible to do that here because regmap_read takes a
	 * mutex.
	 */
	return IRQ_WAKE_THREAD;
}

static void sx9311_push_events(struct iio_dev *indio_dev)
{
	int ret;
	unsigned int val, chan;
	struct sx9311_data *data = iio_priv(indio_dev);

	ret = regmap_read(data->regmap, SX9311_STAT0_REG, &val);
	if (ret < 0) {
		dev_err(&data->client->dev, "i2c transfer error in irq\n");
		return;
	}

	val >>= SX9311_PROXSTAT_SHIFT;
	for (chan = 0; chan < SX9311_NUM_CHANNELS; chan++) {
		int dir;
		u64 ev;
		bool new_prox = val & BIT(chan);

		if (!data->event_enabled[chan])
			continue;
		if (new_prox == data->prox_stat[chan])
			/* No change on this channel. */
			continue;

		dir = new_prox ? IIO_EV_DIR_FALLING : IIO_EV_DIR_RISING;
		ev = IIO_UNMOD_EVENT_CODE(IIO_PROXIMITY, chan,
					  IIO_EV_TYPE_THRESH, dir);
		iio_push_event(indio_dev, ev, iio_get_time_ns(indio_dev));
		data->prox_stat[chan] = new_prox;
	}
}

static irqreturn_t sx9311_irq_thread_handler(int irq, void *private)
{
	struct iio_dev *indio_dev = private;
	struct sx9311_data *data = iio_priv(indio_dev);
	int ret;
	unsigned int val;

	mutex_lock(&data->mutex);

	ret = regmap_read(data->regmap, SX9311_IRQSTAT_REG, &val);
	if (ret < 0) {
		dev_err(&data->client->dev, "i2c transfer error in irq\n");
		goto out;
	}

	if (val & (SX9311_CLOSE_IRQ | SX9311_FAR_IRQ))
		sx9311_push_events(indio_dev);

	if (val & SX9311_CONVDONE_IRQ)
		complete(&data->completion);

out:
	mutex_unlock(&data->mutex);

	return IRQ_HANDLED;
}

static int sx9311_read_event_config(struct iio_dev *indio_dev,
				    const struct iio_chan_spec *chan,
				    enum iio_event_type type,
				    enum iio_event_direction dir)
{
	struct sx9311_data *data = iio_priv(indio_dev);

	if (chan->type != IIO_PROXIMITY || type != IIO_EV_TYPE_THRESH ||
	    dir != IIO_EV_DIR_EITHER)
		return -EINVAL;

	return data->event_enabled[chan->channel];
}

static int sx9311_write_event_config(struct iio_dev *indio_dev,
				     const struct iio_chan_spec *chan,
				     enum iio_event_type type,
				     enum iio_event_direction dir,
				     int state)
{
	struct sx9311_data *data = iio_priv(indio_dev);
	int ret;

	if (chan->type != IIO_PROXIMITY || type != IIO_EV_TYPE_THRESH ||
	    dir != IIO_EV_DIR_EITHER)
		return -EINVAL;

	mutex_lock(&data->mutex);

	if (state == 1) {
		ret = sx9311_inc_chan_users(data, chan->channel);
		if (ret < 0)
			goto out_unlock;
		ret = sx9311_inc_close_far_users(data);
		if (ret < 0)
			goto out_undo_chan;
	} else {
		ret = sx9311_dec_chan_users(data, chan->channel);
		if (ret < 0)
			goto out_unlock;
		ret = sx9311_dec_close_far_users(data);
		if (ret < 0)
			goto out_undo_chan;
	}

	data->event_enabled[chan->channel] = state;
	goto out_unlock;

out_undo_chan:
	if (state == 1)
		sx9311_dec_chan_users(data, chan->channel);
	else
		sx9311_inc_chan_users(data, chan->channel);
out_unlock:
	mutex_unlock(&data->mutex);
	return ret;
}

static int sx9311_update_scan_mode(struct iio_dev *indio_dev,
				   const unsigned long *scan_mask)
{
	struct sx9311_data *data = iio_priv(indio_dev);

	mutex_lock(&data->mutex);
	kfree(data->buffer);
	data->buffer = kzalloc(indio_dev->scan_bytes, GFP_KERNEL);
	mutex_unlock(&data->mutex);

	if (data->buffer == NULL)
		return -ENOMEM;

	return 0;
}

static IIO_CONST_ATTR_SAMP_FREQ_AVAIL(
	"2.500000 3.333333 5 6.666666 8.333333 11.111111 16.666666 33.333333");

static struct attribute *sx9311_attributes[] = {
	&iio_const_attr_sampling_frequency_available.dev_attr.attr,
	NULL,
};

static const struct attribute_group sx9311_attribute_group = {
	.attrs = sx9311_attributes,
};

static const struct iio_info sx9311_info = {
	.attrs = &sx9311_attribute_group,
	.read_raw = &sx9311_read_raw,
	.write_raw = &sx9311_write_raw,
	.read_event_config = &sx9311_read_event_config,
	.write_event_config = &sx9311_write_event_config,
	.update_scan_mode = &sx9311_update_scan_mode,
};

static int sx9311_set_trigger_state(struct iio_trigger *trig,
				    bool state)
{
	struct iio_dev *indio_dev = iio_trigger_get_drvdata(trig);
	struct sx9311_data *data = iio_priv(indio_dev);
	int ret;

	mutex_lock(&data->mutex);

	if (state)
		ret = sx9311_inc_data_rdy_users(data);
	else
		ret = sx9311_dec_data_rdy_users(data);
	if (ret < 0)
		goto out;

	data->trigger_enabled = state;

out:
	mutex_unlock(&data->mutex);

	return ret;
}

static const struct iio_trigger_ops sx9311_trigger_ops = {
	.set_trigger_state = sx9311_set_trigger_state,
};

static irqreturn_t sx9311_trigger_handler(int irq, void *private)
{
	struct iio_poll_func *pf = private;
	struct iio_dev *indio_dev = pf->indio_dev;
	struct sx9311_data *data = iio_priv(indio_dev);
	int val, bit, ret, i = 0;

	mutex_lock(&data->mutex);

	for_each_set_bit(bit, indio_dev->active_scan_mask,
			 indio_dev->masklength) {
		ret = sx9311_read_prox_data(data, &indio_dev->channels[bit],
					    &val);
		if (ret < 0)
			goto out;

		data->buffer[i++] = val;
	}

	iio_push_to_buffers_with_timestamp(indio_dev, data->buffer,
					   iio_get_time_ns(indio_dev));

out:
	mutex_unlock(&data->mutex);

	iio_trigger_notify_done(indio_dev->trig);

	return IRQ_HANDLED;
}

static int sx9311_buffer_preenable(struct iio_dev *indio_dev)
{
	struct sx9311_data *data = iio_priv(indio_dev);
	int ret = 0, i;

	mutex_lock(&data->mutex);

	for (i = 0; i < SX9311_NUM_CHANNELS; i++)
		if (test_bit(i, indio_dev->active_scan_mask)) {
			ret = sx9311_inc_chan_users(data, i);
			if (ret)
				break;
		}

	if (ret)
		for (i = i - 1; i >= 0; i--)
			if (test_bit(i, indio_dev->active_scan_mask))
				sx9311_dec_chan_users(data, i);

	mutex_unlock(&data->mutex);

	return ret;
}

static int sx9311_buffer_predisable(struct iio_dev *indio_dev)
{
	struct sx9311_data *data = iio_priv(indio_dev);
	int ret = 0, i;

	iio_triggered_buffer_predisable(indio_dev);

	mutex_lock(&data->mutex);

	for (i = 0; i < SX9311_NUM_CHANNELS; i++)
		if (test_bit(i, indio_dev->active_scan_mask)) {
			ret = sx9311_dec_chan_users(data, i);
			if (ret)
				break;
		}

	if (ret)
		for (i = i - 1; i >= 0; i--)
			if (test_bit(i, indio_dev->active_scan_mask))
				sx9311_inc_chan_users(data, i);

	mutex_unlock(&data->mutex);

	return ret;
}

static const struct iio_buffer_setup_ops sx9311_buffer_setup_ops = {
	.preenable = sx9311_buffer_preenable,
	.postenable = iio_triggered_buffer_postenable,
	.predisable = sx9311_buffer_predisable,
};

struct sx9311_reg_default {
	u8 reg;
	u8 val;
};

static const struct sx9311_reg_default sx9311_default_regs[] = {
		{
			.reg = SX9311_IRQ_MSK_REG,
			.val = 0x60,
		},
		{
			.reg = SX9311_IRQFUNC_REG,
			.val = 0x00,
		},
		{
			.reg = SX9311_CPS_CTRL1_REG,
			.val = 0x00,
		},
		{
			.reg = SX9311_CPS_CTRL2_REG,
			.val = 0x04,
		},
		{
			.reg = SX9311_CPS_CTRL3_REG,
			.val = 0x0A,
		},
		{
			.reg = SX9311_CPS_CTRL4_REG,
			.val = 0x0D,
		},
		{
			.reg = SX9311_CPS_CTRL5_REG,
			.val = 0xC1,
		},
		{
			.reg = SX9311_CPS_CTRL6_REG,
			.val = 0x20,
		},
		{
			.reg = SX9311_CPS_CTRL7_REG,
			.val = 0x4C,
		},
		{
			.reg = SX9311_CPS_CTRL8_REG,
			.val = 0x7E,
		},
		{
			.reg = SX9311_CPS_CTRL9_REG,
			.val = 0x7D,
		},
		{
			.reg = SX9311_CPS_CTRL10_REG,
			.val = 0x00,
		},
		{
			.reg = SX9311_CPS_CTRL11_REG,
			.val = 0x00,
		},
		{
			.reg = SX9311_CPS_CTRL12_REG,
			.val = 0x00,
		},
		{
			.reg = SX9311_CPS_CTRL13_REG,
			.val = 0x00,
		},
		{
			.reg = SX9311_CPS_CTRL14_REG,
			.val = 0x00,
		},
		{
			.reg = SX9311_CPS_CTRL15_REG,
			.val = 0x00,
		},
		{
			.reg = SX9311_CPS_CTRL16_REG,
			.val = 0x00,
		},
		{
			.reg = SX9311_CPS_CTRL17_REG,
			.val = 0x04,
		},
		{
			.reg = SX9311_CPS_CTRL18_REG,
			.val = 0x00,
		},
		{
			.reg = SX9311_CPS_CTRL19_REG,
			.val = 0x00,
		},
		{
			.reg = SX9311_SAR_CTRL0_REG,
			.val = 0x00,
		},
		{
			.reg = SX9311_SAR_CTRL1_REG,
			.val = 0x80,
		},
		{
			.reg = SX9311_SAR_CTRL2_REG,
			.val = 0x0C,
		},
		{
			.reg = SX9311_CPS_CTRL0_REG,
			.val = 0x57,
		},
};

/* Activate all channels and perform an initial compensation. */
static int sx9311_init_compensation(struct iio_dev *indio_dev)
{
	struct sx9311_data *data = iio_priv(indio_dev);
	int i, ret;
	unsigned int val;

	ret = regmap_update_bits(data->regmap, SX9311_CPS_CTRL0_REG,
				 SX9311_CHAN_MASK, SX9311_CHAN_MASK);
	if (ret < 0)
		return ret;

	for (i = 10; i >= 0; i--) {
		usleep_range(10000, 20000);
		ret = regmap_read(data->regmap, SX9311_STAT1_REG, &val);
		if (ret < 0)
			goto out;
		if (!(val & SX9311_COMPSTAT_MASK))
			break;
	}

	if (i < 0) {
		dev_err(&data->client->dev, "initial compensation timed out");
		ret = -ETIMEDOUT;
	}

out:
	regmap_update_bits(data->regmap, SX9311_CPS_CTRL0_REG,
			   SX9311_CHAN_MASK, 0);
	return ret;
}

static int sx9311_init_device(struct iio_dev *indio_dev)
{
	struct sx9311_data *data = iio_priv(indio_dev);
	int ret, i;
	unsigned int val;

	ret = regmap_write(data->regmap, SX9311_IRQ_MSK_REG, 0);
	if (ret < 0)
		return ret;

	ret = regmap_write(data->regmap, SX9311_SOFTRESET_REG,
			   SX9311_SOFT_RESET_CMD);
	if (ret < 0)
		return ret;

	ret = regmap_read(data->regmap, SX9311_IRQSTAT_REG, &val);
	if (ret < 0)
		return ret;

	for (i = 0; i < ARRAY_SIZE(sx9311_default_regs); i++) {
		ret = regmap_write(data->regmap,
				   sx9311_default_regs[i].reg,
				   sx9311_default_regs[i].val);
		if (ret < 0)
			return ret;
	}

	return sx9311_init_compensation(indio_dev);
}

static void sx9311_gpio_probe(struct i2c_client *client,
			      struct sx9311_data *data)
{
	struct gpio_desc *gpiod_int;
	struct device *dev;

	if (!client)
		return;

	dev = &client->dev;

	if (client->irq <= 0) {
		gpiod_int = devm_gpiod_get(dev, SX9311_GPIO_INT, GPIOD_IN);
		if (IS_ERR(gpiod_int))
			dev_err(dev, "gpio get irq failed\n");
		else
			client->irq = gpiod_to_irq(gpiod_int);
	}
}

static int sx9311_probe(struct i2c_client *client,
			const struct i2c_device_id *id)
{
	int ret;
	struct iio_dev *indio_dev;
	struct sx9311_data *data;

	indio_dev = devm_iio_device_alloc(&client->dev, sizeof(*data));
	if (indio_dev == NULL)
		return -ENOMEM;

	data = iio_priv(indio_dev);
	data->client = client;
	mutex_init(&data->mutex);
	init_completion(&data->completion);
	data->trigger_enabled = false;

	data->regmap = devm_regmap_init_i2c(client, &sx9311_regmap_config);
	if (IS_ERR(data->regmap))
		return PTR_ERR(data->regmap);

	indio_dev->dev.parent = &client->dev;
	indio_dev->name = SX9311_DRIVER_NAME;
	indio_dev->channels = sx9311_channels;
	indio_dev->num_channels = ARRAY_SIZE(sx9311_channels);
	indio_dev->info = &sx9311_info;
	indio_dev->modes = INDIO_DIRECT_MODE;
	i2c_set_clientdata(client, indio_dev);

	sx9311_gpio_probe(client, data);

	ret = sx9311_init_device(indio_dev);
	if (ret < 0)
		return ret;

	if (client->irq <= 0)
		dev_warn(&client->dev, "no valid irq found\n");
	else {
		ret = devm_request_threaded_irq(&client->dev, client->irq,
				sx9311_irq_handler, sx9311_irq_thread_handler,
				IRQF_TRIGGER_FALLING | IRQF_ONESHOT,
				SX9311_IRQ_NAME, indio_dev);
		if (ret < 0)
			return ret;

		data->trig = devm_iio_trigger_alloc(&client->dev,
				"%s-dev%d", indio_dev->name, indio_dev->id);
		if (!data->trig)
			return -ENOMEM;

		data->trig->dev.parent = &client->dev;
		data->trig->ops = &sx9311_trigger_ops;
		iio_trigger_set_drvdata(data->trig, indio_dev);

		ret = iio_trigger_register(data->trig);
		if (ret)
			return ret;
	}

	ret = iio_triggered_buffer_setup(indio_dev, NULL,
					 sx9311_trigger_handler,
					 &sx9311_buffer_setup_ops);
	if (ret < 0)
		goto out_trigger_unregister;

	ret = iio_device_register(indio_dev);
	if (ret < 0)
		goto out_buffer_cleanup;

	return 0;

out_buffer_cleanup:
	iio_triggered_buffer_cleanup(indio_dev);
out_trigger_unregister:
	if (client->irq > 0)
		iio_trigger_unregister(data->trig);

	return ret;
}

static int sx9311_remove(struct i2c_client *client)
{
	struct iio_dev *indio_dev = i2c_get_clientdata(client);
	struct sx9311_data *data = iio_priv(indio_dev);

	iio_device_unregister(indio_dev);
	iio_triggered_buffer_cleanup(indio_dev);
	if (client->irq > 0)
		iio_trigger_unregister(data->trig);
	kfree(data->buffer);

	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int sx9311_suspend(struct device *dev)
{
	struct iio_dev *indio_dev = i2c_get_clientdata(to_i2c_client(dev));
	struct sx9311_data *data = iio_priv(indio_dev);
	int ret;

	mutex_lock(&data->mutex);
	ret = regmap_read(data->regmap, SX9311_CPS_CTRL0_REG,
			  &data->suspend_ctrl0);
	if (ret < 0)
		goto out;

	/*
	 * Scan period doesn't matter because when all the sensors are
	 * deactivated the device is in sleep mode.
	 */
	ret = regmap_write(data->regmap, SX9311_CPS_CTRL0_REG, 0);

out:
	mutex_unlock(&data->mutex);
	return ret;
}

static int sx9311_resume(struct device *dev)
{
	struct iio_dev *indio_dev = i2c_get_clientdata(to_i2c_client(dev));
	struct sx9311_data *data = iio_priv(indio_dev);
	int ret;

	mutex_lock(&data->mutex);
	ret = regmap_write(data->regmap, SX9311_CPS_CTRL0_REG,
			   data->suspend_ctrl0);
	mutex_unlock(&data->mutex);

	return ret;
}
#endif /* CONFIG_PM_SLEEP */

static const struct dev_pm_ops sx9311_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(sx9311_suspend, sx9311_resume)
};

static const struct acpi_device_id sx9311_acpi_match[] = {
	{"SSX9311", 0},
	{ },
};
MODULE_DEVICE_TABLE(acpi, sx9311_acpi_match);

static const struct of_device_id sx9311_of_match[] = {
	{ .compatible = "semtech,sx9311", },
	{ }
};
MODULE_DEVICE_TABLE(of, sx9311_of_match);

static const struct i2c_device_id sx9311_id[] = {
	{"sx9311", 0},
	{ },
};
MODULE_DEVICE_TABLE(i2c, sx9311_id);

static struct i2c_driver sx9311_driver = {
	.driver = {
		.name	= SX9311_DRIVER_NAME,
		.acpi_match_table = ACPI_PTR(sx9311_acpi_match),
		.of_match_table = of_match_ptr(sx9311_of_match),
		.pm = &sx9311_pm_ops,
	},
	.probe		= sx9311_probe,
	.remove		= sx9311_remove,
	.id_table	= sx9311_id,
};
module_i2c_driver(sx9311_driver);

MODULE_AUTHOR("Vlad Dogaru <vlad.dogaru@intel.com>");
MODULE_DESCRIPTION("Driver for Semtech SX9311 proximity sensor");
MODULE_LICENSE("GPL v2");
