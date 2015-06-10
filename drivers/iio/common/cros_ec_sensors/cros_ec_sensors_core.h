/*
 * ChromeOS EC sensor hub
 *
 * Copyright (C) 2015 Google, Inc
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef __CROS_EC_SENSORS_CORE_H
#define __CROS_EC_SENSORS_CORE_H
#endif  /* __CROS_EC_SENSORS_CORE_H */

/* State data for ec_sensors iio driver. */
struct cros_ec_sensors_core_state {
	struct cros_ec_device *ec;
	/*
	 *  Location to store command and response to the EC.
	 */
	struct mutex cmd_lock;

	/*
	 * Statically allocated command structure that holds parameters
	 * and response.
	 */
	struct cros_ec_command msg;
	struct ec_params_motion_sense param;
	struct ec_response_motion_sense resp;

};

#define CROS_EC_SENSORS_LOCK(_state) \
	mutex_lock(&(_state)->core.cmd_lock)
#define CROS_EC_SENSORS_UNLOCK(_state) \
	mutex_unlock(&(_state)->core.cmd_lock)

/* Basic initialization of the core structure. */
int cros_ec_sensors_core_init(struct cros_ec_sensors_core_state *state,
			      struct cros_ec_dev *ec);
/*
 * send_motion_host_cmd - send motion sense host command
 *
 * @st Pointer to state information for device.
 * @resp: if !NULL, provide the buffer for response.
 * @len: if resp !NULL, the expected amount of data.
 * @return 0 if ok, -ve on error.
 *
 * Note, when called, the sub-command is assumed to be set in param->cmd.
 */
int send_motion_host_cmd(struct cros_ec_sensors_core_state *state,
		         u8* resp, int len);



