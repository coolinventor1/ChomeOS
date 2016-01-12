/*
 * MTK_EMI driver
 *
 * Copyright (C) 2012 Mediatek, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/module.h>
#include <linux/vmalloc.h>
#include <linux/memblock.h>
#include <linux/sched.h>
#include <linux/delay.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/clk.h>

static void __iomem *VCORE_DVFS_ACCESS_BASE_ADDR;

static int __init dram_test_init(void)
{
	struct device_node *node;
	
	node = of_find_compatible_node(NULL, NULL, "vcore_dvfs-reserve-memory");
	if (node) {
		VCORE_DVFS_ACCESS_BASE_ADDR = of_iomap(node, 0);
		pr_err("[DRAMC]get vcore_dvfs-reserve-memory @ %p\n", VCORE_DVFS_ACCESS_BASE_ADDR);
	} else {
		pr_err("[DRAMC]can't find VCORE_DVFS_ACCESS_BASE_ADDR compatible node\n");
		/* return -1; */
	}
	return 0;
}
void dummy_read_for_vcorefs(int loops)
{
	int i , j;
	unsigned int dummy_read_value;

	for (j = 0 ; j < loops ; j++) {
		for (i = 0 ; i < 100 ; i++)
			dummy_read_value = *(volatile unsigned int *)(VCORE_DVFS_ACCESS_BASE_ADDR + 0xe50);

		for (i = 0 ; i < 100 ; i++)
			dummy_read_value = *(volatile unsigned int *)(VCORE_DVFS_ACCESS_BASE_ADDR + 0xf50);

		for (i = 0 ; i < 100 ; i++)
			dummy_read_value = *(volatile unsigned int *)(VCORE_DVFS_ACCESS_BASE_ADDR + 0x1050);

		for (i = 0 ; i < 100 ; i++)
			dummy_read_value = *(volatile unsigned int *)(VCORE_DVFS_ACCESS_BASE_ADDR + 0x1150);
	}
}

arch_initcall(dram_test_init);
