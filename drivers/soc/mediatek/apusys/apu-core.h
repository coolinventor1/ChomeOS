/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */
#ifndef APU_CORE_H
#define APU_CORE_H

struct apusys_core_info {
	struct dentry *dbg_root;
};

int apu_power_drv_init(struct apusys_core_info *info);
void apu_power_drv_exit(void);
int mdw_init(struct apusys_core_info *info);
void mdw_exit(void);
int apu_rproc_init(struct apusys_core_info *info);
void apu_rproc_exit(void);
int apu_mailbox_init(struct apusys_core_info *info);
void apu_mailbox_exit(void);
#endif
