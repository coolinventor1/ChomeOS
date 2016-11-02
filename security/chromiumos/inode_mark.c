/*
 * Linux Security Module for Chromium OS
 *
 * Copyright 2016 Google Inc. All Rights Reserved
 *
 * Authors:
 *      Mattias Nissler <mnissler@chromium.org>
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

#include <linux/atomic.h>
#include <linux/compiler.h>
#include <linux/dcache.h>
#include <linux/fs.h>
#include <linux/fsnotify_backend.h>
#include <linux/hash.h>
#include <linux/mutex.h>
#include <linux/rculist.h>
#include <linux/slab.h>
#include <linux/spinlock.h>

#include "inode_mark.h"

/*
 * This file implements facilities to pin inodes in core and attach some
 * meta data to them. We use fsnotify inode marks as a vehicle to attach the
 * meta data.
 */
struct chromiumos_inode_mark {
	struct fsnotify_mark mark;
	struct inode *inode;
	atomic_t traversal_policy;
};

static inline struct chromiumos_inode_mark *
chromiumos_to_inode_mark(struct fsnotify_mark *mark)
{
	return container_of(mark, struct chromiumos_inode_mark, mark);
}

/*
 * Hashtable entry that contains tracking information specific to the file
 * system identified by the corresponding super_block. This contains the
 * fsnotify group that holds all the marks for inodes belonging to the
 * super_block.
 */
struct chromiumos_super_block_mark {
	atomic_t refcnt;
	struct hlist_node node;
	struct super_block *sb;
	struct fsnotify_group *fsn_group;
};

#define CHROMIUMOS_SUPER_BLOCK_HASH_BITS 8
#define CHROMIUMOS_SUPER_BLOCK_HASH_SIZE (1 << CHROMIUMOS_SUPER_BLOCK_HASH_BITS)

static struct hlist_head chromiumos_super_block_hash_table
	[CHROMIUMOS_SUPER_BLOCK_HASH_SIZE] __read_mostly;
static DEFINE_MUTEX(chromiumos_super_block_hash_lock);

static struct hlist_head *chromiumos_super_block_hlist(struct super_block *sb)
{
	return &chromiumos_super_block_hash_table[hash_ptr(
		sb, CHROMIUMOS_SUPER_BLOCK_HASH_BITS)];
}

static void chromiumos_super_block_put(struct chromiumos_super_block_mark *sbm)
{
	if (atomic_dec_and_test(&sbm->refcnt)) {
		mutex_lock(&chromiumos_super_block_hash_lock);
		hlist_del_rcu(&sbm->node);
		mutex_unlock(&chromiumos_super_block_hash_lock);

		synchronize_rcu();

		fsnotify_destroy_group(sbm->fsn_group);
		kfree(sbm);
	}
}

static struct chromiumos_super_block_mark *
chromiumos_super_block_lookup(struct super_block *sb)
{
	struct hlist_head *hlist = chromiumos_super_block_hlist(sb);
	struct chromiumos_super_block_mark *sbm;

	rcu_read_lock();
	hlist_for_each_entry_rcu(sbm, hlist, node) {
		if (sbm->sb == sb && atomic_inc_not_zero(&sbm->refcnt)) {
			rcu_read_unlock();
			return sbm;
		}
	}
	rcu_read_unlock();

	return NULL;
}

static int chromiumos_handle_fsnotify_event(struct fsnotify_group *group,
					    struct inode *inode,
					    struct fsnotify_mark *inode_mark,
					    struct fsnotify_mark *vfsmount_mark,
					    u32 mask, void *data, int data_type,
					    const unsigned char *file_name,
					    u32 cookie)
{
	/*
	 * This should never get called because a zero mask is set on the inode
	 * marks. All cases of marks going away (inode deletion, unmount,
	 * explicit removal) are handled in chromiumos_freeing_mark.
	 */
	WARN_ON_ONCE(1);
	return 0;
}

static void chromiumos_freeing_mark(struct fsnotify_mark *mark,
				    struct fsnotify_group *group)
{
	struct chromiumos_inode_mark *inode_mark =
		chromiumos_to_inode_mark(mark);

	spin_lock(&mark->lock);
	if (inode_mark->inode) {
		iput(inode_mark->inode);
		inode_mark->inode = NULL;
	}
	spin_unlock(&mark->lock);

	chromiumos_super_block_put(group->private);
}

static const struct fsnotify_ops chromiumos_fsn_ops = {
	.handle_event = chromiumos_handle_fsnotify_event,
	.freeing_mark = chromiumos_freeing_mark,
};

