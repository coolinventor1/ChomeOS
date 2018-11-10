// SPDX-License-Identifier: GPL-2.0
/*
 * Container Security Monitor module
 *
 * Copyright (c) 2018 Google, Inc
 */

#include "monitor.h"

#include <linux/mount.h>
#include <linux/pid_namespace.h>
#include <linux/timekeeping.h>
#include <linux/xattr.h>
#include <overlayfs/overlayfs.h>
#include <uapi/linux/magic.h>

static bool encode_string(pb_ostream_t *stream, const pb_field_t *field,
			  void * const *arg)
{
	char *str = (char *)*arg;
	if (!pb_encode_tag_for_field(stream, field))
		return false;

	return pb_encode_string(stream, (uint8_t*)str, strlen(str));
}

static bool is_overlayfs_mounted(struct file *file)
{
	struct vfsmount *mnt;
	struct super_block *mnt_sb;

	mnt = file->f_path.mnt;
	if (mnt == NULL)
		return false;

	mnt_sb = mnt->mnt_sb;
	if (mnt_sb == NULL || mnt_sb->s_magic != OVERLAYFS_SUPER_MAGIC)
		return false;

	return true;
}

/*
 * Before the process starts, identify a possible container by checking if the
 * task is on a pid namespace and the target file is using an overlayfs mounting
 * point. This check is valid for COS and GKE but not all existing containers.
 */
static bool is_possible_container(struct task_struct *task,
				  struct file *file)
{
	if (task_active_pid_ns(task) == &init_pid_ns)
		return false;

	return is_overlayfs_mounted(file);
}

int csm_bprm_check_security(struct linux_binprm *bprm)
{
	char *buf;
	struct dentry *dentry;
	char *path;
	int err;
	schema_Event event = schema_Event_init_zero;
	schema_Process *proc;
	schema_Overlay *overlayfs;

	if (!csm_enabled || !is_possible_container(current, bprm->file))
		return 0;

	buf = (char *)__get_free_page(GFP_KERNEL);
	if (!buf)
		return -ENOMEM;

	path = d_path(&bprm->file->f_path, buf, PAGE_SIZE);
	if (IS_ERR(path)) {
		err = PTR_ERR(path);
		goto out_free_buf;
	}

	proc = &event.event.execute.proc;
	proc->creation_timestamp = ktime_get_real_ns();

	/* Add informations about pid in different namespaces */
	proc->pid = task_pid_nr(current);
	proc->parent_pid = task_ppid_nr(current);
	proc->container_pid = task_pid_nr_ns(current, NULL);
	proc->container_parent_pid = task_ppid_nr_ns(current, NULL);

	/* Provide information about the launched binary */
	proc->binary.fullpath.funcs.encode = encode_string;
	proc->binary.fullpath.arg = path;
	dentry = bprm->file->f_path.dentry;
	overlayfs = &proc->binary.filesystem.overlayfs;
	overlayfs->lower_layer = ovl_dentry_lower(dentry);
	overlayfs->upper_layer = ovl_dentry_upper(dentry);
	proc->binary.which_filesystem = schema_File_overlayfs_tag;

	event.which_event = schema_ExecuteEvent_proc_tag;

	err = csm_sendeventproto(GFP_KERNEL, schema_Event_fields, &event);
	 if (err)
		 pr_err("csm_sendeventproto returned %d\n", err);
	err = 0;
out_free_buf:
	free_page((unsigned long)buf);
	return err;
}

