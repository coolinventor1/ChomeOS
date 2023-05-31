/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Landlock LSM - Audit utils
 *
 * Copyright 2023 Google LLC.
 */

#include <limits.h>
#include <linux/atomic.h>
#include <linux/bitops.h>
#include <linux/bits.h>
#include <linux/compiler_types.h>
#include <linux/dcache.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/limits.h>
#include <linux/list.h>
#include <linux/lsm_hooks.h>
#include <linux/mount.h>
#include <linux/namei.h>
#include <linux/path.h>
#include <linux/rcupdate.h>
#include <linux/spinlock.h>
#include <linux/stat.h>
#include <linux/types.h>
#include <linux/wait_bit.h>
#include <linux/workqueue.h>
#include <uapi/linux/landlock.h>
#include <linux/module.h>
#include <linux/sched/mm.h>
#include <linux/security.h>

extern char *printable_cmdline(struct task_struct *task);

static void audit_hook(struct file *const file)
{
	char *pathname = NULL;
	char *p = NULL;

	// xx
	// char *cmd = printable_x_cmdline(current);
	// char *cmd = printable_cmdline(current);
	printable_cmdline(current);


	/* We will allow 11 spaces for ' (deleted)' to be appended */
	pathname = kmalloc(PATH_MAX+11,GFP_KERNEL);
	p = d_path( &file->f_path, pathname, PATH_MAX+11);
	// if (IS_ERR(p)) { /* Should never happen since we send PATH_MAX */
	// 	/* FIXME: can we save some information here? */
	printk("Denied file access based on Landlock policy: %s. Process:.\n", p);
	// printk("Denied file access based on Landlock policy: %s. Process: %s.\n", p, cmd);
}
