/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef _LINUX_SELINUX_H
#define _LINUX_SELINUX_H

#include <linux/cred.h>
#include <linux/fs.h>

#ifdef CONFIG_SECURITY_SELINUX

bool compare_selinux_task_context(struct cred *cred, const char *context);
bool compare_selinux_inode_context(struct inode *inode, const char *context);

#else /* CONFIG_SECURITY_SELINUX */

static inline bool compare_selinux_task_context(struct cred *cred,
						const char *context)
{
	return false;
}

static inline bool compare_selinux_inode_context(struct inode *inode,
						 const char *context)
{
	return false;
}

#endif /* CONFIG_SECURITY_SELINUX */

#endif
