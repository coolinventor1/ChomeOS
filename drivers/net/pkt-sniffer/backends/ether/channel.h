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
#include "../../core/snf_core.h"

#define MAX_CHAN_NAME_SIZE 5

struct ether_snf_chan {
	/* Sniffer core structure */
	struct snf_chan chan;
	/* Pointer to device struct */
	struct device *dev;
	/* Registers */
	u8 __iomem *regs;
	/* Command string memory */
	u32 __iomem *cmd_ram;
	/* Bit number for the data IRQ */
	int data_irq_bit;
	/* Bit number for the FIFO full IRQ */
	int full_irq_bit;
	/* Channel enable register */
	u8 __iomem *reg_enable;
	/* Data FIFO register */
	u8 __iomem *reg_fifo;
	/* FIFO occupancy register */
	u8 __iomem *reg_occ;
	/* Max number of commands in the string */
	int max_cmds;
	/* Max matching bytes that can fit in a FIFO block */
	int fifo_blk_words;
	/* Number of bytes in the FIFO before the timestamp */
	int nfb_before;
	/* Number of bytes in the FIFO after the timestamp */
	int nfb_after;
	/* Timestamp present flag */
	int ts_present;
	/* ID assigned to channel by the sniffer core */
	int id;
	/* Channel active flag */
	int started;
	/* Channel name (only used by debug messages) */
	char name[MAX_CHAN_NAME_SIZE];
	/* Struct to hold data from a packet match */
	struct snf_match_evt evt;
};

int channel_init(
		struct ether_snf_chan *ch,
		struct platform_device *pdev,
		void *regs,
		int fifo_blk_words,
		int tx);
int channel_register(struct ether_snf_chan *ch, const char *name);
int channel_unregister(struct ether_snf_chan *ch);
void channel_data_available(struct ether_snf_chan *ch);

#endif
