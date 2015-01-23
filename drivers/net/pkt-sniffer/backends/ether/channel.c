/*
 * Ethernet Mii packet sniffer driver
 *  - channel functions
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
#include <linux/io.h>
#include <linux/of.h>
#include <linux/pkt_sniffer.h>
#include "../../core/snf_core.h"
#include "hw.h"
#include "channel.h"

#define to_ether_snf_chan(dev) container_of(dev, struct ether_snf_chan, chan)

static int esnf_start(struct snf_chan *dev);
static int esnf_stop(struct snf_chan *dev);
static int esnf_set_pattern(struct snf_chan *dev, const u8 *pattern, int count);
static int esnf_num_recs_avail(struct snf_chan *dev);
static int esnf_max_ptn_entries(struct snf_chan *dev);
static int esnf_max_match_bytes(struct snf_chan *dev);
static int validate_pattern(
			struct ether_snf_chan *ch,
			const u8 *buf,
			int count);
static void read_fifo_data(struct ether_snf_chan *ch);
static u32 gray_decode(u32 gray);

/* Initialises a sniffer channel */
int channel_init(
	struct ether_snf_chan *ch,
	struct platform_device *pdev,
	void *regs,
	int fifo_blk_words,
	int tx)
{
	struct resource *res;
	u32 *ptr;
	int i;

	ch->regs = regs;
	ch->dev = &pdev->dev;
	ch->data_irq_bit = tx ? TX_DATA_IRQ_BIT : RX_DATA_IRQ_BIT;
	ch->full_irq_bit = tx ? TX_FULL_IRQ_BIT : RX_FULL_IRQ_BIT;
	ch->reg_enable = ch->regs +
			 (tx ? TX_SNIFFER_ENABLE : RX_SNIFFER_ENABLE);
	ch->reg_occ = ch->regs + (tx ? TX_FIFO_OCC : RX_FIFO_OCC);
	ch->reg_fifo = ch->regs + (tx ? TX_FIFO_DAT : RX_FIFO_DAT);

	/* Retrieve and remap the address space for the command memory */
	res = platform_get_resource_byname(pdev, IORESOURCE_MEM,
					   tx ? "tx-ram" : "rx-ram");
	if (!res)
		return -ENOSYS;
	ch->cmd_ram = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(ch->cmd_ram))
		return PTR_ERR(ch->cmd_ram);

	/* It is 2 bytes/command, hence divide by 2 */
	ch->max_cmds = resource_size(res) / 2;

	/* Initialise the command pattern RAM */
	for (i = 0, ptr = ch->cmd_ram; i < resource_size(res); i += 4)
		iowrite32((PTN_CMD_DONTCARE << 24) | (PTN_CMD_DONTCARE << 8),
			  ptr++);

	ch->fifo_blk_words = fifo_blk_words;
	ch->started = 0;

	/* Register the channel methods */
	ch->chan.start = esnf_start;
	ch->chan.stop = esnf_stop;
	ch->chan.set_pattern = esnf_set_pattern;
	ch->chan.num_recs_avail = esnf_num_recs_avail;
	ch->chan.max_ptn_entries = esnf_max_ptn_entries;
	ch->chan.max_match_bytes = esnf_max_match_bytes;

	strncpy(ch->name, tx ? "TX" : "RX", MAX_CHAN_NAME_SIZE - 1);

	dev_dbg(ch->dev, "%s channel initialized\n", ch->name);

	return 0;
}

/* Registers the channel with the sniffer core module */
int channel_register(struct ether_snf_chan *ch, const char *name)
{
	int id;

	id = snf_channel_add(&ch->chan, name);
	if (id < 0)
		return id;

	ch->id = id;
	dev_info(ch->dev, "%s channel added\n", ch->name);
	return 0;
}

/* Unregisters the channel */
int channel_unregister(struct ether_snf_chan *ch)
{
	int ret;

	ch->chan.stop(&ch->chan);
	ret = snf_channel_remove(ch->id);
	if (!ret)
		dev_info(ch->dev, "%s channel removed\n", ch->name);
	return ret;
}

/* Process match event data */
void channel_data_available(struct ether_snf_chan *ch)
{
	int ret;

	dev_dbg(ch->dev, "%s match event\n", ch->name);

	read_fifo_data(ch);
	ret = snf_channel_notify_match(&ch->chan, &ch->evt);
	if (ret < 0)
		dev_err(ch->dev, "%s: event notification failed\n", ch->name);
}

/* Channel methods */

/* Enables the channel */
static int esnf_start(struct snf_chan *dev)
{
	struct ether_snf_chan *ch = to_ether_snf_chan(dev);

	if (!ch->started) {
		/* Enable interrupts */
		iowrite32(ch->data_irq_bit | ch->full_irq_bit,
			  ch->regs + SET_INTERRUPT_ENABLE);
		/* Enable the packet matching logic */
		iowrite32(ENABLE_BIT, ch->reg_enable);

		ch->started = 1;
		dev_info(ch->dev, "%s channel started\n", ch->name);
	} else {
		dev_dbg(ch->dev, "%s channel already running\n", ch->name);
	}

	return 0;
}

