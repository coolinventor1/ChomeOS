// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":md:%s: " fmt, __func__

#include <linux/slab.h>
#include <linux/device.h>

#include "ccci_common.h"
#include "modem_sys.h"
#include "modem_sys_1.h"
#include "../fsm/ccci_fsm.h"
#include "../port/ccci_port.h"
#include "../mtk_pci.h"

void ccci_md_reset(struct ccci_modem *md)
{
	if (!md) {
		pr_err("Invalid arguments\n");
		return;
	}

	md->md_init_finish = 0;
}

struct ccci_modem *ccci_md_alloc(struct mtk_pci_dev *mtk_dev)
{
	struct ccci_modem *md = kzalloc(sizeof(*md), GFP_KERNEL);

	if (!md)
		return NULL;

	md->md_info = kzalloc(sizeof(*md->md_info), GFP_KERNEL);
	if (!md->md_info) {
		kfree(md);
		return NULL;
	}
	md->mtk_dev = mtk_dev;
	mtk_dev->md = md;

	return md;
}

int ccci_md_register(struct device *dev, struct ccci_modem *md)
{
	if (md->ops->init)
		md->ops->init(md);

	sysfs_add_modem(dev);

	return ccci_fsm_init(md);
}

void ccci_md_unregister(struct ccci_modem *md)
{
	ccci_port_uninit();
	ccci_fsm_uninit();
	if (md->ops->uninit)
		md->ops->uninit(md);
}

int ccci_md_start(struct ccci_modem *md)
{
	int ret;

	if (md && md->ops->start) {
		ret = md->ops->start(md);
	} else {
		pr_err("Callback Fail,Pmd:%p\n", md);
		ret = -EINVAL;
	}

	return ret;
}

void ccci_md_exception_handshake(struct ccci_modem *md, int timeout)
{
	if (md && md->ops->ee_handshake)
		md->ops->ee_handshake(md, timeout);
	else
		pr_err("Callback Fail,Pmd:%p\n", md);
}
