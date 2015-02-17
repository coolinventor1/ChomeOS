/******************************************************************************
* Copyright (C) 2015 Broadcom Corporation
*
* @file   /kernel/include/linux/broadcom/bcm-bt-lpm.h
*
* Copyright (C) 2015 Broadcom Corporation.
*
*  This program is free software; you can redistribute it and/or modify
*  it under the terms of the GNU General Public License as published by
*  the Free Software Foundation; either version 2 of the License, or
*  (at your option) any later version.
*
*  This program is distributed in the hope that it will be useful,
*  but WITHOUT ANY WARRANTY; without even the implied warranty of
*  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
*  GNU General Public License for more details.
*
*  You should have received a copy of the GNU General Public License
*  along with this program; if not, write to the Free Software
*  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*
*/

/*
 * Broadcom Bluetooth rfkill power control via GPIO.
 */

#include <linux/platform_device.h>
#include <linux/pm_wakeup.h>
#include <linux/serial_core.h>

/* typedefs for fuctions pointers */
typedef void (*wake_host_device)(unsigned int host_wake, unsigned int polarity,
	struct wakeup_source *wake_source);

typedef void (*wake_bt_device)(struct uart_port *uport);

/* Broadcom BT API to register BT LPM driver. */
extern wake_host_device brcm_bt_lpm_register_driver(
	wake_bt_device wake_device_cb);

