/*
 * cs48L10.h  --  CS48L10 DSP driver
 *
 * Copyright 2010 Cirrus Logic, Inc.
 *
 * Author: Georgi Vlaev, Nucleus Systems Ltd. <office@nucleusys.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA
 * 02110-1301 USA
 *
 */

#ifndef __CS48L10_H
#define __CS48L10_H

struct cs48l10_firmware;
struct cs48l10_ops;

struct cs48l10 {
	struct device *dev;
	const struct firmware *osfw;	/* firmware class */
	struct cs48l10_firmware *fw;	/* parsed firmware */
	struct mutex lock;
	struct clk *mclk;
	unsigned long mclk_rate;
	unsigned int irq;

	const struct cs48l10_ops *ops;

	struct gpio_desc *gpio_int;
	struct gpio_desc *gpio_busy;
	struct gpio_desc *gpio_reset;

	wait_queue_head_t rx_data_wait;
	int rx_data_available;

	/* Unsolicited message handling */

	int sol_count; /* Number of solicited messages waiting */
	struct work_struct 	unsol_work;
	struct list_head	unsol_list;
	int unsol_length;
	spinlock_t              sol_spinlock;

	bool boot_assist;
	int boot_assist_project;
};

enum cs48l10_state {
	CS48L10_PREBOOT,
	CS48L10_BOOT,
	CS48L10_RUNTIME,
};

#define CS48L10_MAX_TRANSFER_SIZE	4

struct cs48l10_ops {
	int (*read_word)(struct cs48l10 *cs48l10, u32 *val);
	int (*write_word)(struct cs48l10 *cs48l10, const u32 *val);
	void (*set_state)(struct cs48l10 *cs48l10, enum cs48l10_state state);
};

extern int cs48l10_probe(struct device *dev, const struct cs48l10_ops *ops);
extern void cs48l10_remove(struct device *dev);

#endif /* __CS48L10_H */
