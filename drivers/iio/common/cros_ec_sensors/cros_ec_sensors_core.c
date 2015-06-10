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

int cros_ec_sensors_core_init(struct cros_ec_sensors_core_state *state,
			      struct cros_ec_dev *ec)
{
	state->ec = ec->ec_dev;
	mutex_init(&state->cmd_lock);
	/* Set up the host command structure. */
	state->msg.version = 2;
	state->msg.command = EC_CMD_MOTION_SENSE_CMD + ec->cmd_offset;
	state->msg.outdata = (u8 *)&state->param;
	state->msg.outsize = sizeof(struct ec_params_motion_sense);
	state->msg.indata = (u8 *)&state->resp;
	state->msg.insize = sizeof(struct ec_response_motion_sense);

	return 0;
}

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
			 u8* resp, int len)
{
	int ret;
	if (resp != NULL) {
		BUG_ON(len == 0);
		state->msg.indata = resp;
		state->msg.insize = len;
	}
	/* Send host command. */
	ret = cros_ec_cmd_xfer_status(state->ec, &state->msg);

	if (resp != NULL) {
		state->msg.indata = (u8 *)&state->resp;
		state->msg.insize = sizeof(struct ec_response_motion_sense);
	}
	/* Send host command. */
	if (ret > 0)
		/* We have some data */
		return 0;
	else
		return -EIO;
}


