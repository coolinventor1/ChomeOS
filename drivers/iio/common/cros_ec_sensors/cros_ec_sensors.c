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

static char *cros_ec_loc[] = {
	"base",		/* MOTIONSENSE_LOC_BASE */
	"lid",		/* MOTIONSENSE_LOC_LID */
	"unknown",
};

enum {
	X,
	Y,
	Z,
	MAX_AXIS,
};

#define MAX_CHANNELS (MAX_AXIS + 1)
#define SAMPLE_SIZE  (round_up(sizeof(s16) * MAX_AXIS, sizeof(s64)) + \
		      sizeof(s64))

/* ADC counts per 1G. */
#define ACCEL_G 1024

enum accel_data_format {
	RAW,
	CALIBRATED,
};

/*
 * Scalar to use for the calibration scale. Typically the calibration
 * scale is a float near 1.0, but to avoid floating point, we will multiply
 * the calibration scale by this scalar. Using a power of 2 is more efficient.
 */
#define CALIB_SCALE_SCALAR 1024

typedef int (*read_ec_sensors_data_t)(struct iio_dev *indio_dev,
		unsigned long scan_mask, s16 *data,
		enum accel_data_format ret_format);

/* State data for ec_sensors iio driver. */
struct cros_ec_sensors_state {
	/* Shared by all sensors */
	struct cros_ec_sensors_core_state core;

	/* Type of sensor */
	enum motionsensor_type type;

	/* Pointer to function used for accessing sensors values. */
	read_ec_sensors_data_t read_ec_sensors_data;

	/*
	 * Calibration parameters. Note that trigger captured data will always
	 * provide the calibrated values.
	 */
	struct calib_data {
		int scale;
		int offset;
	} calib[MAX_AXIS];

	/*
	 * Static array to hold data from a single capture. For each
	 * channel we need 2 bytes, except for the timestamp. The timestamp
	 * is always last and is always 8-byte aligned.
	 */
	u8 samples[SAMPLE_SIZE];
};

/*
 * idx_to_reg - convert sensor index into offset in shared memory region.
 *
 * @st: private data
 * @idx: sensor index (should be element of enum sensor_index)
 * @return address to read at.
 */
static unsigned idx_to_reg(struct cros_ec_sensors_state *state,
			   unsigned idx)
{
	/*
	 * When using LPC interface, only space for 2 Accel and one Gyro.
	 */
	if (state->type == MOTIONSENSE_TYPE_ACCEL)
		return EC_MEMMAP_ACC_DATA + sizeof(u16) *
			(idx + state->core.param.info.sensor_num * MAX_AXIS);
	else
		return EC_MEMMAP_GYRO_DATA + sizeof(u16) * idx;
}

/*
 * apply_calibration - apply calibration to raw data from a sensor
 *
 * @st Pointer to state information for device.
 * @data Raw data to convert.
 * @sensor_id The sensor id that the data belongs to.
 * @return calibrated value
 *
 * The processed value can be calculated as:
 * processed = (raw * calib_scale/CALIB_SCALE_SCALAR) + calib_offset.
 */
static s16 apply_calibration(struct cros_ec_sensors_state *state,
			     s16 data, unsigned sensor_id)
{
	return (data * state->calib[sensor_id].scale / CALIB_SCALE_SCALAR) +
		state->calib[sensor_id].offset;
}

/*
 * read_ec_until_not_busy - read from EC status byte until it reads not busy.
 *
 * @st Pointer to state information for device.
 * @return 8-bit status if ok, -ve on error
 */
static int read_ec_until_not_busy(struct cros_ec_sensors_state *state)
{
	struct cros_ec_device *ec = state->core.ec;
	u8 status;
	int attempts = 0;

	ec->cmd_read_u8(state->core.ec, EC_MEMMAP_ACC_STATUS, &status);
	while (status & EC_MEMMAP_ACC_STATUS_BUSY_BIT) {
		/* Give up after enough attempts, return error. */
		if (attempts++ >= 50)
			return -EIO;

		/* Small delay every so often. */
		if (attempts % 5 == 0)
			msleep(25);

		ec->cmd_read_u8(state->core.ec, EC_MEMMAP_ACC_STATUS, &status);
	}

	return status;
}

