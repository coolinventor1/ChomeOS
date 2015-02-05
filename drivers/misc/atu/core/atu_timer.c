/*
 *  Atu Wall Clock Progress Schedular
 *
 * Copyright (C) 2015 Imagination Technologies Ltd.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include <linux/export.h>
#include <linux/timer.h>
#include "atu_timer.h"
#include "atu_clk_maintainer.h"

/* #define ATU_UPDATE_TIMER_INTRVL     (1 * HZ) */
#define ATU_UPDATE_TIMER_INTRVL     (1)

 /* The timer structure used to update the elapsed ticks count
    at regular interval */
struct timer_list atu_timer;
unsigned long atu_timer_data;

/*****************************************************************************
 * Function name     : atu_timer_timeout()
 * Description       : This function updates ATU wall time and
 *                     reschedules for next ATU wall time update.
 * Input Parameters  : The long value  passed to every timer handler
 * Output Parameters : -
 * Return            : void
 * Changes           : -
 *****************************************************************************/
void
atu_timer_timeout(unsigned long dat)
{
	atu_time_update(0/*TODO: no of ticks since last expire*/);
	add_timer((struct timer_list *)&atu_timer);
	return;
}


void atu_timer_init(void)
{
	init_timer(&atu_timer);
	atu_timer.expires  = jiffies + ATU_UPDATE_TIMER_INTRVL;
	atu_timer.data     = (unsigned long) &atu_timer_data;
	atu_timer.function = atu_timer_timeout;

	add_timer((struct timer_list *)&atu_timer);

	return;
}

void atu_timer_exit(void)
{
	del_timer((struct timer_list *)&atu_timer);
}
