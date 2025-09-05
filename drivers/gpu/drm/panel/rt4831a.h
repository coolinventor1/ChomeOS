/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */
#ifndef _rt4831a_SW_H_
#define _rt4831a_SW_H_
extern int lcd_set_bias(int enable);
extern int lcd_bl_set_led_brightness(int v);
extern void _gate_ic_i2c_panel_bias_enable(unsigned int power_status);
extern void _gate_ic_Power_off(void);
#endif
