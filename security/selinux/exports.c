// SPDX-License-Identifier: GPL-2.0-only

#include <linux/cred.h>
#include <linux/fs.h>

#include "security.h"
#include "objsec.h"

static bool compare_context(u32 sid, const char *context)
{
	char *str = NULL;
	u32 len;
	int rc;
	bool ret = false;

	rc = security_sid_to_context(&selinux_state, sid, &str, &len);
	if (rc) {
		pr_err("security_sid_to_context(sid=%u) error: %d\n", sid, rc);
		goto out;
	}

	if (str && !strcmp(str, context))
		ret = true;
out:
	if (str)
		kfree(str);
	return ret;
}

bool selinux_task_context_match(struct cred *cred, const char *context)
{
	return compare_context(selinux_cred(cred)->sid, context);
}

bool selinux_inode_context_match(struct inode *inode, const char *context)
{
	return compare_context(selinux_inode(inode)->sid, context);
}
