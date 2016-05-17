/*
 * Copyright (C) 2016 Google, Inc.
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

#ifndef _FREEZE_TIMER_H
#define _FREEZE_TIMER_H

#include <linux/time.h>
#include <linux/list.h>

#ifdef CONFIG_SUSPEND

struct freeze_timer {
	struct list_head entry;
	/*
	 * Called with interrupts disabled. Do not schedule work as that will
	 * cause "interesting" behavior with idle entering freeze.
	 */
	void (*function)(void *);
	void *data;
	/*
	 * Expiration is based on total freeze time for the system, not system
	 * time. Freeze time is determined by timekeeping getting suspended when
	 * the last CPU idles for freeze.
	 */
	struct timespec64 expires;
	struct timespec64 delta;
	bool periodic;
};

extern void init_freeze_timer(struct freeze_timer *ft, void (*fn)(void *),
			      void *data, struct timespec64 delta,
			      bool periodic);
extern void mod_freeze_timer(struct freeze_timer *ft, struct timespec64 delta,
			     bool periodic);
extern void add_freeze_timer(struct freeze_timer *ft);
extern int del_freeze_timer(struct freeze_timer *ft);

#else
struct freeze_timer {};

static inline void init_freeze_timer(struct freeze_timer *ft,
				     void (*fn)(void *), void *data,
				     struct timespec64 delta, bool periodic) {}
static inline void mod_freeze_timer(struct freeze_timer *ft,
				    struct timespec64 delta, bool periodic) {}
static inline void add_freeze_timer(struct freeze_timer *ft) {}
static inline int del_freeze_timer(struct freeze_timer *ft) { return 0; }

#endif
#endif
