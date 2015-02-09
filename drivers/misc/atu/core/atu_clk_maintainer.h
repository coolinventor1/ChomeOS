/*
 *  Atu Clock Maintainer Header File
 *
 * Copyright (C) 2015 Imagination Technologies Ltd.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#ifndef _ATU_CLK_MAINTAINER_H
#define _ATU_CLK_MAINTAINER_H

#include <linux/clocksource.h>

#define ATU_NSEC (1000000000ULL)
#define ATU_USEC (1000000ULL)
#define ATU_UNIT ATU_NSEC

extern struct timecounter *patu_time_counter;
extern spinlock_t atu_clk_lock;

extern int atu_tm_add_offset(struct timespec *ts);
extern unsigned long atu_get_seconds(void);
extern void atu_getnstimeofday(struct timespec *tv);
extern void atu_tm_notify(struct timecounter *patu_timecntr);
extern int atu_get_mult_shift_val(__u32 *pmult, __u32 *pshift);
extern int do_atu_settimeofday(const struct timespec *ts);
extern void atu_time_update(unsigned long ticks);

#endif /* _ATU_CLK_MAINTAINER_H */
