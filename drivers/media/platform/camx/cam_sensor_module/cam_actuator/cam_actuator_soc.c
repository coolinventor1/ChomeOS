// SPDX-License-Identifier: GPL-2.0-only
/* Copyright (c) 2017-2018, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/of.h>
#include <linux/of_gpio.h>
#include <cam_sensor_cmn_header.h>
#include <cam_sensor_util.h>
#include <cam_sensor_io.h>
#include <cam_req_mgr_util.h>
#include "cam_actuator_soc.h"
#include "cam_soc_util.h"

void cam_actuator_release_dt_resources(struct cam_actuator_ctrl_t *a_ctrl)
{
	struct cam_actuator_soc_private *soc_private;

	if (!a_ctrl) {
		CAM_ERR(CAM_ACTUATOR, "Actuator ctrl is NULL!");
		return;
	}

	if (a_ctrl->soc_info.gpio_data) {
		soc_private = (struct cam_actuator_soc_private *)a_ctrl->soc_info.soc_private;
		cam_sensor_util_release_gpio_pin_tbl(soc_private->power_info.gpio_num_info);
	}

	cam_soc_util_release_dt_properties(&a_ctrl->soc_info);

	mutex_destroy(&(a_ctrl->actuator_mutex));
}

int32_t cam_actuator_parse_dt(struct cam_actuator_ctrl_t *a_ctrl,
	struct device *dev)
{
	int32_t                         rc = 0;
	struct cam_hw_soc_info          *soc_info = &a_ctrl->soc_info;
	struct cam_actuator_soc_private *soc_private =
		(struct cam_actuator_soc_private *)a_ctrl->soc_info.soc_private;
	struct cam_sensor_power_ctrl_t  *power_info = &soc_private->power_info;
	struct device_node              *of_node = NULL;

	/* Initialize mutex */
	mutex_init(&(a_ctrl->actuator_mutex));

	rc = cam_soc_util_get_dt_properties(soc_info);
	if (rc < 0) {
		CAM_ERR(CAM_ACTUATOR, "parsing common soc dt(rc %d)", rc);
		goto actuator_mutex_destroy;
	}

	of_node = soc_info->dev->of_node;

	if (a_ctrl->io_master_info.master_type == CCI_MASTER) {
		rc = of_property_read_u32(of_node, "cci-master",
			&(a_ctrl->cci_i2c_master));
		CAM_DBG(CAM_ACTUATOR, "cci-master %d, rc %d",
			a_ctrl->cci_i2c_master, rc);
		if ((rc < 0) || (a_ctrl->cci_i2c_master >= MASTER_MAX)) {
			CAM_ERR(CAM_ACTUATOR,
				"Wrong info: rc: %d, dt CCI master:%d",
				rc, a_ctrl->cci_i2c_master);
			rc = -EFAULT;
			goto release_actuator_dt_resources;
		}

		rc = of_property_read_u32(of_node, "cci-device",
			&a_ctrl->cci_num);
		CAM_DBG(CAM_ACTUATOR, "cci-device %d, rc %d",
			a_ctrl->cci_num, rc);
		if (rc < 0) {
			/* Set default master 0 */
			a_ctrl->cci_num = CCI_DEVICE_0;
			rc = 0;
		}
		a_ctrl->io_master_info.cci_client->cci_device = a_ctrl->cci_num;
	}

	if (!soc_info->gpio_data) {
		CAM_INFO(CAM_ACTUATOR, "No GPIO found");
		return 0;
	}

	if (!soc_info->gpio_data->cam_gpio_common_tbl_size) {
		CAM_ERR(CAM_ACTUATOR, "No GPIO found. Releasing actuator dt data");
		rc = -EINVAL;
		goto release_actuator_dt_resources;
	}

	rc = cam_sensor_util_init_gpio_pin_tbl(soc_info,
		&power_info->gpio_num_info);
	if ((rc < 0) || (!power_info->gpio_num_info)) {
		CAM_ERR(CAM_ACTUATOR, "No/Error Actuator GPIOs");
		rc = -EINVAL;
		goto release_actuator_dt_resources;
	}

	return 0;

release_actuator_dt_resources:
	cam_soc_util_release_dt_properties(&a_ctrl->soc_info);
actuator_mutex_destroy:
	mutex_destroy(&(a_ctrl->actuator_mutex));

	return rc;
}
