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
#include <linux/clocksource.h>
#include <linux/hrtimer.h>
#include <linux/io.h>
#include "../../core/snf_core.h"
#include "channel.h"
#include "hw.h"

#define to_ether_snf_chan(dev) container_of(dev, struct ether_snf_chan, chan)

#define CMD_DONTCARE	0
#define CMD_MATCH	1
#define CMD_COPY	2
#define CMD_MATCHSTAMP	3
#define CMD_COPYDONE	4


static inline void snf_write32(struct ether_snf_chan *ch, u32 val, u32 reg)
{
	writel(val, (u8 *)ch->regs_base + reg);
}

static inline u32 snf_read32(struct ether_snf_chan *ch, u32 reg)
{
	return readl((u8 *)ch->regs_base + reg);
}


/* Checks if the supplied command string is compatible with the
 * capabilities of the H/W.
 */
static bool validate_pattern(struct ether_snf_chan *ch, const u8 *buf,
			     unsigned int count)
{
	bool complete = false;
	bool ts = false;
	unsigned int max_copy_bytes;
	unsigned int i;
	unsigned int copy_before = 0;
	unsigned int copy_after = 0;

	if (count > ch->max_cmds)
		return false;

	/* Iterate through the commands in the string */
	for (i = 0; (i < count) && !complete; i++) {
		u8 cmd = buf[2 * i];

		switch (cmd) {
		case CMD_DONTCARE:
		case CMD_MATCH:
			break;

		case CMD_MATCHSTAMP:
			/* The timestamp needs to be word-aligned in the FIFO
			 * therefore, the number of 'copy' commands before it
			 * needs to be a multiple of 4
			 */
			if (copy_before & 3)
				return false;
			/* Signal that a timestamp will be present */
			ts = true;
			break;

		case CMD_COPY:
			/* Increment count of bytes that will be returned */
			if (ts)
				copy_after++;
			else
				copy_before++;
			break;

		case CMD_COPYDONE:
			/* Increment count of bytes that will be returned
			 * This command terminates the string
			 */
			if (ts)
				copy_after++;
			else
				copy_before++;
			/* This command completes the command string */
			complete = true;
			break;

		default:
			/* Invalid command id */
			return false;
		}
	}

	/* Check if the string was properly terminated
	 * and contained valid number of commands
	 */
	if (complete) {
		max_copy_bytes = ch->fifo_blk_words * 4;
		if (ts)
			max_copy_bytes -= 4;
		/* Too many copy commands will case the FIFO
		 * to wrap around
		 */
		if ((copy_before + copy_after) > max_copy_bytes)
			return false;
		ch->nfb_before = copy_before;
		ch->nfb_after = copy_after;
		ch->evt.ts_valid = ts;
		ch->evt.len = ch->nfb_before + ch->nfb_after;
		return true;
	}

	/* Command string not terminated */
	return false;
}

/* Channel methods */

/* Enables the channel */
static int esnf_start(struct snf_chan *dev)
{
	struct ether_snf_chan *ch = to_ether_snf_chan(dev);

	if (!ch->started) {
		ch->evt.ts = 0;
		/* Enable interrupts */
		snf_write32(ch, ch->data_irq_bit | ch->full_irq_bit,
			    SET_INTERRUPT_ENABLE);
		/* Enable the packet matching logic */
		snf_write32(ch, ENABLE_BIT, ch->reg_enable);

		ch->started = true;
		dev_info(ch->dev, "%s: started\n", ch->name);
	} else {
		dev_dbg(ch->dev, "%s: already running\n", ch->name);
	}

	return 0;
}

