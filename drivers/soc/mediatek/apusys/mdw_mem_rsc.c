// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/mutex.h>
#include <linux/errno.h>


#include "mdw_cmn.h"
#include "mdw_mem_rsc.h"

static struct mdw_mem_rsc_mgr rsc_mem_mgr;

struct device *mdw_mem_rsc_get_dev(void)
{
	return rsc_mem_mgr.dev;
}


void mdw_mem_rsc_register(struct device *dev)
{
	rsc_mem_mgr.dev = dev;
}

void mdw_mem_rsc_unregister(void)
{
	rsc_mem_mgr.dev = NULL;
}
