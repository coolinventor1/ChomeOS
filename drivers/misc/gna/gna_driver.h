/* SPDX-License-Identifier: GPL-2.0-only */
/* Copyright(c) 2017-2021 Intel Corporation */

#ifndef __GNA_DRIVER_H__
#define __GNA_DRIVER_H__

#include <linux/kernel.h>
#include <linux/mutex.h>
#include <linux/types.h>

#define GNA_DRV_NAME	"gna"
#define GNA_DRV_VER	"1.2.0"

#define GNA_MAX_DEVICES		16

struct gna_driver_private {
	/* device major/minor number facilities */
	DECLARE_BITMAP(dev_map, GNA_MAX_DEVICES);
	dev_t devt;
	int minor;

	struct mutex lock;	/* protects this structure */
};

struct gna_file_private {
	struct file *fd;
	struct gna_private *gna_priv;

	struct list_head memory_list;
	struct mutex memlist_lock;	/* protects memory_list */

	struct list_head flist;
};

extern struct gna_driver_private gna_drv_priv;

extern struct class *gna_class;

extern int recovery_timeout;

#endif /* __GNA_DRIVER_H__ */
