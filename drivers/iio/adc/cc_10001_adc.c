/**
 * Copyright (c) 2014 Imagination Technologies Ltd.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License version 2 as published by
 * the Free Software Foundation.
 *
 */

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/delay.h>
#include <linux/of.h>
#include <linux/clk.h>
#include <linux/err.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>

#include <linux/iio/iio.h>
#include <linux/iio/sysfs.h>
#include <linux/iio/events.h>
#include <linux/iio/buffer.h>
#include <linux/iio/trigger.h>
#include <linux/iio/kfifo_buf.h>
#include <linux/iio/trigger_consumer.h>
#include <linux/iio/triggered_buffer.h>

/* Registers */
#define	CC_10001_ADC_CONFIG		0x00	/* Configuration register */
#define	CC_10001_ADC_START_CONV		BIT(4)	/* Start of conversion signal */
#define	CC_10001_ADC_MODE_SINGLE_CONV	BIT(5)	/* Single-step mode */

#define	CC_10001_ADC_DDATA_OUT		0x04	/* Sampled output register */
#define	CC_10001_ADC_EOC		0x08	/* End of conversion register */
#define	CC_10001_ADC_EOC_SET		BIT(0)	/* Signifies EOC */

#define	CC_10001_ADC_CHSEL_SAMPLED	0x0C	/* Sampled output register */
#define	CC_10001_ADC_PWDN		0x10	/* Power up/down register */
#define	CC_10001_ADC_DEBUG		0x14	/* Debug register */
#define	CC_10001_ADC_DATA_COUNT		0x20	/* Data count register */

#define	CC_10001_ADC_CHMASK		0x07	/* ADC channel mask */
#define	CC_10001_ADC_DATA_MASK		0x3f	/* ADC output data mask */
#define	CC_10001_ADC_CHMASK		0x07	/* ADC channel mask */

#define	DRIVER_NAME			"cc-10001-adc"

/**
  * The following macro is used to indicate the driver consumer that the
  * 10-bit sampled output data is invalid on corresponding ADC channel.
  *
  * If different ADC channels have different output sample rates, push invalid
  * data (0xFFFF) to the IIO FIFO corresponding to channels on which no
  * conversion is required during this trigger. Push valid sampled output data
  * corresponding to channels on which conversion is required during this
  * trigger.
  *
  * Support for different output sample rates on different ADC channels will be
  * added in the next release.
  *
  * Push invalid data  (0xFFFF) to IIO FIFO corresponding to a channel on
  * which poll for end of conversion bit times-out. This is a remote
  * possibility.
  *
  * After end-of-conversion bit is set, poll the sampled output channel
  * register to see the channel number written into the register is equal to
  * the channel number on which the driver has started conversion. If the poll
  * times-out, push invalid data (0xFFFF) to IIO FIFO. This is again a remote
  * possibility.
  */
#define	INVALID_SAMPLED_OUTPUT		0xFFFF
#define	MAX_POLL_COUNT			20

/*
 * As per device specification, wait 6 adc clock cycles after power-up to
 * activate START. Since adding two more adc clock cycles delay does not
 * impact the performance too much, we are adding two additional cycles delay
 * intentionally here.
 */
#define	WAIT_CYCLES			8

struct cc_10001_adc_device {
	u32 vref_mv;
	u32 clock_rate;
	u8 max_channels;
	u8 channel_map;
	unsigned int start_delay_ns;
	unsigned int eoc_delay_ns;
	struct clk *adc_clk;
	struct mutex lock;
	void __iomem *reg_base;
	struct iio_dev *indio_dev;
};

static inline void cc_adc_write_reg(struct cc_10001_adc_device *adc_dev,
			unsigned int reg, unsigned int value)
{
	writel(value, adc_dev->reg_base + reg);
}

static inline unsigned int cc_adc_read_reg(struct cc_10001_adc_device *adc_dev,
				unsigned int reg)
{
	return readl(adc_dev->reg_base + reg);
}

