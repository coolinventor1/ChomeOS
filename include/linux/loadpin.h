/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef _LINUX_LOADPIN_H
#define _LINUX_LOADPIN_H

#include <linux/fs.h>

#ifdef CONFIG_SECURITY_LOADPIN

bool is_pinned_root(struct super_block *sb);

#else /* CONFIG_SECURITY_LOADPIN */

static inline bool is_pinned_root(struct super_block *sb)
{
	return false;
}

#endif /* CONFIG_SECURITY_LOADPIN */

#endif
