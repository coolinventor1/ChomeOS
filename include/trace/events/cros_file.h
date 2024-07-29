/* SPDX-License-Identifier: GPL-2.0 */

#undef TRACE_SYSTEM
#define TRACE_SYSTEM cros_file

#if !defined(_TRACE_CROS_FILE_H) || defined(TRACE_HEADER_MULTI_READ)
#define _TRACE_CROS_FILE_H

#include <linux/dcache.h>
#include <linux/tracepoint.h>
/*
 *
 * int notify_change(struct user_namespace *, struct dentry *,
 *        struct iattr *, struct inode **);
 */
TRACE_EVENT_CONDITION(cros_notify_change_exit,
	TP_PROTO(struct dentry *dentry, struct iattr *attr, struct inode **i, int ret),
	TP_ARGS(dentry, attr, i, ret),
	TP_CONDITION(dentry && attr),
	TP_STRUCT__entry(
		__array(char, name, 128)
		__array(char, root, 128)
		__array(char, id, 32)
	),
	TP_fast_assign(
		struct qstr *root_name = NULL;
		int name_len = 0;
		struct qstr *dname = NULL;

		dname = &(dentry->d_name);
		memset(__entry->name, 0, 128);
		memset(__entry->root, 0, 128);

		name_len = dname->len > 128 ? 128 : dname->len;
		memmove(__entry->name, dname->name, name_len);

		if (dentry->d_sb && dentry->d_sb->s_root) {
			root_name = &(dentry->d_sb->s_root->d_name);
			name_len = dname->len > 128 ? 128 : dname->len;
			memmove(__entry->root, root_name->name, name_len);
			memmove(__entry->id, dentry->d_sb->s_id, 32);
		}
	),
	TP_printk("do_not_depend:%s root:%s %s", __entry->name, __entry->root, __entry->id)
	);

TRACE_EVENT_CONDITION(cros_notify_change_enter,
	TP_PROTO(struct dentry *dentry, struct iattr *attr, struct inode **i),
	TP_ARGS(dentry, attr, i),
	TP_CONDITION(dentry && attr),
	TP_STRUCT__entry(
		__array(char, name, 128)
		__array(char, root, 128)
		__array(char, id, 32)
	),
	TP_fast_assign(
		struct qstr *root_name = NULL;
		int name_len = 0;
		struct qstr *dname = NULL;

		dname = &(dentry->d_name);
		memset(__entry->name, 0, 128);
		memset(__entry->root, 0, 128);

		name_len = dname->len > 128 ? 128 : dname->len;
		memmove(__entry->name, dname->name, name_len);

		if (dentry->d_sb && dentry->d_sb->s_root) {
			root_name = &(dentry->d_sb->s_root->d_name);
			name_len = dname->len > 128 ? 128 : dname->len;
			memmove(__entry->root, root_name->name, name_len);
			memmove(__entry->id, dentry->d_sb->s_id, 32);
		}
	),
	TP_printk("do_not_depend:%s root:%s %s", __entry->name, __entry->root, __entry->id)
	);

TRACE_EVENT_CONDITION(cros_filp_close_exit,
	TP_PROTO(struct file *filp, fl_owner_t id, int ret),
	TP_ARGS(filp, id, ret),
	TP_CONDITION(filp && filp->f_path.dentry),
	TP_STRUCT__entry(
		__array(char, name, 128)
	),
	TP_fast_assign(
		int name_len = 0;
		struct qstr *dname = NULL;

		dname = &(filp->f_path.dentry->d_name);
		memset(__entry->name, 0, 128);
		name_len = dname->len > 128 ? 128 : dname->len;
		memmove(__entry->name, dname->name, name_len);
	),
	TP_printk("do_not_depend:%s", __entry->name)
	);

TRACE_EVENT_CONDITION(cros_security_inode_rename_exit,
	TP_PROTO(struct inode *old_dir, struct dentry *old_dentry,
		struct inode *new_dir, struct dentry *new_dentry,
		unsigned int flags, int ret),
	TP_ARGS(old_dir, old_dentry, new_dir, new_dentry, flags, ret),
	TP_CONDITION(old_dentry && new_dentry),
	TP_STRUCT__entry(
		__array(char, old_name, 128)
		__array(char, new_name, 128)
	),
	TP_fast_assign(
		int name_len = 0;
		struct qstr *old_dname = NULL;
		struct qstr *new_dname = NULL;

		old_dname = &(old_dentry->d_name);
		new_dname = &(new_dentry->d_name);
		memset(__entry->old_name, 0, 128);
		memset(__entry->new_name, 0, 128);

		name_len = old_dname->len > 128 ? 128 : old_dname->len;
		memmove(__entry->old_name, old_dname->name, name_len);

		name_len = new_dname->len > 128 ? 128 : new_dname->len;
		memmove(__entry->new_name, new_dname->name, name_len);
	),
	TP_printk("do_not_depend: from:%s to:%s", __entry->old_name, __entry->new_name)
	);


