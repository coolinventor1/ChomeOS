/*
 * cros_ec_sensors - Driver for Chrome OS Embedded Controller accelerometer
 *
 * Copyright (C) 2014 Google, Inc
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
 * This driver uses the cros-ec interface to communicate with the Chrome OS
 * EC about accelerometer data. Accelerometer access is presented through
 * iio sysfs.
 */

#include <linux/delay.h>
#include <linux/device.h>
#include <linux/iio/buffer.h>
#include <linux/iio/iio.h>
#include <linux/iio/kfifo_buf.h>
#include <linux/iio/trigger.h>
#include <linux/iio/triggered_buffer.h>
#include <linux/iio/trigger_consumer.h>
#include <linux/kernel.h>
#include <linux/mfd/cros_ec.h>
#include <linux/mfd/cros_ec_commands.h>
#include <linux/mfd/cros_ec_dev.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/sysfs.h>
#include <linux/platform_device.h>

#include "cros_ec_sensors_core.h"

/* The ring is a FIFO that return sensor informaion from
 * the single EC FIFO.
 * There are always 5 channels returned:
* | ID | X | Y | Z | Timestamp |
 * ID is the EC sensor id, or the FFFF for the speudo flush event.
 */

enum {
	X,
	Y,
	Z,
	MAX_AXIS,
};

enum {
	CHANNEL_SENSOR_ID, /* must be 0 */
	CHANNEL_X,
	CHANNEL_Y,
	CHANNEL_Z,
	CHANNEL_TIMESTAMP,
};

enum {
	LAST_TS,
	NEW_TS,
	ALL_TS
};

/* ADC counts per 1G. */
#define ACCEL_G 1024

struct cros_ec_sensors_ring_sample {
	uint16_t sensor_id;
	int16_t  vector[MAX_AXIS];
	s64      timestamp;
};

/* State data for ec_sensors iio driver. */
struct cros_ec_sensors_ring_state {
	/* Shared by all sensors */
	struct cros_ec_sensors_core_state core;

	/* Notifier to kick to the interrupt */
	struct notifier_block notifier;

	/* Preprocessed ring to send to kfifo */
	struct cros_ec_sensors_ring_sample *ring;

	/* Temperary structure to collect fifo from EC */
	struct ec_response_motion_sense_fifo_data *ec_samples;

	struct iio_trigger *trig;
	struct ec_response_motion_sense_fifo_info fifo_info;
	s64    fifo_timestamp[ALL_TS];
};

static const struct iio_info ec_sensors_info = {
	.driver_module = THIS_MODULE,
};

/*
 * accel_capture - the trigger handler function
 *
 * @irq: the interrupt number
 * @p: private data - always a pointer to the poll func.
 *
 * On a trigger event occurring, if the pollfunc is attached then this
 * handler is called as a threaded interrupt (and hence may sleep). It
 * is responsible for grabbing data from the device and pushing it into
 * the associated buffer.
 */