/* Disables the channel */
static int esnf_stop(struct snf_chan *dev)
{
	struct ether_snf_chan *ch = to_ether_snf_chan(dev);

	if (ch->started) {
		/* Disable interrupts */
		snf_write32(ch, ch->data_irq_bit | ch->full_irq_bit,
			    CLEAR_INTERRUPT_ENABLE);
		/* Stop the sniffer channel */
		snf_write32(ch, 0, ch->reg_enable);
		/* Clear any pending interrupts */
		snf_write32(ch, ch->data_irq_bit | ch->full_irq_bit,
			    INTERRUPT_STATUS);

		ch->started = false;
		dev_info(ch->dev, "%s: stopped\n", ch->name);
	} else {
		dev_dbg(ch->dev, "%s: already stopped\n", ch->name);
	}

	return 0;
}

/* Sets the command string (pattern) for the channel
 * The bytes in the pattern buffer are in the following order:
 */
static int esnf_set_pattern(struct snf_chan *dev, const u8 *pattern,
			    unsigned int count)
{
	struct ether_snf_chan *ch = to_ether_snf_chan(dev);
	unsigned int i, shift = 0;
	u32 val = 0, *ptr;

	dev_dbg(ch->dev, "%s: set cmd pattern with %d entries\n",
		ch->name, count);

	if (ch->started) {
		dev_err(ch->dev,
			"%s: cannot apply cmd pattern. Channel is active\n",
			ch->name);
		return -EBUSY;
	}

	if (!validate_pattern(ch, pattern, count)) {
		dev_err(ch->dev,
			"%s: invalid cmd pattern\n",
			ch->name);
		return -EINVAL;
	}

	ptr = ch->cmd_ram;
	shift = 24;
	for (i = 0; i < (2 * count); i++) {
		val |= ((u32)pattern[i]) << shift;
		if (!shift) {
			writel(val, ptr++);
			val = 0;
			shift = 24;
		} else {
			shift -= 8;
		}
	}
	if (shift)
		writel(val, ptr);

	return 0;
}

/* Returns max number of commands supported by the channel */
static unsigned int esnf_max_ptn_entries(struct snf_chan *dev)
{
	struct ether_snf_chan *ch = to_ether_snf_chan(dev);

	return ch->max_cmds;
}