static struct chromiumos_super_block_mark *
chromiumos_super_block_get(struct super_block *sb)
{
	struct hlist_head *hlist = chromiumos_super_block_hlist(sb);
	struct chromiumos_super_block_mark *sbm;
	struct chromiumos_super_block_mark *new_sbm = NULL;

	mutex_lock(&chromiumos_super_block_hash_lock);
	hlist_for_each_entry_rcu(sbm, hlist, node) {
		if (sbm->sb == sb && atomic_inc_not_zero(&sbm->refcnt))
			goto out;
	}

	/* No match found, create a new entry. */
	new_sbm = kzalloc(sizeof(*new_sbm), GFP_KERNEL);
	if (!new_sbm) {
		sbm = ERR_PTR(-ENOMEM);
		goto out;
	}

	atomic_set(&new_sbm->refcnt, 1);
	new_sbm->sb = sb;
	new_sbm->fsn_group = fsnotify_alloc_group(&chromiumos_fsn_ops);
	if (IS_ERR(new_sbm->fsn_group)) {
		sbm = ERR_CAST(new_sbm->fsn_group);
		goto out;
	}
	new_sbm->fsn_group->private = new_sbm;
	hlist_add_head_rcu(&new_sbm->node, hlist);

	mutex_unlock(&chromiumos_super_block_hash_lock);
	return new_sbm;

out:
	kfree(new_sbm);
	mutex_unlock(&chromiumos_super_block_hash_lock);
	return sbm;
}

static void chromiumos_free_mark(struct fsnotify_mark *mark)
{
	kfree(mark);
}

int chromiumos_update_symlink_traversal_policy(
	struct inode *inode, enum chromiumos_symlink_traversal_policy policy)
{
	struct chromiumos_super_block_mark *sbm;
	struct chromiumos_inode_mark *inode_mark;
	struct fsnotify_mark *mark;
	int ret;

	sbm = chromiumos_super_block_get(inode->i_sb);
	if (IS_ERR(sbm))
		return PTR_ERR(sbm);

	mutex_lock(&sbm->fsn_group->mark_mutex);
	mark = fsnotify_find_inode_mark(sbm->fsn_group, inode);

	/* Drop the mark if present. */
	if (policy == CHROMIUMOS_SYMLINK_TRAVERSAL_INHERIT) {
		if (!mark) {
			ret = 0;
			goto error_unlock;
		}

		/*
		 * The mark must be destroyed after unlocking, so this can't use
		 * the common exit path.
		 */
		mutex_unlock(&sbm->fsn_group->mark_mutex);
		fsnotify_destroy_mark(mark, sbm->fsn_group);
		fsnotify_put_mark(mark);
		chromiumos_super_block_put(sbm);
		return 0;
	}

	/* Update existing mark. */
	if (mark) {
		inode_mark = chromiumos_to_inode_mark(mark);
		atomic_set(&inode_mark->traversal_policy, policy);
		fsnotify_put_mark(mark);
		goto error_unlock;
	}

	/* Create and add a new mark. */
	inode = igrab(inode);
	if (!inode) {
		ret = -ENOENT;
		goto error_unlock;
	}

	inode_mark = kzalloc(sizeof(*inode_mark), GFP_KERNEL);
	if (!inode_mark) {
		ret = -ENOMEM;
		goto error_iput;
	}

	mark = &inode_mark->mark;
	fsnotify_init_mark(mark, chromiumos_free_mark);
	inode_mark->inode = inode;
	atomic_set(&inode_mark->traversal_policy, policy);
	ret = fsnotify_add_mark_locked(mark, sbm->fsn_group, inode, NULL,
				       false);
	if (ret)
		goto error_free_mark;

	/* Don't drop the sbm reference so the created mark is accounted for. */
	mutex_unlock(&sbm->fsn_group->mark_mutex);
	return 0;

error_free_mark:
	kfree(inode_mark);
error_iput:
	iput(inode);
error_unlock:
	mutex_unlock(&sbm->fsn_group->mark_mutex);
	chromiumos_super_block_put(sbm);
	return ret;
}

int chromiumos_flush_symlink_traversal_policy(struct super_block *sb)
{
	struct chromiumos_super_block_mark *sbm;

	sbm = chromiumos_super_block_lookup(sb);
	if (sbm) {
		fsnotify_clear_marks_by_group(sbm->fsn_group);
		chromiumos_super_block_put(sbm);
	}

	return 0;
}

enum chromiumos_symlink_traversal_policy
chromiumos_get_symlink_traversal_policy(struct dentry *dentry)
{
	struct chromiumos_super_block_mark *sbm;
	enum chromiumos_symlink_traversal_policy policy;

	sbm = chromiumos_super_block_lookup(dentry->d_inode->i_sb);
	if (!sbm)
		return CHROMIUMOS_SYMLINK_TRAVERSAL_INHERIT;

	/* Walk the dentry path and look for a traversal policy. */
	rcu_read_lock();
	while (1) {
		struct fsnotify_mark *mark = fsnotify_find_inode_mark(
			sbm->fsn_group, dentry->d_inode);
		if (mark) {
			struct chromiumos_inode_mark *inode_mark =
				chromiumos_to_inode_mark(mark);
			policy = atomic_read(&inode_mark->traversal_policy);
			fsnotify_put_mark(mark);

			if (policy != CHROMIUMOS_SYMLINK_TRAVERSAL_INHERIT)
				break;
		}

		if (IS_ROOT(dentry))
			break;
		dentry = dentry->d_parent;
	}
	rcu_read_unlock();

	chromiumos_super_block_put(sbm);

	return policy;
}
