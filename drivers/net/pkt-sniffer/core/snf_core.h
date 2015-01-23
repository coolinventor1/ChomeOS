/*
 * Packet sniffer core driver
 * - this header provides the interface to specific backend packet
 *   sniffer implementations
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
#ifndef __SNF_CORE_H
#define __SNF_CORE_H

#include <linux/types.h>

/* This is a global maximum. Each backend will have its own limit */
#define MAX_MATCH_BYTES 512

/* Sniffer channel data structure */
struct snf_chan {
	int  (*start)(struct snf_chan *dev);
	int  (*stop)(struct snf_chan *dev);
	int  (*set_pattern)(struct snf_chan *dev, const u8 *pattern, int count);
	int  (*num_recs_avail)(struct snf_chan *dev);
	int  (*max_ptn_entries)(struct snf_chan *dev);
	int  (*max_match_bytes)(struct snf_chan *dev);

	void *cstate;
};

/* Data from a sniffer match event */
struct snf_match_evt {
	int ts_valid;     /* flag indicating if timestamp is present */
	u64 ts;           /* timestamp value */
	u8 data[MAX_MATCH_BYTES]; /* packet data bytes matched by sniffer */
	int len;          /* number of valid bytes in the 'data' buffer */
};

/* Adds a sniffer channel to the registry */
int snf_channel_add(struct snf_chan *dev, const char *name);

/* Removes the channel with the specified id from the registry */
int snf_channel_remove(int id);

/* Returns handle to a channel and increments reference count */
struct snf_chan *snf_channel_get(int id);

/* Decrements reference count for the specified channel */
void snf_channel_put(int id);

/* Multicast a notification to user space for a sniffer match event */
int snf_channel_notify_match(struct snf_chan *dev, struct snf_match_evt *mt);

#endif

