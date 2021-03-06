/* SPDX-License-Identifier: GPL-2.0-only */
/* Copyright(c) 2017-2021 Intel Corporation */

#ifndef __GNA_DEVICE_H__
#define __GNA_DEVICE_H__

#include <linux/cdev.h>
#include <linux/pci.h>
#include <linux/types.h>

#include <uapi/misc/gna.h>

#include "gna_mem.h"

struct gna_drv_info {
	u32 hwid;
	u32 num_pagetables;
	u32 num_page_entries;
	u32 max_layer_count;
	u64 max_hw_mem;

	struct gna_desc_info desc_info;
};

struct gna_pci_bar {
	resource_size_t iostart;
	resource_size_t iosize;
	void __iomem *mem_addr;
};

struct gna_hw_info {
	u8 in_buf_s;
};

struct gna_private {
	struct gna_driver_private *drv_priv;

	/* list of opened files */
	struct list_head file_list;
	/* lock protecting file_list */
	struct mutex filelist_lock;

	/* device objects */
	struct pci_dev *pdev;
	struct device *parent; /* pdev->dev */
	struct device dev;
	struct cdev cdev;

	/* hardware status set by interrupt handler */
	u32 hw_status;

	/* device related resources */
	struct gna_pci_bar bar0;
	struct gna_drv_info info;
	struct gna_hw_info hw_info;
	int irq;

	struct gna_mmu_object mmu;
	/* lock protecting mmu structure */
	struct mutex mmu_lock;

	/* device busy indicator */
	bool busy;

	struct wait_queue_head busy_waitq;

	/* requests */
	struct list_head request_list;
	struct mutex reqlist_lock;	/* protects request_list */
	struct workqueue_struct *request_wq;
	atomic_t request_count;

	/* memory objects */
	struct idr memory_idr;
	/* lock protecting memory_idr */
	struct mutex memidr_lock;
};

extern const struct pci_device_id gna_pci_ids[];

int gna_probe(struct pci_dev *dev, const struct pci_device_id *id);

void gna_remove(struct pci_dev *dev);

int gna_getparam(struct gna_private *gna_priv, union gna_parameter *param);

#endif /* __GNA_DEVICE_H__ */