static irqreturn_t cros_ec_ring_handler(int irq, void *p)
{
	struct iio_poll_func *pf = p;
	struct iio_dev *indio_dev = pf->indio_dev;
	struct cros_ec_sensors_ring_state *state = iio_priv(indio_dev);
	struct cros_ec_device *ec = state->core.ec;
	struct ec_response_motion_sense_fifo_info fifo_info;
	s64    fifo_timestamp, current_timestamp;
	int    i, j, axis, ret;
	struct ec_response_motion_sensor_data *in;
	struct cros_ec_sensors_ring_sample *out, *last_out;


	/* Get FIFO information */
	CROS_EC_SENSORS_LOCK(state);
	memcpy(&fifo_info, &state->fifo_info, sizeof(fifo_info));
	fifo_timestamp = state->fifo_timestamp[NEW_TS];
	CROS_EC_SENSORS_UNLOCK(state);

	/* Copy elements in the main fifo */
	dev_warn(ec->dev, "call for %d element\n", fifo_info.count);
	for (out = state->ring, i = 0; i < fifo_info.count;
	     i += state->ec_samples->number_data) {
		state->core.param.cmd = MOTIONSENSE_CMD_FIFO_READ;
		state->core.param.fifo_read.max_data_vector =
			fifo_info.count - i;
		ret = send_motion_host_cmd(&state->core, (u8*)state->ec_samples,
				           ec->max_response);
		if (ret != 0) {
			dev_warn(&indio_dev->dev, "Fifo error: %d\n", ret);
			break;
		}
		if (state->ec_samples->number_data == 0) {
			dev_warn(&indio_dev->dev, "Unexpected empty FIFO\n");
			break;
		}
		dev_warn(ec->dev, "got %delement for %d\n",
				state->ec_samples->number_data, i);

		current_timestamp = state->fifo_timestamp[LAST_TS];
		for (in = state->ec_samples->data, j = 0;
		     j < state->ec_samples->number_data; j++, in++) {
			if (in->flags & MOTIONSENSE_SENSOR_FLAG_TIMESTAMP) {
				uint32_t timestamp = 0;

				memcpy(&timestamp, in->data, sizeof(uint32_t));
				current_timestamp = fifo_timestamp -
					(fifo_info.timestamp - timestamp) *
					1000;
				continue;
			}
			out->timestamp = current_timestamp;
			if (in->flags & MOTIONSENSE_SENSOR_FLAG_FLUSH) {
				out->sensor_id = 0xFF;
			} else {
				out->sensor_id = in->sensor_num;
				// sensor_mask != (1 << out->sensor_id);
				for (axis = X; axis < MAX_AXIS; axis++) {
					out->vector[axis] = in->data[axis];
				}
			}
			out++;
		}
	}
	last_out = out;

	/* calculate proper timestamp */

	/* push the event into the kfifo */
	dev_warn(ec->dev, "process for %ld element\n", last_out - out);
	for (out = state->ring; out <= last_out; out++)
		iio_push_to_buffers(indio_dev, (u8*)out);

	state->fifo_timestamp[LAST_TS] = fifo_timestamp;
	iio_trigger_notify_done(indio_dev->trig);
	return IRQ_HANDLED;
}

static int cros_ec_ring_event(struct notifier_block *nb,
	unsigned long queued_during_suspend, void *_notify)
{
	struct cros_ec_sensors_ring_state *state;
	struct cros_ec_device *ec;

	state = container_of(nb, struct cros_ec_sensors_ring_state, notifier);
	ec = state->core.ec;

	if (CROS_EC_EVENT_TYPE(ec) != EC_MKBP_EVENT_SENSOR_FIFO)
		return NOTIFY_DONE;

	if (ec->event_size != sizeof(ec->event_data.data.sensor_fifo)) {
		dev_warn(ec->dev, "Invalid fifo info size\n");
		return NOTIFY_DONE;
	}

	if (queued_during_suspend)
		return NOTIFY_OK;

	CROS_EC_SENSORS_LOCK(state);
	memcpy(&state->fifo_info, &ec->event_data.data.sensor_fifo.info,
			sizeof(state->fifo_info));
	state->fifo_timestamp[LAST_TS] = iio_get_time_ns();
	CROS_EC_SENSORS_UNLOCK(state);

	dev_warn(ec->dev, "poll called");
	/* We are not in a low level interrupt, we can not call iio_trigger_poll() */
	iio_trigger_poll_chained(state->trig);
	return NOTIFY_OK;
}

#define CROS_EC_RING_ID(_id)			\
{						\
	.type = IIO_ACCEL,			\
	.modified = 1,				\
	.channel2 = IIO_NO_MOD,			\
	.scan_index = _id,			\
	.scan_type = {				\
		.sign = 'u',			\
		.realbits = 16,			\
		.storagebits = 16,		\
	},					\
	.extend_name = "id",			\
}

#define CROS_EC_RING_AXIS(_axis)		\
{						\
	.type = IIO_ACCEL,			\
	.modified = 1,				\
	.channel2 = IIO_MOD_##_axis,		\
	.scan_index = _axis,			\
	.scan_type = {				\
		.sign = 's',			\
		.realbits = 16,			\
		.storagebits = 16,		\
	},					\
	.extend_name = "ring",			\
}

static const struct iio_chan_spec cros_ec_ring_channels[] = {
	CROS_EC_RING_ID(CHANNEL_SENSOR_ID),
	CROS_EC_RING_AXIS(X),
	CROS_EC_RING_AXIS(Y),
	CROS_EC_RING_AXIS(Z),
	IIO_CHAN_SOFT_TIMESTAMP(CHANNEL_TIMESTAMP)
};

