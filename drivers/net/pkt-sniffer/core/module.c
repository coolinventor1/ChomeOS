/*
 * Packet sniffer core driver:
 *  - backend channel management
 *  - interface to userland via generic netlink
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
#include <linux/module.h>
#include <linux/init.h>

static int __init snf_core_init(void)
{
	return 0;
}

static void __exit snf_core_cleanup(void)
{
}

module_init(snf_core_init);
module_exit(snf_core_cleanup);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Core packet sniffer driver");
MODULE_AUTHOR("Linn Products Ltd");
