// SPDX-License-Identifier: GPL-2.0-only
/* Copyright (c) 2019, The Linux Foundation. All rights reserved.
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
#include <linux/pwm.h>
#if defined(CONFIG_ARCH_SM6150)
#include <linux/leds-qpnp-flash.h>
#endif
#include "cam_ir_led_soc.h"
#include "cam_res_mgr_api.h"

void cam_ir_led_release_dt_data(struct cam_hw_soc_info *soc_info)
{
	if (!soc_info) {
		CAM_ERR(CAM_IR_LED, "SoC info is NULL!");
	}
	cam_soc_util_release_dt_properties(soc_info);
	kfree(soc_info->soc_private);
}

int cam_ir_led_get_dt_data(struct cam_ir_led_ctrl *ictrl,
	struct cam_hw_soc_info *soc_info)
{
	int32_t rc = 0;

	if (!ictrl) {
		CAM_ERR(CAM_IR_LED, "NULL ir_led control structure");
		return -EINVAL;
	}

	rc = cam_soc_util_get_dt_properties(soc_info);
	if (rc < 0) {
		CAM_ERR(CAM_IR_LED, "get_dt_properties failed rc %d", rc);
		return rc;
	}

	soc_info->soc_private =
		kzalloc(sizeof(struct cam_ir_led_private_soc), GFP_KERNEL);
	if (!soc_info->soc_private) {
		CAM_ERR(CAM_IR_LED, "soc_info->soc_private is NULL");
		rc = -ENOMEM;
		goto release_dt_prop_resources;
	}

	if (of_property_read_bool(soc_info->dev->of_node, "pwms")) {
#if defined(CONFIG_ARCH_SM6150)
		ictrl->pwm_dev = of_pwm_get(ictrl->pdev->dev.of_node, NULL);
		if (ictrl->pwm_dev == NULL)
			CAM_ERR(CAM_IR_LED, "Cannot get PWM device");
#endif
		ictrl->ir_led_driver_type = IR_LED_DRIVER_PMIC;
	} else {
		ictrl->ir_led_driver_type = IR_LED_DRIVER_GPIO;
	}

	return 0;

release_dt_prop_resources:
	cam_soc_util_release_dt_properties(soc_info);
	return rc;
}
