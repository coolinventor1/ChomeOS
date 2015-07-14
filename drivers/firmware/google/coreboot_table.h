/*
 * coreboot_table.h
 *
 * Internal headers of coreboot table utils.
 *
 * Copyright 2015 Google Inc.
 */

#ifndef __COREBOOT_TABLE_H
#define __COREBOOT_TABLE_H

#include <linux/platform_device.h>

phys_addr_t coreboot_table_find(struct platform_device *pdev, int tag);

#endif /* __COREBOOT_TABLE_H */
