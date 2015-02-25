/*
 * Ethernet Mii packet sniffer driver
 *  - channel interface
 *
 * Copyright (C) 2015 Linn Products Ltd
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2
 * as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * Written by:
 * Stathis Voukelatos <stathis.voukelatos@linn.co.uk>
 */
#ifndef _ETHER_SNIFFER_CHANNEL_H_
#define _ETHER_SNIFFER_CHANNEL_H_

#include <linux/platform_device.h>
#include <linux/clocksource.h>
#include "../../core/snf_core.h"

#define MAX_CHAN_NAME_SIZE 5

struct ether_snf_chan {
	/* Sniffer core structure */
	struct snf_chan chan;
	/* Pointer to device struct */
	struct device *dev;
	/* Registers */
	void __iomem *regs_base;
	/* Command string memory */
	void __iomem *cmd_ram;
	/* Bit number for the data IRQ */
	int data_irq_bit;
	/* Bit number for the FIFO full IRQ */
	int full_irq_bit;
	/* Channel enable register */
	u32 reg_enable;
	/* Data FIFO register */
	u32 reg_fifo;
	/* Max number of commands in the string */
	unsigned int max_cmds;
	/* Max matching bytes that can fit in a FIFO block */
	unsigned int fifo_blk_words;
	/* Number of bytes in the FIFO before the timestamp */
	unsigned int nfb_before;
	/* Number of bytes in the FIFO after the timestamp */
	unsigned int nfb_after;
	/* Channel active flag */
	bool started;
	/* Last raw timestamp from the FIFO */
	u32 raw_tstamp;
	/* Channel name (only used by debug messages) */
	char name[MAX_CHAN_NAME_SIZE];
	/* Struct to hold data from a packet match */
	struct snf_match_evt evt;
	/* Cycle and time counters for tstamp handling */
	struct cyclecounter cc;
	struct timecounter tc;
};

extern int channel_init(struct ether_snf_chan *ch, struct platform_device *pdev,
			void *regs, unsigned int fifo_blk_words, u32 tstamp_hz,
			u32 tstamp_bits, bool tx);
extern int channel_register(struct ether_snf_chan *ch, const char *name);
extern int channel_unregister(struct ether_snf_chan *ch);
extern void channel_data_available(struct ether_snf_chan *ch);
extern int channel_suspend(struct ether_snf_chan *ch);
extern int channel_resume(struct ether_snf_chan *ch);

#endif
