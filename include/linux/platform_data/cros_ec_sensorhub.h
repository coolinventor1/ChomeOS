/* SPDX-License-Identifier: GPL-2.0 */
/*
 * cros_ec_sensorhub- Chrome OS EC MEMS Sensor Hub driver.
 *
 * Copyright (C) 2019 Google, Inc
 */

#ifndef __LINUX_PLATFORM_DATA_CROS_EC_SENSORHUB_H
#define __LINUX_PLATFORM_DATA_CROS_EC_SENSORHUB_H

#include <linux/platform_data/cros_ec_commands.h>

/**
 * struct cros_ec_sensor_platform - ChromeOS EC sensor platform information.
 * @sensor_num: Id of the sensor, as reported by the EC.
 */
struct cros_ec_sensor_platform {
	u8 sensor_num;
};

struct iio_dev;

/**
 * typedef cros_ec_sensorhub_push_data_cb_t - Callback function to send datum
 *     to specific sensors
 *
 * @indio_dev: The IIO device that will process the sample.
 * @data: vector array of the ring sample.
 * @timestamp: Timestamp in host timespace when the sample was acquired by
 *             the EC.
 */
typedef int (*cros_ec_sensorhub_push_data_cb_t)(
		struct iio_dev *indio_dev,
		s16 *data,
		s64 timestamp);

struct cros_ec_sensorhub_sensor_push_data {
	struct iio_dev *indio_dev;
	cros_ec_sensorhub_push_data_cb_t push_data_cb;
};

enum {
	CROS_EC_SENSOR_LAST_TS,
	CROS_EC_SENSOR_NEW_TS,
	CROS_EC_SENSOR_ALL_TS
};

#define CROS_EC_SENSOR_MAX 16

struct __ec_todo_packed cros_ec_fifo_info {
	struct ec_response_motion_sense_fifo_info info;
	uint16_t lost[CROS_EC_SENSOR_MAX];
};

struct cros_ec_sensors_ring_sample {
	uint8_t sensor_id;
	uint8_t flag;
	int16_t  vector[3];
	s64      timestamp;
} __packed;

/*
 * struct cros_ec_sensorhub - Sensor Hub device data.
 */
struct cros_ec_sensorhub {
	/* Device object, mostly used for logging. */
	struct device *dev;

	/* Embedded Controller where the hub is located. */
	struct cros_ec_dev *ec;

	/* Structure to send FIFO requests. */
	struct cros_ec_command *msg;
	struct ec_params_motion_sense *params;
	struct ec_response_motion_sense *resp;
	struct mutex cmd_lock;

	/* Notifier to kick the FIFO interrupt */
	struct notifier_block notifier;

	/* Preprocessed ring to send to kfifos */
	struct cros_ec_sensors_ring_sample *ring;

	ktime_t fifo_timestamp[CROS_EC_SENSOR_ALL_TS];
	struct cros_ec_fifo_info fifo_info;
	int    fifo_size;

	/*
	 * Dynamic array to be able to spread datum to iio sensor objects.
	 */
	struct cros_ec_sensorhub_sensor_push_data push_data[CROS_EC_SENSOR_MAX];
};

int cros_ec_sensorhub_register_push_data(
		struct cros_ec_sensorhub *sensor_hub,
		u8 sensor_num,
		struct iio_dev *indio_dev,
		cros_ec_sensorhub_push_data_cb_t cb);
void cros_ec_sensorhub_unregister_push_data(
		struct cros_ec_sensorhub *sensor_hub,
		u8 sensor_num);

int cros_ec_sensorhub_ring_add(struct cros_ec_sensorhub *sensor_hub);
int cros_ec_sensorhub_ring_remove(struct cros_ec_sensorhub *sensor_hub);
int cros_ec_sensorhub_ring_fifo_enable(
		struct cros_ec_sensorhub *sensorhub,
		bool on);

#endif   /* __LINUX_PLATFORM_DATA_CROS_EC_SENSORHUB_H */