/*
 * read_ec_sensors_data_unsafe - read acceleration data from EC shared memory.
 *
 * @st Pointer to state information for device.
 * @scan_mask Bitmap of the sensor indices to scan.
 * @data Location to store data.
 * @ret_format Return data format (RAW or CALIBRATED)
 *
 * Note this is the unsafe function for reading the EC data. It does not
 * guarantee that the EC will not modify the data as it is being read in.
 */
static void read_ec_sensors_data_unsafe(struct iio_dev *indio_dev,
			 unsigned long scan_mask, s16 *data,
			 enum accel_data_format ret_format)
{
	struct cros_ec_sensors_state *state = iio_priv(indio_dev);
	struct cros_ec_device *ec = state->core.ec;
	unsigned i = 0;

	/*
	 * Read all sensors enabled in scan_mask. Each value is 2
	 * bytes.
	 */
	for_each_set_bit(i, &scan_mask, indio_dev->masklength) {
		ec->cmd_read_u16(state->core.ec, idx_to_reg(state, i), data);

		/* Calibrate the data if desired. */
		if (ret_format == CALIBRATED)
			*data = apply_calibration(state, *data, i);

		data++;
	}
}

/*
 * read_ec_sensors_data - read acceleration data from EC shared memory.
 *
 * @st Pointer to state information for device.
 * @scan_mask Bitmap of the sensor indices to scan.
 * @data Location to store data.
 * @ret_format Return data format (RAW or CALIBRATED)
 * @return 0 if ok, -ve on error
 *
 * Note: this is the safe function for reading the EC data. It guarantees
 * that the data sampled was not modified by the EC while being read.
 */
static int read_ec_sensors_data_lpc(struct iio_dev *indio_dev,
			      unsigned long scan_mask, s16 *data,
			      enum accel_data_format ret_format)
{
	struct cros_ec_sensors_state *state = iio_priv(indio_dev);
	struct cros_ec_device *ec = state->core.ec;
	u8 samp_id = 0xff, status = 0;
	int attempts = 0;

	/*
	 * Continually read all data from EC until the status byte after
	 * all reads reflects that the EC is not busy and the sample id
	 * matches the sample id from before all reads. This guarantees
	 * that data read in was not modified by the EC while reading.
	 */
	while ((status & (EC_MEMMAP_ACC_STATUS_BUSY_BIT |
			  EC_MEMMAP_ACC_STATUS_SAMPLE_ID_MASK)) != samp_id) {
		/* If we have tried to read too many times, return error. */
		if (attempts++ >= 5)
			return -EIO;

		/* Read status byte until EC is not busy. */
		status = read_ec_until_not_busy(state);
		if (status < 0)
			return status;

		/*
		 * Store the current sample id so that we can compare to the
		 * sample id after reading the data.
		 */
		samp_id = status & EC_MEMMAP_ACC_STATUS_SAMPLE_ID_MASK;

		/* Read all EC data, format it, and store it into data. */
		read_ec_sensors_data_unsafe(indio_dev, scan_mask, data,
					  ret_format);

		/* Read status byte. */
		ec->cmd_read_u8(state->core.ec, EC_MEMMAP_ACC_STATUS, &status);
	}

	return 0;
}

static int read_ec_sensors_data_cmd(struct iio_dev *indio_dev,
			      unsigned long scan_mask, s16 *data,
			      enum accel_data_format ret_format)
{
	struct cros_ec_sensors_state *state = iio_priv(indio_dev);
	int ret;
	unsigned i = 0;

	/*
	 * read all sensor data through a command.
	 */
	state->core.param.cmd = MOTIONSENSE_CMD_DATA;
	ret = send_motion_host_cmd(&state->core, NULL, 0);
	if (ret != 0) {
		dev_warn(&indio_dev->dev, "Unable to read sensor data\n");
		return ret;
	}

	for_each_set_bit(i, &scan_mask, indio_dev->masklength) {
			*data = state->core.resp.data.data[i];
		/* Calibrate the data if desired. */
		if (ret_format == CALIBRATED)
			*data = apply_calibration(state, *data, i);

		data++;
	}
	return 0;
}


