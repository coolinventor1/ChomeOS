/*
 *  coreboot_table.h: Internal headers of coreboot table utils.
 *
 *  Copyright 2015 Google Inc.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License v2.0 as published by
 *  the Free Software Foundation.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 */

#ifndef __COREBOOT_TABLE_H
#define __COREBOOT_TABLE_H

#include <linux/platform_device.h>

/* List of coreboot entry structures that is used */
struct lb_cbmem_ref {
	uint32_t tag;
	uint32_t size;

	uint64_t cbmem_addr;
};

/* Regsiter a platform device with coreboot device node attached to it*/
struct platform_device* coreboot_table_platform_device_register(
		const char* name);

/* retreieve coreboot table entry with tag *tag* and copy it to data */
int coreboot_table_find(struct platform_device *pdev, int tag, void *data,
		size_t data_size);

#endif /* __COREBOOT_TABLE_H */
