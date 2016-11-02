/*
 * Linux Security Module for Chromium OS
 *
 * Copyright 2011 Google Inc. All Rights Reserved
 *
 * Authors:
 *      Stephan Uphoff  <ups@google.com>
 *      Kees Cook       <keescook@chromium.org>
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#define pr_fmt(fmt) "Chromium OS LSM: " fmt

#include <linux/module.h>
#include <linux/security.h>
#include <linux/sched.h>	/* current and other task related stuff */
#include <linux/fs.h>
#include <linux/fs_struct.h>
#include <linux/mount.h>
#include <linux/path.h>
#include <linux/rculist.h>
#include <linux/spinlock.h>
#include <linux/hash.h>
#include <linux/namei.h>
#include <linux/xattr.h>

#include "utils.h"

int chromiumos_security_sb_mount(const char *dev_name, struct path *path,
				 const char *type, unsigned long flags,
				 void *data)
{
#ifdef CONFIG_SECURITY_CHROMIUMOS_NO_SYMLINK_MOUNT
	if (current->total_link_count) {
		char *cmdline;

		cmdline = printable_cmdline(current);
		pr_notice("Mount path with symlinks prohibited - "
			"pid=%d cmdline=%s\n",
			task_pid_nr(current), cmdline);
		kfree(cmdline);
		return -ELOOP;
	}
#endif

	return 0;
}

static void report_load(const char *origin, struct path *path, char *operation)
{
	char *alloced = NULL, *cmdline;
	char *pathname; /* Pointer to either static string or "alloced". */

	if (!path)
		pathname = "<unknown>";
	else {
		/* We will allow 11 spaces for ' (deleted)' to be appended */
		alloced = pathname = kmalloc(PATH_MAX+11, GFP_KERNEL);
		if (!pathname)
			pathname = "<no_memory>";
		else {
			pathname = d_path(path, pathname, PATH_MAX+11);
			if (IS_ERR(pathname))
				pathname = "<too_long>";
			else {
				pathname = printable(pathname);
				kfree(alloced);
				alloced = pathname;
			}
		}
	}

	cmdline = printable_cmdline(current);

	pr_notice("%s %s obj=%s pid=%d cmdline=%s\n", origin,
		  operation, pathname, task_pid_nr(current), cmdline);

	kfree(cmdline);
	kfree(alloced);
}

static int module_locking = 1;
static struct super_block *locked_root;
static DEFINE_SPINLOCK(locked_root_spinlock);

#ifdef CONFIG_SYSCTL
static int zero;
static int one = 1;

static struct ctl_path chromiumos_sysctl_path[] = {
	{ .procname = "kernel", },
	{ .procname = "chromiumos", },
	{ }
};

static struct ctl_table chromiumos_sysctl_table[] = {
	{
		.procname       = "module_locking",
		.data           = &module_locking,
		.maxlen         = sizeof(int),
		.mode           = 0644,
		.proc_handler   = proc_dointvec_minmax,
		.extra1         = &zero,
		.extra2         = &one,
	},
	{ }
};

/*
 * This must be called after early kernel init, since then the rootdev
 * is available.
 */
static void check_locking_enforcement(struct super_block *mnt_sb)
{
	bool ro;

	/*
	 * If module locking is not enforced via a read-only block
	 * device, allow sysctl to change modes for testing.
	 */
	if (mnt_sb->s_bdev) {
		ro = bdev_read_only(mnt_sb->s_bdev);
		pr_info("dev(%u,%u): %s\n",
			MAJOR(mnt_sb->s_bdev->bd_dev),
			MINOR(mnt_sb->s_bdev->bd_dev),
			ro ? "read-only" : "writable");
	} else {
		/*
		 * In the weird case where there is no underlying block device
		 * (e.g. tmpfs), assume it is read-only.
		 */
		ro = 1;
		pr_info("dev(?,?): No s_bdev, assuming read-only.\n");
	}

	if (!ro) {
		if (!register_sysctl_paths(chromiumos_sysctl_path,
					   chromiumos_sysctl_table))
			pr_notice("sysctl registration failed!\n");
		else
			pr_info("module locking can be disabled.\n");
	} else
		pr_info("module locking engaged.\n");
}
#else
static void check_locking_enforcement(void) { }
#endif

