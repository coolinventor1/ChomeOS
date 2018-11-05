// SPDX-License-Identifier: GPL-2.0
/*
 * Container Security Monitor module
 *
 * Copyright (c) 2018 Google, Inc
 */

#include "monitor.h"

#include <linux/lsm_hooks.h>
#include <linux/module.h>
#include <linux/sysctl.h>

/* protects csm_enabled, csm_host_port, and csm_vsocket */
DECLARE_RWSEM(csm_rwsem);

/*
 * Is monitoring enabled? Defaults to disabled.
 * This variable might be used without locking csm_rwsem to check if an LSM hook
 * can bail quickly. The semaphore is taken later to ensure CSM is still
 * enabled.
 */
bool csm_enabled;

/* securityfs control files */
static struct dentry *csm_dir;
static struct dentry *csm_enabled_file;

bool is_csm_enabled(void)
{
	bool ret;

	down_read(&csm_rwsem);
	ret = csm_enabled;
	up_read(&csm_rwsem);

	return ret;
}

static int csm_enable(void)
{
	int err;

	/* Expect the lock to be held before this call. */
	BUG_ON(!rwsem_is_locked(&csm_rwsem));

	err = vsock_enable();
	if (err)
		return err;

	csm_enabled = true;
	return 0;
}

static void csm_disable(void)
{
	/* Expect the lock to be held before this call. */
	BUG_ON(!rwsem_is_locked(&csm_rwsem));

	vsock_disable();
	csm_enabled = false;
	pr_info("disabled\n");
}

static ssize_t csm_enabled_read(struct file *file, char __user *buf,
				size_t count, loff_t *ppos)
{
	const char *str = csm_enabled ? "1\n" : "0\n";

	return simple_read_from_buffer(buf, count, ppos, str, 2);
}

static ssize_t csm_enabled_write(struct file *file, const char __user *buf,
				 size_t count, loff_t *ppos)
{
	bool enabled;
	int err;

	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;

	if (count <= 0 || count > PAGE_SIZE || *ppos)
		return -EINVAL;

	err = kstrtobool_from_user(buf, count, &enabled);
	if (err)
		return err;

	down_write(&csm_rwsem);

	if (enabled != csm_enabled) {
		if (enabled) {
			err = csm_enable();
			if (err)
				goto out_unlock;
		} else {
			csm_disable();
		}
	}
	err = 0;
out_unlock:
	up_write(&csm_rwsem);
	return err ?: count;
}

static const struct file_operations csm_enabled_fops = {
	.read = csm_enabled_read,
	.write = csm_enabled_write,
};

static struct security_hook_list csm_hooks[] __lsm_ro_after_init = {
	LSM_HOOK_INIT(bprm_check_security, csm_bprm_check_security),
};

static int __init csm_hooks_init(void)
{
	int err;

	err = vsock_initialize();
	if (err)
		return err;

	err = process_initialize();
	if (err)
		return err;

	security_add_hooks(csm_hooks, ARRAY_SIZE(csm_hooks), "csm");
	pr_info("registered hooks\n");
	return 0;
}

static int __init csm_fs_init(void)
{
	int err;

	csm_dir = securityfs_create_dir("container_monitor", NULL);
	if (IS_ERR(csm_dir)) {
		err = PTR_ERR(csm_dir);
		goto error;
	}

	csm_enabled_file = securityfs_create_file("enabled", 0644, csm_dir,
						  NULL, &csm_enabled_fops);
	if (IS_ERR(csm_enabled_file)) {
		err = PTR_ERR(csm_enabled_file);
		goto error_rmdir;
	}

	err = vsock_setup_securityfs(csm_dir);
	if (err)
		goto error_rm_enabled;

	pr_info("created securityfs control files\n");
	return 0;

error_rm_enabled:
	securityfs_remove(csm_enabled_file);
error_rmdir:
	securityfs_remove(csm_dir);
error:
	pr_warn("fs initialization error: %d", err);
	return err;
}

security_initcall(csm_hooks_init);
late_initcall(csm_fs_init);
