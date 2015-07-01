/*
 *  Bluetooth BCM UART Driver Header
 *
 *  Copyright (c) 2015 Broadcom Corporation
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
 */

/* Callbacks from the driver into the protocol */
struct btbcm_uart_callbacks {
	void *context;	/* protocol instance context */
	char name[64];	/* protocol tty device, for example, ttyS0 */

	/* client callbacks */
	void (*suspend)(void *context);
	void (*resume)(void *context);
	void (*wakeup)(void *context);
};

/* Driver parameters retrieved from the DT or ACPI */
struct btbcm_uart_params {
	bool configure_sleep;
	int manual_fc;
	int dev_wake_active_low;
	int bt_wake_active_low;
	int idle_timeout_in_secs;
	int oper_speed;
	bool configure_audio;
	int pcm_clockmode;
	int pcm_fillmethod;
	int pcm_fillnum;
	int pcm_fillvalue;
	int pcm_incallbitclock;
	int pcm_lsbfirst;
	int pcm_rightjustify;
	int pcm_routing;
	int pcm_shortframesync;
	int pcm_syncmode;
};

/* Actions on the BTBCM_UART driver
 */

/* Configure protocol callbacks */
void *btbcm_uart_set_callbacks(struct btbcm_uart_callbacks *pc);

/* Reset protocol callbacks */
void btbcm_uart_reset_callbacks(void *device_context);

/* Retrieve BT device parameters */
void btbcm_uart_get_params(void *device_context,
			   struct btbcm_uart_params *pp);

/* Resume the BT device via GPIO */
void btbcm_uart_resume(void *device_context);

/* Suspend the BT device via GPIO */
void btbcm_uart_suspend(void *device_context);

/* Power the BT device off via GPIO */
void btbcm_uart_poweroff(void *device_context);

/* Power the BT device on via GPIO */
void btbcm_uart_poweron(void *device_context);