static int cros_ec_ring_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cros_ec_dev *ec_dev = dev_get_drvdata(dev->parent);
	struct cros_ec_device *ec_device;
	struct iio_dev *indio_dev;
	struct cros_ec_sensors_ring_state *state;
	int ret;

	if (!ec_dev || !ec_dev->ec_dev) {
		dev_warn(&pdev->dev, "No CROS EC device found.\n");
		return -EINVAL;
	}
	ec_device = ec_dev->ec_dev;

	indio_dev = devm_iio_device_alloc(&pdev->dev, sizeof(*state));
	if (indio_dev == NULL)
		return -ENOMEM;

	platform_set_drvdata(pdev, indio_dev);

	state = iio_priv(indio_dev);
	cros_ec_sensors_core_init(&state->core, ec_dev);

	/* Retrieve FIFO information */
	state->core.param.cmd = MOTIONSENSE_CMD_FIFO_INFO;
	/* If it fails, just assume the FIFO is not supported.
	 * For other errors, the other sensor drivers would have noticed
	 * already.
	 */
	if (send_motion_host_cmd(&state->core, NULL, 0))
		return -ENODEV;

	/* Allocate the full fifo.
	 * We need to copy the whole FIFO to set timestamps properly *
	 */
	state->ring = devm_kmalloc(&pdev->dev,
			sizeof(struct ec_response_motion_sense) *
			state->core.resp.fifo_info.size, GFP_KERNEL);
	if (state->ring == NULL)
		return -ENOMEM;

	/* Allocate the temporary buffer
	 * We don't need more than the maximal amount of
	 * data the EC can send.
	 */
	state->ec_samples = devm_kmalloc(&pdev->dev, ec_device->max_response,
			GFP_KERNEL);
	if (state->ec_samples == NULL)
		return -ENOMEM;

	indio_dev->channels = cros_ec_ring_channels;
	indio_dev->num_channels = ARRAY_SIZE(cros_ec_ring_channels);

	indio_dev->dev.parent = &pdev->dev;
	indio_dev->info = &ec_sensors_info;
	indio_dev->name = pdev->name;

	state->trig = devm_iio_trigger_alloc(&pdev->dev,
			"%s-trigger%d", indio_dev->name, indio_dev->id);
	if (!state->trig)
		return -ENOMEM;
	state->trig->dev.parent = &pdev->dev;
	iio_trigger_set_drvdata(state->trig, indio_dev);

	ret = iio_trigger_register(state->trig);
	if (ret)
		return ret;

	ret = iio_triggered_buffer_setup(indio_dev, NULL,
				         cros_ec_ring_handler, NULL);
	if (ret < 0)
		return ret;

	ret = iio_device_register(indio_dev);
	if (ret < 0)
		return ret;

	/* register the notifier that will act as a top half interrupt. */
	state->notifier.notifier_call = cros_ec_ring_event;
	ret = blocking_notifier_chain_register(&ec_device->event_notifier,
					       &state->notifier);
	if (ret < 0)
		dev_warn(&indio_dev->dev, "failed to register notifier\n");
	return ret;
}

static int cros_ec_ring_remove(struct platform_device *pdev)
{
	struct iio_dev *indio_dev = platform_get_drvdata(pdev);
	struct cros_ec_sensors_ring_state *state = iio_priv(indio_dev);

	iio_device_unregister(indio_dev);

	/* Unconfigure and free buffer. */
	iio_buffer_unregister(indio_dev);
	iio_triggered_buffer_cleanup(indio_dev);
	if (state->trig) {
		iio_trigger_unregister(state->trig);
		iio_trigger_free(state->trig);
	}
	return 0;
}

static const struct platform_device_id cros_ec_ring_ids[] = {
	{
		.name = "cros-ec-ring",
	},
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(platform, cros_ec_ring_ids);

static struct platform_driver cros_ec_ring_platform_driver = {
	.driver = {
		.name	= "cros-ec-ring",
		.owner	= THIS_MODULE,
	},
	.probe		= cros_ec_ring_probe,
	.remove		= cros_ec_ring_remove,
	.id_table	= cros_ec_ring_ids,
};
module_platform_driver(cros_ec_ring_platform_driver);

MODULE_DESCRIPTION("ChromeOS EC sensor hub ring driver");
MODULE_LICENSE("GPL");