void chromiumos_security_sb_free(struct super_block *sb)
{
	/*
	 * When unmounting the filesystem we were using for module
	 * pinning, we must release our reservation, but make sure
	 * no other modules can be loaded.
	 */
	if (!IS_ERR_OR_NULL(locked_root) && sb == locked_root) {
		locked_root = ERR_PTR(-EIO);
		pr_info("umount pinned fs: refusing further module loads\n");
	}
}

static int check_pinning(const char *origin, struct file *file)
{
	struct vfsmount *module_root;

	if (!file) {
		if (!module_locking) {
			report_load(origin, NULL, "old-api-locking-ignored");
			return 0;
		}

		report_load(origin, NULL, "old-api-denied");
		return -EPERM;
	}

	module_root = file->f_path.mnt;

	/* First loaded module defines the root for all others. */
	spin_lock(&locked_root_spinlock);
	/*
	 * locked_root is only NULL at startup. Otherwise, it is either
	 * a valid reference, or an ERR_PTR.
	 */
	if (!locked_root) {
		locked_root = module_root->mnt_sb;
		/*
		 * Unlock now since it's only locked_root we care about.
		 * In the worst case, we will (correctly) report locking
		 * failures before we have announced that locking is
		 * enabled. This would be purely cosmetic.
		 */
		spin_unlock(&locked_root_spinlock);
		check_locking_enforcement(locked_root);
		report_load(origin, &file->f_path, "locked");
	} else {
		spin_unlock(&locked_root_spinlock);
	}

	if (IS_ERR_OR_NULL(locked_root) || module_root->mnt_sb != locked_root) {
		if (unlikely(!module_locking)) {
			report_load(origin, &file->f_path,
				    "locking-ignored");
			return 0;
		}

		report_load(origin, &file->f_path, "denied");
		return -EPERM;
	}

	return 0;
}

int chromiumos_security_load_module(struct file *file)
{
	return check_pinning("init_module", file);
}

int chromiumos_security_load_firmware(struct file *file, char *buf, size_t size)
{
	return check_pinning("request_firmware", file);
}

/* Indicates symlink traversal policy. */
enum symlink_policy {
	SYMLINK_INHERIT,  /* Defer to root inode. */
	SYMLINK_ALLOW,
	SYMLINK_BLOCK,
};

/* Per-inode hashtable entry. */
struct inode_entry {
	struct hlist_node node;
	struct rcu_head rcu;
	struct inode *inode;
	enum symlink_policy policy;
};

/*
 * We keep a hashtable of inode_entry structs for all inodes that are the root
 * of some mounted file system tree (note that in case of bind mounts this is
 * not necessarily the root inode of the file system). We store the symlink
 * traversal policy within the inode_entry. We're using the inode pointer as an
 * identifier for the inode. This relies on the fact that inodes which are the
 * root of a mounted tree are pinned in core due to the corresponding dentry
 * being held by the mount. Hence, they will never be evicted and reloaded and
 * their their address in memory remains stable as long as the mount they're at
 * the root remains present.
 *
 * Note that a better way to do this would be via a per-mount flag, but LSMs are
 * generally only aware of superblocks, not individual mount instances, so we
 * wouldn't be able to allow exceptions to the symlink policy for certain
 * subtrees on a file system. The consequence of tying the link flag to the
 * inode is that all mounts of a given subtree will share the same flag
 * polarity. That's a restriction which doesn't cause problems for our use cases
 * though.
 */
#define INODE_STATE_HASH_BITS 8
#define INODE_STATE_HASH_SIZE (1 << INODE_STATE_HASH_BITS)
static struct hlist_head inode_state_hash[INODE_STATE_HASH_SIZE] __read_mostly;
static DEFINE_SPINLOCK(inode_state_lock);

static struct hlist_head *inode_state_hlist(struct inode *inode)
{
	return &inode_state_hash[hash_ptr(inode, INODE_STATE_HASH_BITS)];
}

static void inode_entry_free(struct rcu_head *rcu)
{
	kfree(container_of(rcu, struct inode_entry, rcu));
}