static int ec_sensors_read(struct iio_dev *indio_dev,
			  struct iio_chan_spec const *chan,
			  int *val, int *val2, long mask)
{
	struct cros_ec_sensors_state *state = iio_priv(indio_dev);
	s16 data = 0;
	int ret = IIO_VAL_INT, sensor_num;

	CROS_EC_SENSORS_LOCK(state);

	switch (mask) {
	case IIO_CHAN_INFO_RAW:
		if (state->read_ec_sensors_data(indio_dev,
					(1 << chan->scan_index),
					&data, RAW) < 0)
			ret = -EIO;
		*val = (s16)data;
		break;
	case IIO_CHAN_INFO_PROCESSED:
		if (state->read_ec_sensors_data(indio_dev,
					(1 << chan->scan_index),
					&data, CALIBRATED) < 0)
			ret = -EIO;
		*val = (s16)data;
		break;
	case IIO_CHAN_INFO_SCALE:
		*val = ACCEL_G;
		break;
	case IIO_CHAN_INFO_CALIBSCALE:
		*val = state->calib[chan->scan_index].scale;
		break;
	case IIO_CHAN_INFO_CALIBBIAS:
		*val = state->calib[chan->scan_index].offset;
		break;
	case IIO_CHAN_INFO_SAMP_FREQ:
		state->core.param.cmd = MOTIONSENSE_CMD_EC_RATE;
		/* save sensor_num value */
		sensor_num = state->core.param.info.sensor_num;
		state->core.param.ec_rate.data = EC_MOTION_SENSE_NO_VALUE;

		if (send_motion_host_cmd(&state->core, NULL, 0))
			ret = -EIO;
		else
			*val = state->core.resp.ec_rate.ret;
		state->core.param.info.sensor_num = sensor_num;
		break;
	case IIO_CHAN_INFO_PEAK_SCALE:
		state->core.param.cmd = MOTIONSENSE_CMD_SENSOR_RANGE;
		state->core.param.sensor_range.data = EC_MOTION_SENSE_NO_VALUE;
		if (send_motion_host_cmd(&state->core, NULL, 0))
			ret = -EIO;
		else
			*val = state->core.resp.sensor_range.ret;
		break;
	case IIO_CHAN_INFO_FREQUENCY:
		state->core.param.cmd = MOTIONSENSE_CMD_SENSOR_ODR;
		state->core.param.sensor_odr.data = EC_MOTION_SENSE_NO_VALUE;
		if (send_motion_host_cmd(&state->core, NULL, 0))
			ret = -EIO;
		else
			*val = state->core.resp.sensor_odr.ret;
		break;
	default:

		break;
	}
	CROS_EC_SENSORS_UNLOCK(state);
	return ret;
}

static int ec_sensors_write(struct iio_dev *indio_dev,
			       struct iio_chan_spec const *chan,
			       int val, int val2, long mask)
{
	struct cros_ec_sensors_state *state = iio_priv(indio_dev);
	int ret = 0, sensor_num;

	CROS_EC_SENSORS_LOCK(state);

	switch (mask) {
	case IIO_CHAN_INFO_CALIBSCALE:
		state->calib[chan->scan_index].scale = val;
		break;
	case IIO_CHAN_INFO_CALIBBIAS:
		state->calib[chan->scan_index].offset = val;
		break;
	case IIO_CHAN_INFO_SAMP_FREQ:
		state->core.param.cmd = MOTIONSENSE_CMD_EC_RATE;
		/* save sensor_num value */
		sensor_num = state->core.param.info.sensor_num;
		state->core.param.ec_rate.data = val;

		if (send_motion_host_cmd(&state->core, NULL, 0))
			ret = -EIO;
		state->core.param.info.sensor_num = sensor_num;
		break;
	case IIO_CHAN_INFO_PEAK_SCALE:
		state->core.param.cmd = MOTIONSENSE_CMD_SENSOR_RANGE;
		state->core.param.sensor_range.data = val;

		/* Always roundup, so caller gets at least what it asks for. */
		state->core.param.sensor_range.roundup = 1;

		if (send_motion_host_cmd(&state->core, NULL, 0))
			ret = -EIO;
		break;
	case IIO_CHAN_INFO_FREQUENCY:
		state->core.param.cmd = MOTIONSENSE_CMD_SENSOR_ODR;
		state->core.param.sensor_odr.data = val;

		/* Always roundup, so caller gets at least what it asks for. */
		state->core.param.sensor_odr.roundup = 1;

		if (send_motion_host_cmd(&state->core, NULL, 0))
			ret = -EIO;
		break;
	default:
		ret = -EINVAL;
		break;
	}

	CROS_EC_SENSORS_UNLOCK(state);
	return ret;
}

