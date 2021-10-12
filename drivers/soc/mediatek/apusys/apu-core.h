/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2020 MediaTek Inc.
 */
#ifndef APU_CORE_H
#define APU_CORE_H

struct apusys_core_info {
	struct dentry *dbg_root;
};

/*
 * init function at other modulses
 * call init function in order at apu.ko init stage
 */
static int (*apusys_init_func[])(struct apusys_core_info *) = {
};

/*
 * exit function at other modulses
 * call exit function in order at apu.ko exit stage
 */
static void (*apusys_exit_func[])(void) = {
};
#endif
