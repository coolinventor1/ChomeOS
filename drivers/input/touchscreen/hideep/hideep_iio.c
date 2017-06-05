/*******************************************************************************************
 * Copyright (C) 2016 Hideep, Inc.
 * anthony.kim@hideep.com 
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
 *******************************************************************************/

#include "hideep.h"

enum mxg_scan_elements {
	HIDEEP_SCAN_TOUCH_Z,
};

#define HIDEEP_CHANNEL(axis)	\
{	\
		.type = IIO_PRESSURE,		\
		.modified = 1,	\
		.channel2 = IIO_MOD_##axis,	\
		.address = HIDEEP_SCAN_TOUCH_##axis,	\
		.info_mask_separate =  BIT(IIO_CHAN_INFO_RAW) |	\
							BIT(IIO_CHAN_INFO_SCALE),	\
		.scan_index = HIDEEP_SCAN_TOUCH_##axis,	\
		.scan_type = IIO_ST('u',16,64,0),	\
		.extend_name = NULL,	\
}

static struct iio_chan_spec hideep_channels[] = {
	HIDEEP_CHANNEL(Z),
};

/* iio buffer */
static int hideep_buffer_preenable(struct iio_dev *indio_dev)
{
	int err;

	struct iio_buffer *buffer = indio_dev->buffer;
	
	if ( strcmp(indio_dev->name, HIDEEP_I2C_NAME) == 0 ) {
		iio_scan_mask_set(indio_dev, buffer, HIDEEP_SCAN_TOUCH_Z);
	}

	if ( !(iio_scan_mask_query(indio_dev, buffer, HIDEEP_SCAN_TOUCH_Z))) {
		return 0;
	}
	
	err = iio_sw_buffer_preenable(indio_dev);

	return err;
}

static int hideep_buffer_postenable(struct iio_dev *indio_dev)
{
	return 0;
}

static int hideep_buffer_predisable(struct iio_dev *indio_dev)
{
	struct iio_buffer *buffer = indio_dev->buffer;

	clear_bit(HIDEEP_SCAN_TOUCH_Z, buffer->scan_mask);

	return 0;
}

static const struct iio_buffer_setup_ops hideep_buffer_setup_ops = {
	.preenable = &hideep_buffer_preenable,
	.postenable = &hideep_buffer_postenable,
	.predisable = &hideep_buffer_predisable,
};

int hideep_configure_buffer(struct iio_dev *indio_dev)
{
	int ret = 0;
	struct iio_buffer *buffer;

	ts_log_info("enter");

	/* Allocate a buffer */
	buffer = iio_kfifo_allocate(indio_dev);
	if (buffer == NULL) {
		ret = -ENOMEM;
		goto error_ret;
	}

	indio_dev->buffer = buffer;

	/* Enable timestamps */
	buffer->scan_timestamp = true;
	buffer->scan_mask = NULL;
	
	indio_dev->setup_ops = &hideep_buffer_setup_ops;

	indio_dev->modes |= INDIO_BUFFER_TRIGGERED;

error_ret:
	return ret;

}

void hideep_unconfigure_buffer(struct iio_dev *indio_dev)
{
	iio_kfifo_free(indio_dev->buffer);
}
/* iio buffer end */

static const struct iio_trigger_ops hideep_trigger_ops = {
	.owner = THIS_MODULE,
};

int hideep_configure_trigger(struct hideep_t *ts, struct iio_dev *indio_dev)
{
	int ret = 0;

	ts->h_iio->trig = iio_trigger_alloc("%s-trigger", indio_dev->name);

	ts_log_info("enter");

	if (ts->h_iio->trig == NULL) {
		ret = -ENOMEM;
		goto error_ret;
	}
	
	ts->h_iio->trig->dev.parent = &ts->client->dev;

	iio_trigger_set_drvdata(ts->h_iio->trig, indio_dev);
	ts->h_iio->trig->ops = &hideep_trigger_ops;
	
	ret = iio_trigger_register(ts->h_iio->trig);
	if (0 <= ret) {
		indio_dev->trig = ts->h_iio->trig;		
	} else {
		goto error_free_trig;
	}
	
	return 0;

error_free_trig:
	iio_trigger_free(ts->h_iio->trig);
error_ret:
	return ret;
}

void hideep_unconfigure_trigger(struct hideep_t *ts, struct iio_dev *indio_dev)
{
	iio_trigger_unregister(ts->h_iio->trig);
	iio_trigger_free(ts->h_iio->trig);
}

static const struct iio_info hideep_info = {
	.driver_module = THIS_MODULE,
};

int hideep_iio_register(struct hideep_t *ts)
{
	int ret = 0;
	struct iio_dev *indio_dev;
	indio_dev = iio_device_alloc(sizeof(struct hideep_iio_t*));
	
	ts_log_info("enter");

	if (indio_dev == NULL) {
		ts_log_info("error");
		ret = -1;
		return ret;
	}

	ts->h_iio = iio_priv(indio_dev);

	ts->h_iio->hideep_iio = indio_dev;

	ts->h_iio->hideep_iio->name = HIDEEP_I2C_NAME;
	ts->h_iio->hideep_iio->dev.parent = &ts->client->dev;
	ts->h_iio->hideep_iio->channels = hideep_channels;
	ts->h_iio->hideep_iio->num_channels = ARRAY_SIZE(hideep_channels);
	ts->h_iio->hideep_iio->info = &hideep_info;
	ts->h_iio->hideep_iio->modes = INDIO_DIRECT_MODE;
	ts->h_iio->hideep_iio->currentmode = INDIO_DIRECT_MODE;
	
	ret = hideep_configure_buffer(ts->h_iio->hideep_iio);
	if (ret < 0) {
		goto error_iio_device_free;
	}

	ret = iio_buffer_register(ts->h_iio->hideep_iio, hideep_channels, ts->h_iio->hideep_iio->num_channels);
	if (ret < 0) {
		goto error_iio_buffer_unconfigure;
	}

	ret = hideep_configure_trigger(ts, ts->h_iio->hideep_iio);
	if (ret < 0) {
		goto error_iio_trigger_unconfigure;
	}
	ret = iio_device_register(ts->h_iio->hideep_iio);
	if (ret < 0) {
		goto error_iio_buffer_unregister;
	}
	ret = iio_update_buffers(indio_dev, indio_dev->buffer, NULL);
	return ret;

error_iio_buffer_unregister:
	iio_buffer_unregister(ts->h_iio->hideep_iio);
error_iio_trigger_unconfigure:
	hideep_unconfigure_trigger(ts, ts->h_iio->hideep_iio);
error_iio_buffer_unconfigure:
	hideep_unconfigure_buffer(ts->h_iio->hideep_iio);
error_iio_device_free:
	iio_device_free(ts->h_iio->hideep_iio);
	return ret;
}