void chromiumos_security_inode_free_slow(struct inode *inode)
{
	struct hlist_head *hlist = inode_state_hlist(inode);
	struct inode_entry *entry;

	spin_lock(&inode_state_lock);
	hlist_for_each_entry_rcu(entry, hlist, node) {
		if (entry->inode == inode) {
			hlist_del_rcu(&entry->node);
			call_rcu(&entry->rcu, inode_entry_free);
		}
	}
	spin_unlock(&inode_state_lock);
}

static int check_traversal_for_inode(struct inode *inode, int *allowed)
{
	struct hlist_head *hlist = inode_state_hlist(inode);
	struct inode_entry *entry;
	enum symlink_policy policy = SYMLINK_INHERIT;

	rcu_read_lock();
	hlist_for_each_entry_rcu(entry, hlist, node) {
		if (entry->inode == inode) {
			policy = entry->policy;
			break;
		}
	}
	rcu_read_unlock();

	*allowed = policy != SYMLINK_BLOCK;
	return policy != SYMLINK_INHERIT;
}

int chromiumos_security_inode_follow_link(struct dentry *dentry,
					  struct nameidata *nd)
{
	int traversal_allowed = 1;

	/*
	 * Check the mount's root inode first, fall back to the file system root
	 * inode if the mount root inode doesn't yield a decision.
	 */
	if (check_traversal_for_inode(nd->path.mnt->mnt_root->d_inode,
				      &traversal_allowed) ||
	    check_traversal_for_inode(nd->path.mnt->mnt_sb->s_root->d_inode,
				      &traversal_allowed)) {
		return traversal_allowed ? 0 : -EACCES;
	}

	return 0;
}

static void update_inode_xattr(struct inode *inode, const char *name,
			       const void *value, size_t size, int flags)
{
	struct hlist_head *hlist = inode_state_hlist(inode);
	struct inode_entry *entry;
	struct inode_entry *new_entry;

	/* See whether the attribute name matches. */
	if (strcmp(name, XATTR_SECURITY_PREFIX "cros.symlink_policy"))
		return;

	/* Construct an appropriate entry. */
	new_entry = kmalloc(sizeof(struct inode_entry), GFP_NOFS);
	if (!new_entry)
		return;  /* We could panic, but that may lead to DoS...  */

	INIT_HLIST_NODE(&new_entry->node);
	new_entry->inode = inode;
	new_entry->policy = SYMLINK_INHERIT;
	if (value) {
		if (size == 5 && !strncmp(value, "allow", size))
			new_entry->policy = SYMLINK_ALLOW;
		else if (size == 5 && !strncmp(value, "block", size))
			new_entry->policy = SYMLINK_BLOCK;
	}

	/* See whether there's already an entry for |inode| to replace. */
	spin_lock(&inode_state_lock);
	hlist_for_each_entry_rcu(entry, hlist, node) {
		if (entry->inode == inode) {
			hlist_replace_rcu(&entry->node, &new_entry->node);
			call_rcu(&entry->rcu, inode_entry_free);
			spin_unlock(&inode_state_lock);
			return;
		}
	}

	/* No matching entry, add a new one. */
	hlist_add_head_rcu(&new_entry->node, hlist);
	spin_unlock(&inode_state_lock);
}

void chromiumos_security_inode_post_setxattr(struct dentry *dentry,
					     const char *name,
					     const void *value, size_t size,
					     int flags)
{
	update_inode_xattr(dentry->d_inode, name, value, size, flags);
}

int chromiumos_security_inode_setsecurity(struct inode *inode, const char *name,
					  const void *value, size_t size,
					  int flags)
{
	update_inode_xattr(inode, name, value, size, flags);
	return 0;
}

static int __init chromiumos_security_init(void)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(inode_state_hash); i++)
		INIT_HLIST_HEAD(&inode_state_hash[i]);

	pr_info("enabled");

	return 0;
}
security_initcall(chromiumos_security_init);

/* Should not be mutable after boot, so not listed in sysfs (perm == 0). */
module_param(module_locking, int, 0);
MODULE_PARM_DESC(module_locking, "Module loading restrictions (default: true)");