static void cc_adc_start(struct cc_10001_adc_device *adc_dev, u8 ch_num)
{
	u32 val;

	/* Channel selection and mode of operation */
	val = (ch_num & CC_10001_ADC_CHMASK) | CC_10001_ADC_MODE_SINGLE_CONV;
	cc_adc_write_reg(adc_dev, CC_10001_ADC_CONFIG, val);

	val = cc_adc_read_reg(adc_dev, CC_10001_ADC_CONFIG);
	val = val | CC_10001_ADC_START_CONV;
	cc_adc_write_reg(adc_dev, CC_10001_ADC_CONFIG, val);
}

static int cc_adc_poll_done(struct iio_dev *indio_dev, u8 channel,
			    unsigned int delay)
{
	struct cc_10001_adc_device *adc_dev = iio_priv(indio_dev);
	int val = INVALID_SAMPLED_OUTPUT;
	int poll_count = 0;

	while (!(cc_adc_read_reg(adc_dev, CC_10001_ADC_EOC) &
						CC_10001_ADC_EOC_SET)) {
		ndelay(delay);
		if (poll_count++ == MAX_POLL_COUNT)
			return val;
	}

	poll_count = 0;
	while ((cc_adc_read_reg(adc_dev,
		CC_10001_ADC_CHSEL_SAMPLED) & CC_10001_ADC_CHMASK)
							!= channel) {
		ndelay(delay);
		if (poll_count++ == MAX_POLL_COUNT)
			return val;
	}

	/* Read the 10 bit output register */
	return cc_adc_read_reg(adc_dev, CC_10001_ADC_DDATA_OUT);
}

static irqreturn_t cc_10001_adc_trigger_h(int irq, void *p)
{
	u16 *data;
	u16 val = 0;
	unsigned int delay_ns = 0;
	struct iio_dev *indio_dev;
	struct iio_poll_func *pf = p;
	struct cc_10001_adc_device *adc_dev;

	indio_dev = pf->indio_dev;
	adc_dev = iio_priv(indio_dev);

	data = kmalloc(indio_dev->scan_bytes, GFP_KERNEL);
	if (data == NULL)
		goto done;

	/* Power-up ADC */
	cc_adc_write_reg(adc_dev, CC_10001_ADC_PWDN, 1);

	/* Wait for 8 (6+2) clock cycles before activating START */
	ndelay(adc_dev->start_delay_ns);

	/* Calculate delay step for eoc and sampled data */
	delay_ns = (adc_dev->eoc_delay_ns / MAX_POLL_COUNT);

	if (!bitmap_empty(indio_dev->active_scan_mask, indio_dev->masklength)) {
		int i, j;
		mutex_lock(&adc_dev->lock);
		for (i = 0, j = 0;
			i < bitmap_weight(indio_dev->active_scan_mask,
					indio_dev->masklength);
						i++, j++) {
			j = find_next_bit(indio_dev->active_scan_mask,
						indio_dev->masklength, j);

			cc_adc_start(adc_dev, j);
			val = cc_adc_poll_done(indio_dev, (u8)j, delay_ns);
			data[i] = val &	CC_10001_ADC_DATA_MASK;
		}
		mutex_unlock(&adc_dev->lock);
	}
	/* Power-down ADC */
	cc_adc_write_reg(adc_dev, CC_10001_ADC_PWDN, 0);

	iio_push_to_buffers_with_timestamp(indio_dev, data, iio_get_time_ns());

	kfree(data);
done:
	/*
	 * Tell the core we are done with this trigger and ready for the
	 * next one.
	 */
	iio_trigger_notify_done(indio_dev->trig);
	return IRQ_HANDLED;
}

static int cc_10001_adc_read_raw_voltage(struct iio_dev *indio_dev,
					 struct iio_chan_spec const *chan)
{
	struct cc_10001_adc_device *adc_dev = iio_priv(indio_dev);
	unsigned int delay_ns = 0;
	int val;

	/* Power-up ADC */
	cc_adc_write_reg(adc_dev, CC_10001_ADC_PWDN, 1);

