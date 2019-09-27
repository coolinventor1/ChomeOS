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

/* State used for cros_ec_ring_fix_overflow */
struct cros_ec_sensors_ec_overflow_state {
	s64 offset;
	s64 last;
};

/* Length of the filter, how long to remember entries for */
#define CROS_EC_SENSORHUB_TS_HISTORY_SIZE 64

/**
 * struct cros_ec_sensors_ts_filter_state - Timestamp filetr state.
 *
 * @x_offset: x is EC interrupt time. x_offset its last value.
 * @y_offset: y is the difference between AP and EC time, y_offset its last
 *            value.
 * @x_history: The past history of x, relative to x_offset.
 * @y_history: The past history of y, relative to y_offset.
 * @m_history: rate between y and x.
 * @history_len: Amount of valid historic data in the arrays.
 * @temp_buf: Temporary buffer used when updating the filter.
 * @median_m: median value of m_history
 * @median_error: final error to apply to AP interrupt timestamp to get the
 *                "true timestamp" the event occurred.
 */
struct cros_ec_sensors_ts_filter_state {
	s64 x_offset, y_offset;
	s64 x_history[CROS_EC_SENSORHUB_TS_HISTORY_SIZE];
	s64 y_history[CROS_EC_SENSORHUB_TS_HISTORY_SIZE];
	s64 m_history[CROS_EC_SENSORHUB_TS_HISTORY_SIZE];
	int history_len;

	s64 temp_buf[CROS_EC_SENSORHUB_TS_HISTORY_SIZE];

	s64 median_m;
	s64 median_error;
};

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

	/* Used for timestamp spreading calculations when a batch shows up */
	s64 penultimate_batch_timestamp[CROS_EC_SENSOR_MAX];
	int penultimate_batch_len[CROS_EC_SENSOR_MAX];
	s64 last_batch_timestamp[CROS_EC_SENSOR_MAX];
	int last_batch_len[CROS_EC_SENSOR_MAX];
	s64 newest_sensor_event[CROS_EC_SENSOR_MAX];

	struct cros_ec_sensors_ec_overflow_state overflow_a;
	struct cros_ec_sensors_ec_overflow_state overflow_b;

	struct cros_ec_sensors_ts_filter_state filter;

	/*
	 * The timestamps reported from the EC have low jitter.
	 * Timestamps also come before every sample.
	 * Set either by feature bits coming from the EC or userspace.
	 */
	bool tight_timestamps;

	/*
	 * Statistics used to compute shaved time. This occures when
	 * timestamp interpolation from EC time to AP time accidentally
	 * puts timestamps in the future. These timestamps are clamped
	 * to `now` and these count/total_ns maintain the statistics for
	 * how much time was removed in a given period..
	 */
	s32 future_timestamp_count;
	s64 future_timestamp_total_ns;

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

#if IS_ENABLED(CONFIG_IIO_CROS_EC_SENSORS_RING)
#define CROS_EC_SENSOR_BROADCAST (CROS_EC_SENSOR_MAX - 1)
typedef int (*cros_ec_sensorhub_push_samples_cb_t)(
		struct iio_dev *indio_dev,
		struct cros_ec_sensors_ring_sample *sample);

int cros_ec_sensorhub_register_push_sample(
		struct cros_ec_sensorhub *sensor_hub,
		struct iio_dev *indio_dev,
		cros_ec_sensorhub_push_samples_cb_t cb);
void cros_ec_sensorhub_unregister_push_sample(
		struct cros_ec_sensorhub *sensor_hub);
#endif


int cros_ec_sensorhub_ring_add(struct cros_ec_sensorhub *sensor_hub);
int cros_ec_sensorhub_ring_remove(struct cros_ec_sensorhub *sensor_hub);
int cros_ec_sensorhub_ring_fifo_enable(
		struct cros_ec_sensorhub *sensorhub,
		bool on);

#endif   /* __LINUX_PLATFORM_DATA_CROS_EC_SENSORHUB_H */