TRACE_EVENT_CONDITION(cros_security_inode_link_exit,
	TP_PROTO(struct dentry *old_dentry, struct inode *dir,
		struct dentry *new_dentry, int ret),
	TP_ARGS(old_dentry, dir, new_dentry, ret),
	TP_CONDITION(old_dentry && new_dentry),
	TP_STRUCT__entry(
		__array(char, old_name, 128)
		__array(char, new_name, 128)
	),
	TP_fast_assign(
		int name_len = 0;
		struct qstr *old_dname = NULL;
		struct qstr *new_dname = NULL;

		old_dname = &(old_dentry->d_name);
		new_dname = &(new_dentry->d_name);
		memset(__entry->old_name, 0, 128);
		memset(__entry->new_name, 0, 128);

		name_len = old_dname->len > 128 ? 128 : old_dname->len;
		memmove(__entry->old_name, old_dname->name, name_len);

		name_len = new_dname->len > 128 ? 128 : new_dname->len;
		memmove(__entry->new_name, new_dname->name, name_len);
	),
	TP_printk("do_not_depend: from:%s to:%s", __entry->old_name, __entry->new_name)
	);

TRACE_EVENT_CONDITION(cros_security_inode_unlink_exit,
	TP_PROTO(struct inode *dir,
		struct dentry *old_dentry, int ret),
	TP_ARGS(dir, old_dentry, ret),
	TP_CONDITION(old_dentry && dir),
	TP_STRUCT__entry(
		__array(char, old_dentry, 128)
	),
	TP_fast_assign(
		int name_len = 0;
		struct qstr *old_dname = NULL;

		old_dname = &(old_dentry->d_name);
		memset(__entry->old_dentry, 0, 128);
		name_len = old_dname->len > 128 ? 128 : old_dname->len;
		memmove(__entry->old_dentry, old_dname->name, name_len);
	),
	TP_printk("do_not_depend: unlinked %s", __entry->old_dentry)
	);

TRACE_EVENT_CONDITION(cros_security_sb_mount_exit,
	TP_PROTO(const char *dev_name, const struct path *path,
		const char *type, unsigned long flags, void *data, int ret),
	TP_ARGS(dev_name, path, type, flags, data, ret),
	TP_CONDITION(dev_name && path && type),
	TP_STRUCT__entry(
		__array(char, dev_name, 128)
		__array(char, target_name, 128)
	),
	TP_fast_assign(
		int name_len = 0;
		struct qstr *target_dname = NULL;

		target_dname = &(path->dentry->d_name);
		memset(__entry->dev_name, 0, 128);
		memset(__entry->target_name, 0, 128);
		strncpy(__entry->dev_name, dev_name, 128);
		name_len = target_dname->len > 128 ? 128 : target_dname->len;
		memmove(__entry->target_name, target_dname->name, name_len);
	),
	TP_printk("do_not_depend: dev_name:%s target:%s", __entry->dev_name, __entry->target_name)
	);

TRACE_EVENT_CONDITION(cros_security_sb_umount_exit,
	TP_PROTO(struct vfsmount *mnt, unsigned long flags, int ret),
	TP_ARGS(mnt, flags, ret),
	TP_CONDITION(mnt),
	TP_STRUCT__entry(
		__array(char, root_dir, 128)
	),
	TP_fast_assign(
		int name_len = 0;
		struct qstr *root_dname = NULL;

		root_dname = &(mnt->mnt_root->d_name);
		memset(__entry->root_dir, 0, 128);
		name_len = root_dname->len > 128 ? 128 : root_dname->len;
		strncpy(__entry->root_dir, root_dname->name, 128);
	),
	TP_printk("do_not_depend: unmounted:%s ", __entry->root_dir)
	);
#endif // _TRACE_CROS_NET_H
/* This part must be outside protection */
#include <trace/define_trace.h>