	/* Wait for 8 (6+2) clock cycles before activating START */
	ndelay(adc_dev->start_delay_ns);

	/* Calculate delay step for eoc and sampled data */
	delay_ns = (adc_dev->eoc_delay_ns / MAX_POLL_COUNT);

	cc_adc_start(adc_dev, chan->channel);

	val = cc_adc_poll_done(indio_dev, (u8)chan->channel, delay_ns);

	/* Power-down ADC */
	cc_adc_write_reg(adc_dev, CC_10001_ADC_PWDN, 0);

	return val;
}

static int cc_10001_adc_read_raw(struct iio_dev *indio_dev,
				 struct iio_chan_spec const *chan,
				 int *val, int *val2, long mask)
{
	struct cc_10001_adc_device *adc_dev = iio_priv(indio_dev);
	int ret = -EINVAL;

	switch (mask) {
	case IIO_CHAN_INFO_RAW:
		switch (chan->type) {
		case IIO_VOLTAGE:
			if (iio_buffer_enabled(indio_dev))
				ret = -EBUSY;
			mutex_lock(&adc_dev->lock);
			*val = cc_10001_adc_read_raw_voltage(indio_dev, chan);
			ret = IIO_VAL_INT;
			mutex_unlock(&adc_dev->lock);
			break;

		case IIO_CHAN_INFO_SCALE:
			*val = adc_dev->vref_mv;
			*val2 = chan->scan_type.realbits;
			return IIO_VAL_FRACTIONAL_LOG2;

		default:
			break;
		}
		break;
	default:
		break;
	}
	return ret;
}

static const struct iio_info cc_10001_adc_info = {
	.driver_module = THIS_MODULE,
	.read_raw = &cc_10001_adc_read_raw,
};

static int cc_10001_adc_dt_parse(struct cc_10001_adc_device *adc_dev,
				 struct device_node *node)
{
	int ret;
	struct iio_dev *idev = iio_priv_to_dev(adc_dev);

	if (of_property_read_u8(node, "cosmic,adc-channel-map",
					&adc_dev->channel_map)) {
		dev_err(&idev->dev,
			 "Missing adc-channel-map property in the DT.\n");
		ret = -EINVAL;
	}

	if (of_property_read_u32(node, "cosmic,adc-vref-mv",
					&adc_dev->vref_mv)) {
		dev_err(&idev->dev,
				"Missing adc-vref-mv property in the DT.\n");
		ret = -EINVAL;
	}

	if (of_property_read_u8(node, "cosmic,adc-max-channels",
					&adc_dev->max_channels)) {
		dev_err(&idev->dev,
			 "Missing adc-max-channels property in the DT.\n");
		ret = -EINVAL;
	}

	return 0;
}

static int cc_10001_adc_channel_init(struct iio_dev *indio_dev)
{
	int bit, idx = 0;
	struct iio_chan_spec *chan_array, *timestamp;
	struct cc_10001_adc_device *adc_dev = iio_priv(indio_dev);

	indio_dev->num_channels =
		 bitmap_weight((unsigned long *)&adc_dev->channel_map,
				adc_dev->max_channels) + 1;

	chan_array = devm_kcalloc(&indio_dev->dev,
				  (indio_dev->num_channels + 1),
					sizeof(struct iio_chan_spec),
				  GFP_KERNEL);

	if (!chan_array)
		return -ENOMEM;

	for_each_set_bit(bit, (unsigned long *)&adc_dev->channel_map,
				adc_dev->max_channels) {
		struct iio_chan_spec *chan = chan_array + idx;

		chan->type = IIO_VOLTAGE;
		chan->indexed = 1;
		chan->channel = bit;
		chan->scan_index = idx;
		chan->scan_type.sign = 'u';
		chan->scan_type.realbits = 10;
		chan->scan_type.storagebits = 16;
		chan->info_mask_shared_by_type = BIT(IIO_CHAN_INFO_SCALE);
		chan->info_mask_separate = BIT(IIO_CHAN_INFO_RAW);
		idx++;
	}
	timestamp = chan_array + idx;

	timestamp->type = IIO_TIMESTAMP;
	timestamp->channel = -1;
	timestamp->scan_index = idx;
	timestamp->scan_type.sign = 's';
	timestamp->scan_type.realbits = 64;
	timestamp->scan_type.storagebits = 64;

	indio_dev->channels = chan_array;

	return indio_dev->num_channels;
}

