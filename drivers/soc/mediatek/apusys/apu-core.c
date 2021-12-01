// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/debugfs.h>
#include <linux/kernel.h>
#include <linux/module.h>

#include "apu-core.h"

#define APUSYS_DEV_NAME "apusys"

static struct apusys_core_info g_core_info;

/*
 * init function at other modulses
 * call init function in order at apu.ko init stage
 */
static int (*apusys_init_func[])(struct apusys_core_info *) = {
	apu_power_drv_init,
	apu_mailbox_init,
	mdw_init,
	apu_rproc_init,
};

/*
 * exit function at other modulses
 * call exit function in order at apu.ko exit stage
 */
static void (*apusys_exit_func[])(void) = {
	apu_rproc_exit,
	mdw_exit,
	apu_mailbox_exit,
	apu_power_drv_exit,
};

static void create_dbg_root(void)
{
	g_core_info.dbg_root = debugfs_create_dir(APUSYS_DEV_NAME, NULL);

	/* check dbg root create status */
	if (IS_ERR_OR_NULL(g_core_info.dbg_root))
		pr_info("failed to create debug dir.\n");
}

static void destroy_dbg_root(void)
{
	debugfs_remove_recursive(g_core_info.dbg_root);
}

static int __init apusys_init(void)
{
	int i, j, ret = 0;
	int func_num = sizeof(apusys_init_func) / sizeof(int *);

	/* init apusys_dev */
	create_dbg_root();

	/* call init func */
	for (i = 0; i < func_num; i++) {
		if (!apusys_init_func[i])
			break;

		ret = apusys_init_func[i](&g_core_info);
		if (ret) {
			pr_info("init function(%d) fail(%d)", i, ret);

			/* exit device */
			for (j = i - 1; j >= 0; j--)
				apusys_exit_func[j]();

			destroy_dbg_root();
			break;
		}
	}

	return 0;
}

static void __exit apusys_exit(void)
{
	int func_num = sizeof(apusys_exit_func) / sizeof(int *);
	int i;

	/* call release func */
	for (i = 0; i < func_num; i++) {
		if (!apusys_exit_func[i])
			break;

		apusys_exit_func[i]();
	}

	destroy_dbg_root();
}

module_init(apusys_init);
module_exit(apusys_exit);
MODULE_LICENSE("GPL");
