/*
 * Packet sniffer core driver: channel management
 *
 * Copyright (C) 2014 Linn Products Ltd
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
#include <linux/module.h>
#include <linux/mutex.h>
#include "snf_core.h"
#include "nl.h"

#define MAX_CHANNELS   256

static DEFINE_MUTEX(tlock);

static struct snf_chan *dev_tab[MAX_CHANNELS];
static unsigned int ref_count[MAX_CHANNELS];

static inline int verify_args(int id)
{
	return (id < MAX_CHANNELS);
}

/* Registers a sniffer channel and returns and id for it */
int snf_channel_add(struct snf_chan *dev, const char *name)
{
	int i;
	int ret = -EEXIST;

	mutex_lock(&tlock);

	for (i = 0; i < MAX_CHANNELS; i++) {
		if (!dev_tab[i]) {
			/* Initialise the netlink interface for the channel */
			ret = snf_netlink_init(i, dev, name);
			if (ret < 0)
				goto fail;

			dev_tab[i] = dev;
			ref_count[i] = 0;
			mutex_unlock(&tlock);
			return i;
		}
	}

fail:
	mutex_unlock(&tlock);
	return ret;
}
EXPORT_SYMBOL(snf_channel_add);

/* Removes a sniffer channel */
int snf_channel_remove(int id)
{
	int ret = 0;
	struct snf_chan *dev;

	if (!verify_args(id))
		return -EINVAL;

	mutex_lock(&tlock);

	dev = dev_tab[id];

	if (!dev) {
		ret = -ENODEV;
		goto fail;
	}

	if (ref_count[id] > 0) {
		ret = -EBUSY;
		goto fail;
	}

	dev_tab[id] = NULL;

	/* Release netlink API resources */
	snf_netlink_release(dev);

fail:
	mutex_unlock(&tlock);
	return ret;
}
EXPORT_SYMBOL(snf_channel_remove);

/* Returns a pointer to the specified sniffer channel
 * and increments its reference counter
 */
struct snf_chan *snf_channel_get(int id)
{
	struct snf_chan *dev;

	if (!verify_args(id))
		return NULL;

	mutex_lock(&tlock);
	dev = dev_tab[id];
	if (dev)
		ref_count[id]++;
	mutex_unlock(&tlock);

	return dev;
}

/* Decrements the reference counter for the channel */
void snf_channel_put(int id)
{
	mutex_lock(&tlock);
	if (ref_count[id] > 0)
		ref_count[id]--;
	mutex_unlock(&tlock);
}