static int cc_10001_adc_probe(struct platform_device *pdev)
{
	int ret;
	unsigned long adc_clk_rate;
	struct iio_dev *indio_dev;
	struct resource *res;
	struct cc_10001_adc_device *adc_dev;
	struct device_node *node = pdev->dev.of_node;

	indio_dev = devm_iio_device_alloc(&pdev->dev,
				sizeof(struct cc_10001_adc_device));
	if (indio_dev == NULL)
		return -ENOMEM;

	adc_dev = iio_priv(indio_dev);

	ret = cc_10001_adc_dt_parse(adc_dev, node);
	if (ret)
		return -EINVAL;

	indio_dev->dev.parent = &pdev->dev;
	indio_dev->name = dev_name(&pdev->dev);
	indio_dev->info = &cc_10001_adc_info;
	indio_dev->modes = INDIO_DIRECT_MODE;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	adc_dev->reg_base = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(adc_dev->reg_base))
		return PTR_ERR(adc_dev->reg_base);

	adc_dev->adc_clk = devm_clk_get(&pdev->dev, NULL);
	if (IS_ERR(adc_dev->adc_clk)) {
		dev_err(&pdev->dev, "Failed to get the clock\n");
		return PTR_ERR(adc_dev->adc_clk);
	}

	ret = clk_prepare_enable(adc_dev->adc_clk);
	if (ret) {
		dev_err(&pdev->dev,
			"Could not prepare or enable the clock.\n");
		return ret;
	}

	adc_clk_rate = clk_get_rate(adc_dev->adc_clk);

	adc_dev->start_delay_ns = (NSEC_PER_SEC / adc_clk_rate) * WAIT_CYCLES;
	adc_dev->eoc_delay_ns = (NSEC_PER_SEC / adc_clk_rate);

	/* Setup the ADC channels available on the device */
	ret = cc_10001_adc_channel_init(indio_dev);
	if (ret < 0) {
		dev_err(&pdev->dev, "Could not initialize the channels.\n");
		return ret;
	}

	mutex_init(&adc_dev->lock);

	ret = iio_triggered_buffer_setup(indio_dev, NULL,
					&cc_10001_adc_trigger_h, NULL);

	ret = iio_device_register(indio_dev);
	if (ret < 0)
		goto error_unconfigure_buffer;

	platform_set_drvdata(pdev, indio_dev);

	return 0;

error_unconfigure_buffer:
	iio_triggered_buffer_cleanup(indio_dev);
	return 0;
}

static int cc_10001_adc_remove(struct platform_device *pdev)
{
	struct iio_dev *indio_dev = platform_get_drvdata(pdev);

	iio_device_unregister(indio_dev);
	iio_triggered_buffer_cleanup(indio_dev);

	return 0;
}

static const struct of_device_id cc_10001_adc_dt_ids[] = {
	{ .compatible = "cosmic,10001-adc", },
	{ }
};
MODULE_DEVICE_TABLE(of, cc_10001_adc_dt_ids);

static struct platform_driver cc_10001_adc_driver = {
	.driver = {
		.name   = DRIVER_NAME,
		.owner	= THIS_MODULE,
		.of_match_table = cc_10001_adc_dt_ids,
	},
	.probe	= cc_10001_adc_probe,
	.remove	= cc_10001_adc_remove,
};
module_platform_driver(cc_10001_adc_driver);

MODULE_AUTHOR("Phani Movva <Phani.Movva@imgtec.com>");
MODULE_DESCRIPTION("Cosmic circuits ADC driver");
MODULE_LICENSE("GPL v2");
