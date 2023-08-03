// SPDX-License-Identifier: GPL-2.0
/*
 * AllowOnly policy for Chromium OS LSM
 *
 * Copyright (C) 2023 Google LLC.
 *
 * Authors:
 *      Dmytro Maluka <dmaluka@google.com>
 *
 * Suggested by Jeff Xu <jeffxu@google.com>
 */

#include <linux/binfmts.h>
#include <linux/fs.h>
#include <linux/loadpin.h>
#include <linux/selinux.h>

#include "utils.h"

/* For now AllowOnly is only used for io_uring. */
#ifdef CONFIG_IO_URING

struct allowed_bprm {
	char *path;
	uid_t uid;
	char *selinux_procsc;
	char *selinux_filesc;
};

#include "allow_only_gen.c"

static bool match_bprm(struct linux_binprm *bprm, struct allowed_bprm *allowed)
{
	if (__kuid_val(bprm->cred->uid) != allowed->uid)
		return false;

	if (!is_pinned_root(file_inode(bprm->file)->i_sb))
		return false;

	if (strcmp(bprm->filename, allowed->path))
		return false;

	if (is_realpath(bprm->filename, &bprm->file->f_path) != 0)
		return false;

	if (!selinux_task_context_match(bprm->cred, allowed->selinux_procsc))
		return false;

	if (!selinux_inode_context_match(file_inode(bprm->file), allowed->selinux_filesc))
		return false;

	return true;
}

bool chromiumos_io_uring_allowed(struct linux_binprm *bprm)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(allowed_io_uring); i++)
		if (match_bprm(bprm, &allowed_io_uring[i]))
			return true;

	return false;
}

#else /* CONFIG_IO_URING */

bool chromiumos_io_uring_allowed(struct linux_binprm *bprm)
{
	return false;
}

#endif /* CONFIG_IO_URING */
