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
	int (*start)(struct snf_chan *sch);
	int (*stop)(struct snf_chan *sch);
	int (*set_pattern)(struct snf_chan *sch, const u8 *pattern,
			   unsigned int count);
	unsigned int (*max_ptn_entries)(struct snf_chan *sch);
	bool (*ts_enabled)(struct snf_chan *sch);
	void *cstate;
};

/* Data from a sniffer match event */
struct snf_match_evt {
	bool ts_valid;     /* flag indicating if timestamp is present */
	u64 ts;            /* timestamp value */
	u8 data[MAX_MATCH_BYTES]; /* packet data bytes matched by sniffer */
	unsigned int len;  /* number of valid bytes in the 'data' buffer */
};

/* Registers a sniffer channel */
int snf_channel_add(struct snf_chan *sch, const char *name);

/* Removes a sniffer channel */
int snf_channel_remove(struct snf_chan *sch);

/* Send a packet to user space for a sniffer match event */
int snf_channel_notify_match(struct snf_chan *sch, struct snf_match_evt *mt);

/* Suspend and resume operations */
int snf_channel_suspend(struct snf_chan *sch);
int snf_channel_resume(struct snf_chan *sch);

#endif