static bool esnf_ts_enabled(struct snf_chan *dev)
{
	struct ether_snf_chan *ch = to_ether_snf_chan(dev);

	return ch->evt.ts_valid;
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

/* Read a block from the data FIFO */
static void read_fifo_data(struct ether_snf_chan *ch)
{
	unsigned int i;
	u32 val, *ptr;
	bool ts = ch->evt.ts_valid;
	unsigned int dw = ch->fifo_blk_words;
	unsigned int bytes_before = ch->nfb_before;
	unsigned int bytes_after = ch->nfb_after;

	ptr = (u32 *)ch->evt.data;
	for (i = 0; i < dw; i++) {
		val = snf_read32(ch, ch->reg_fifo);
		if (bytes_before > 0) {
			/* Bytes before the timestamp */
			*ptr++ = cpu_to_be32(val);
			bytes_before -= 4;
		} else if (ts) {
			ch->raw_tstamp = gray_decode(val);
			/* First timestamp since the channel was started.
			 * Initialise the timecounter
			 */
			if (!ch->evt.ts)
				timecounter_init(
					&ch->tc,
					&ch->cc,
					ktime_to_ns(ktime_get_real()));
			ch->evt.ts = timecounter_read(&ch->tc);
			ts = false;
		} else if (bytes_after > 0) {
			/* Bytes after the timestamp */
			*ptr++ = cpu_to_be32(val);
			bytes_after -= 4;
		}
	}
}

/* Read method for the timestamp cycle counter
 * Returns the last received timestamp value
 */
static cycle_t esnf_cyclecounter_read(const struct cyclecounter *cc)
{
	struct ether_snf_chan *ch = container_of(cc, struct ether_snf_chan, cc);

	return ch->raw_tstamp;
}

/* Taken from clocks_calc_mult_shift() in kernel/time/clocksource.c
 * Unfortunately that function is not exported by the kernel
 */
static void esnf_clocks_calc_mult_shift(
				u32 *mult,
				u32 *shift,
				u32 from,
				u32 to,
				u32 maxsec)
{
	u64 tmp;
	u32 sft, sftacc = 32;

	/* Calculate the shift factor which is limiting the conversion
	 * range:
	 */
	tmp = ((u64)maxsec * from) >> 32;
	while (tmp) {
		tmp >>= 1;
		sftacc--;
	}

	/* Find the conversion shift/mult pair which has the best
	 * accuracy and fits the maxsec conversion range:
	 */
	for (sft = 32; sft > 0; sft--) {
		tmp = (u64)to << sft;
		tmp += from / 2;
		do_div(tmp, from);
		if ((tmp >> sftacc) == 0)
			break;
	}
	*mult = tmp;
	*shift = sft;
}

/* Follows the logic of __clocksource_updatefreq_scale() in
 * in kernel/time/clocksource.c
 */
static void calc_mult_shift(u32 *mult, u32 *shift, cycle_t mask, u32 freq)
{
	u64 sec;

	sec = mask - (mask >> 3);
	do_div(sec, freq);
	if (!sec)
		sec = 1;
	else if (sec > 600 && mask > UINT_MAX)
		sec = 600;
	esnf_clocks_calc_mult_shift(mult, shift, freq, NSEC_PER_SEC, sec);
}

/* Initialises a sniffer channel */
int channel_init(struct ether_snf_chan *ch, struct platform_device *pdev,
		 void *regs, unsigned int fifo_blk_words, u32 tstamp_hz,
		 u32 tstamp_bits, bool tx)
{
	struct resource *res;
	u32 *ptr;
	int i;

	ch->regs_base = regs;
	ch->dev = &pdev->dev;
	ch->data_irq_bit = tx ? TX_DATA_IRQ_BIT : RX_DATA_IRQ_BIT;
	ch->full_irq_bit = tx ? TX_FULL_IRQ_BIT : RX_FULL_IRQ_BIT;
	ch->reg_enable = tx ? TX_SNIFFER_ENABLE : RX_SNIFFER_ENABLE;
	ch->reg_fifo = tx ? TX_FIFO_DAT : RX_FIFO_DAT;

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

	/* Initialise the command string RAM */
	for (i = 0, ptr = ch->cmd_ram; i < resource_size(res); i += 4)
		writel((CMD_DONTCARE << 24) | (CMD_DONTCARE << 8),
			  ptr++);

	ch->fifo_blk_words = fifo_blk_words;
	ch->started = false;

	/* Initialise the timestamp cycle counter */
	ch->cc.read = esnf_cyclecounter_read;
	ch->cc.mask = CLOCKSOURCE_MASK(tstamp_bits);
	calc_mult_shift(&ch->cc.mult, &ch->cc.shift, ch->cc.mask, tstamp_hz);

	/* Register the channel methods */
	ch->chan.start = esnf_start;
	ch->chan.stop = esnf_stop;
	ch->chan.set_pattern = esnf_set_pattern;
	ch->chan.max_ptn_entries = esnf_max_ptn_entries;
	ch->chan.ts_enabled = esnf_ts_enabled;

	strncpy(ch->name, tx ? "TX" : "RX", MAX_CHAN_NAME_SIZE - 1);

	dev_dbg(ch->dev, "%s: channel initialized\n", ch->name);

	return 0;
}

/* Registers the channel with the sniffer core module */
int channel_register(struct ether_snf_chan *ch, const char *name)
{
	int ret;

	ret = snf_channel_add(&ch->chan, name);
	if (ret < 0)
		return ret;

	dev_info(ch->dev, "%s channel added\n", ch->name);
	return 0;
}

/* Unregisters the channel */
int channel_unregister(struct ether_snf_chan *ch)
{
	int ret;

	ch->chan.stop(&ch->chan);
	ret = snf_channel_remove(&ch->chan);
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

/* Suspend opertion */
int channel_suspend(struct ether_snf_chan *ch)
{
	return snf_channel_suspend(&ch->chan);
}

/* Resume operation */
int channel_resume(struct ether_snf_chan *ch)
{
	return snf_channel_resume(&ch->chan);
}