static const struct iio_info ec_sensors_info = {
	.read_raw = &ec_sensors_read,
	.write_raw = &ec_sensors_write,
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
static irqreturn_t accel_capture(int irq, void *p)
{
	struct iio_poll_func *pf = p;
	struct iio_dev *indio_dev = pf->indio_dev;
	struct cros_ec_sensors_state *state = iio_priv(indio_dev);

	CROS_EC_SENSORS_LOCK(state);
	/* Clear capture data. */
	memset(state->samples, 0, indio_dev->scan_bytes);

	/*
	 * Read data based on which channels are enabled in scan mask. Note
	 * that on a capture we are always reading the calibrated data.
	 */
	state->read_ec_sensors_data(indio_dev, *(indio_dev->active_scan_mask),
			   (s16 *)state->samples, CALIBRATED);

	/* Store the timestamp last 8 bytes of data. */
	if (indio_dev->scan_timestamp)
		*(s64 *)&state->samples[round_down(indio_dev->scan_bytes -
						sizeof(s64),
					sizeof(s64))] = iio_get_time_ns();

	iio_push_to_buffers(indio_dev, state->samples);

	/*
	 * Tell the core we are done with this trigger and ready for the
	 * next one.
	 */
	iio_trigger_notify_done(indio_dev->trig);
	CROS_EC_SENSORS_UNLOCK(state);

	return IRQ_HANDLED;
}

#if CONFIG_IIO_CROS_EC_SENSORS_RING
static ssize_t cros_ec_sensors_flush(struct iio_dev *indio_dev,
		uintptr_t private, const struct iio_chan_spec
		*chan, const char *buf,
		size_t len)
{
	struct cros_ec_sensors_state *state = iio_priv(indio_dev);
	bool flush;
	int ret = 0;

	ret = strtobool(buf, &flush);
	if (ret < 0)
		return ret;
	if (!flush)
		return -EINVAL;

	CROS_EC_SENSORS_LOCK(state);
	state->core.param.cmd = MOTIONSENSE_CMD_FIFO_FLUSH;
	ret = send_motion_host_cmd(&state->core, NULL, 0);
	if (ret != 0)
		dev_warn(&indio_dev->dev, "Unable to flush sensor\n");
	CROS_EC_SENSORS_UNLOCK(state);
	return ret ? ret : len;
}

static const struct iio_chan_spec_ext_info cros_ec_sensors_flush_info[] = {
        {
                .name = "flush",
                .shared = IIO_SHARED_BY_TYPE,
                .write = cros_ec_sensors_flush
        },
        { },
};
#endif


static int cros_ec_sensors_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cros_ec_dev *ec_dev = dev_get_drvdata(dev->parent);
	struct cros_ec_device *ec_device;
	struct iio_dev *indio_dev;
	struct cros_ec_sensors_state *state;
	struct iio_chan_spec *channel, *channels;
	int ret, i;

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

	channels = devm_kcalloc(&pdev->dev, MAX_CHANNELS,
			sizeof(struct iio_chan_spec), GFP_KERNEL);
	if (channels == NULL)
		return -ENOMEM;
	channel = channels;

	/* For each retrieve type and location */
	state->core.param.cmd = MOTIONSENSE_CMD_INFO;
	state->core.param.info.sensor_num = pdev->id;
	if (send_motion_host_cmd(&state->core, NULL, 0)) {
		dev_warn(&pdev->dev,
				"Can not access sensor %d info\n", i);
		return -EIO;
	}
	state->type = state->core.resp.info.type;
	for (i = X; i < MAX_AXIS; i++, channel++) {
		switch (state->type) {
		case MOTIONSENSE_TYPE_ACCEL:
			channel->type = IIO_ACCEL;
			break;
		case MOTIONSENSE_TYPE_GYRO:
			channel->type = IIO_ANGL_VEL;
			break;
		case MOTIONSENSE_TYPE_MAG:
			channel->type = IIO_MAGN;
			break;
		default:
			dev_warn(&pdev->dev, "unknown\n");
		}
		channel->modified = 1;
		channel->info_mask_separate =
			BIT(IIO_CHAN_INFO_RAW) |
			BIT(IIO_CHAN_INFO_PROCESSED) |
			BIT(IIO_CHAN_INFO_CALIBSCALE) |
			BIT(IIO_CHAN_INFO_CALIBBIAS);
		channel->info_mask_shared_by_type =
			BIT(IIO_CHAN_INFO_SCALE) |
			BIT(IIO_CHAN_INFO_PEAK_SCALE) |
			BIT(IIO_CHAN_INFO_FREQUENCY) |
			BIT(IIO_CHAN_INFO_SAMP_FREQ);
		channel->scan_type.sign = 's';
		channel->scan_type.realbits = 16;
		channel->scan_type.storagebits = 16;
		channel->scan_type.shift = 0;
		channel->channel2 = IIO_MOD_X + i;
		channel->extend_name =
			cros_ec_loc[state->core.resp.info.location];
		channel->scan_index = i;
#if CONFIG_IIO_CROS_EC_SENSORS_RING
		channel->ext_info = cros_ec_sensors_flush_info;
#endif
	}

	/* Timestamp */
	channel->type = IIO_TIMESTAMP;
	channel->channel = -1;
	channel->scan_index = MAX_AXIS;
	channel->scan_type.sign = 's';
	channel->scan_type.realbits = 64;
	channel->scan_type.storagebits = 64;

	indio_dev->channels = channels;
	indio_dev->num_channels = MAX_CHANNELS;

	for (i = 0; i < MAX_AXIS; i++) {
		state->calib[i].offset = 0;
		state->calib[i].scale = CALIB_SCALE_SCALAR;
	}

	/* There is only enough room for accel and gyro in the io space */
	if ((ec_device->cmd_read_u8 != NULL) &&
	    (state->type != MOTIONSENSE_TYPE_MAG))
		state->read_ec_sensors_data = read_ec_sensors_data_lpc;
	else
		state->read_ec_sensors_data = read_ec_sensors_data_cmd;

	indio_dev->dev.parent = &pdev->dev;
	indio_dev->info = &ec_sensors_info;
	indio_dev->name = pdev->name;
	indio_dev->modes = INDIO_DIRECT_MODE;

	ret = iio_triggered_buffer_setup(indio_dev, NULL,
					 accel_capture, NULL);
	if (ret < 0)
		return ret;

	ret = iio_device_register(indio_dev);
	return ret;
}

static int cros_ec_sensors_remove(struct platform_device *pdev)
{
	struct iio_dev *indio_dev = platform_get_drvdata(pdev);

	iio_device_unregister(indio_dev);

	/* Unconfigure and free buffer. */
	iio_buffer_unregister(indio_dev);
	iio_triggered_buffer_cleanup(indio_dev);
	return 0;
}

static const struct platform_device_id cros_ec_sensors_ids[] = {
	{
		.name = "cros-ec-accel",
	},
	{
		.name = "cros-ec-gyro",
	},
	{
		.name = "cros-ec-mag",
	},
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(platform, cros_ec_sensors_ids);

static struct platform_driver cros_ec_sensors_platform_driver = {
	.driver = {
		.name	= "cros-ec-sensors",
		.owner	= THIS_MODULE,
	},
	.probe		= cros_ec_sensors_probe,
	.remove		= cros_ec_sensors_remove,
	.id_table	= cros_ec_sensors_ids,
};
module_platform_driver(cros_ec_sensors_platform_driver);

MODULE_DESCRIPTION("ChromeOS EC sensor hub driver");
MODULE_LICENSE("GPL");