/* Disables the channel */
static int esnf_stop(struct snf_chan *dev)
{
	struct ether_snf_chan *ch = to_ether_snf_chan(dev);

	if (ch->started) {
		/* Disable interrupts */
		iowrite32(ch->data_irq_bit | ch->full_irq_bit,
			  ch->regs + CLEAR_INTERRUPT_ENABLE);
		/* Stop the sniffer channel */
		iowrite32(0, ch->reg_enable);
		/* Clear any pending interrupts */
		iowrite32(ch->data_irq_bit | ch->full_irq_bit,
			  ch->regs + INTERRUPT_STATUS);

		ch->started = 0;
		dev_info(ch->dev, "%s channel stopped\n", ch->name);
	} else {
		dev_dbg(ch->dev, "%s channel already stopped\n", ch->name);
	}

	return 0;
}

/* Sets the command string (pattern) for the channel
 * The bytes in the pattern buffer are in the following order:
 */
static int esnf_set_pattern(struct snf_chan *dev, const u8 *pattern, int count)
{
	struct ether_snf_chan *ch = to_ether_snf_chan(dev);
	int i, shift = 0;
	u32  val = 0, *ptr;

	if (ch->started) {
		dev_err(ch->dev,
			"cannot apply cmd pattern. %s channel is active\n",
			ch->name);
		return -EBUSY;
	}

	if (!validate_pattern(ch, pattern, count)) {
		dev_err(ch->dev,
			"invalid cmd pattern for %s channel\n",
			ch->name);
		return -EINVAL;
	}

	for (ptr = ch->cmd_ram, i = 0, shift = 24; i < (2*count); i++) {
		val |= ((u32)pattern[i]) << shift;
		if (!shift) {
			iowrite32(val, ptr++);
			val = 0;
			shift = 24;
		} else {
			shift -= 8;
		}
	}
	if (shift)
		iowrite32(val, ptr);

	return 0;
}

/* Returns the number of pending match events that are
 * available to retrieve
 */
static int esnf_num_recs_avail(struct snf_chan *dev)
{
	struct ether_snf_chan *ch = to_ether_snf_chan(dev);

	return ioread32(ch->reg_occ);
}

/* Returns max number of commands supported by the channel */
static int esnf_max_ptn_entries(struct snf_chan *dev)
{
	struct ether_snf_chan *ch = to_ether_snf_chan(dev);

	return ch->max_cmds;
}

/* Returns max number of bytes that can be returned by a match */
static int esnf_max_match_bytes(struct snf_chan *dev)
{
	struct ether_snf_chan *ch = to_ether_snf_chan(dev);

	/* Subtract the word that may be used for the timestamp */
	return (ch->fifo_blk_words - 1) * 4;
}

/* Checks if the supplied command string is compatible with the
 * capabilities of the H/W
 */
static int validate_pattern(struct ether_snf_chan *ch, const u8 *buf, int count)
{
	int i, complete, max_copy_bytes;
	int ts = 0;
	int copy_before = 0;
	int copy_after = 0;

	if (count > ch->max_cmds)
		return 0;

	/* Iterate through the commands in the string */
	for (i = 0, complete = 0; (i < count) && !complete; i++) {
		u8 cmd = buf[2*i];

		switch (cmd) {
		case PTN_CMD_DONTCARE:
		case PTN_CMD_MATCH:
			break;

		case PTN_CMD_MATCHSTAMP:
			/* The timestamp needs to be word-aligned in the FIFO
			 * therefore, the number of 'copy' commands before it
			 * needs to be a multiple of 4
			 */
			if (copy_before & 3)
				return 0;
			/* Signal that a timestamp will be present */
			ts = 1;
			break;

		case PTN_CMD_COPY:
			/* Increment count of bytes that will be returned */
			if (ts)
				copy_after++;
			else
				copy_before++;
			break;

		case PTN_CMD_COPYDONE:
			/* Increment count of bytes that will be returned
			 * This command terminates the string
			 */
			if (ts)
				copy_after++;
			else
				copy_before++;
			complete = 1;
			break;

		default:
			return 0;
		}
	}

	/* Check if the string was properly terminated
	 * and contained valid number of commands
	 */
	if (complete) {
		max_copy_bytes = ch->fifo_blk_words * 4;
		if (ts)
			max_copy_bytes -= 4;
		if ((copy_before + copy_after) > max_copy_bytes)
			return 0;
		ch->ts_present = ts;
		ch->nfb_before = copy_before;
		ch->nfb_after = copy_after;
		return 1;
	} else {
		return 0;
	}
}

/* Read a block from the data FIFO */
static void read_fifo_data(struct ether_snf_chan *ch)
{
	int i;
	u32 val, *ptr;
	int ts = ch->ts_present;
	int dw = ch->fifo_blk_words;
	int bytes_before = ch->nfb_before;
	int bytes_after = ch->nfb_after;

	ptr = (u32 *)ch->evt.data;
	for (i = 0; i < dw; i++) {
		val = ioread32(ch->reg_fifo);
		if (bytes_before > 0) {
			/* Bytes before the timestamp */
			*ptr++ = cpu_to_be32(val);
			bytes_before -= 4;
		} else if (ts) {
			/* Timestamp is Gray encoded */
			ch->evt.ts = (u64)gray_decode(val);
			ts = 0;
		} else if (bytes_after > 0) {
			/* Bytes after the timestamp */
			*ptr++ = cpu_to_be32(val);
			bytes_after -= 4;
		}
	}

	ch->evt.ts_valid = ch->ts_present;
	ch->evt.len = ch->nfb_before + ch->nfb_after;
}

/* Gray decoder */
static u32 gray_decode(u32 gray)
{
	gray ^= (gray >> 16);
	gray ^= (gray >> 8);
	gray ^= (gray >> 4);
	gray ^= (gray >> 2);
	gray ^= (gray >> 1);
	return gray;
}

