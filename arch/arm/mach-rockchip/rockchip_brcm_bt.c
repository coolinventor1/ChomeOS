/*
 * Broadcom Bluetooth configurations for Rockchip platform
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

#include <linux/broadcom/brcm_bt_lpm.h>
#include <linux/serial_8250.h>

static wake_bt_device bt_device_wake;

/*
 * Function to handle Wake IRQ from BT controller. For RK
 * platform, toggle the ARM wakelock to wake/sleep 8250 UART
 */
void rk_bt_wake_device(unsigned int host_signal, unsigned int polarity,
	struct wakeup_source *wake_source)
{
	if (host_signal == polarity) /* HOST_WAKE Asserted */
		__pm_stay_awake(wake_source);
	else
		__pm_relax(wake_source);
}

/*
 * Function called by UART before Tx activity. Call the function
 * pointer for waking up BT device.
 */
void rk_bt_wake_peer(struct uart_port *port)
{
	if (port->line != 0) /* Not BT UART */
		return;
	if (bt_device_wake)
		(*bt_device_wake)(port);
}

/* Init function called by rockship.c */
void rk_brcm_bt_init(struct platform_device *p_dev)
{
	serial8250_set_wake_peer(0, rk_bt_wake_peer);
	bt_device_wake = NULL;
}
EXPORT_SYMBOL(rk_brcm_bt_init);

/* 
 * Register function will registers the BT_DEV_WAKE callback
 * and returns a pointer to wake host for BT_HOST_WAKE IRQ
 */
wake_host_device brcm_bt_lpm_register_driver(wake_bt_device wake_device_cb)
{
	bt_device_wake = wake_device_cb;
	return rk_bt_wake_device;
}
EXPORT_SYMBOL(brcm_bt_lpm_register_driver);

