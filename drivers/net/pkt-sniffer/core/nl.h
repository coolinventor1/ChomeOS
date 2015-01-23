/*
 * Packet sniffer core driver: generic netlink interface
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
#ifndef __SNF_NL_H
#define __SNF_NL_H

#include <net/genetlink.h>
#include "snf_core.h"

/* Initialise netlink interface for a sniffer channel,
 * register netlink families etc.
 */
int snf_netlink_init(int id, struct snf_chan *dev, const char *name);

/* Shutdown netlink interface, unregister
 * families etc.
 */
void snf_netlink_release(struct snf_chan *dev);

#endif
