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
#include <linux/random.h>
#include <overlayfs/overlayfs.h>
#include <uapi/linux/magic.h>
#include <linux/mempool.h>

/* Memory pool for process uuids */
static mempool_t *uuid_pool;

/* unique atomic value for the machine boot instance */
static atomic_t machine_rand = ATOMIC_INIT(0);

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

/*
 * Generates a random identifier for this boot instance.
 * This identifier is generated only when needed to increase the entropy
 * available compared to doing it at early boot.
 */
static u32 get_machine_id(void)
{
	int machineid, old;

	machineid = atomic_read(&machine_rand);

	if (machineid == 0) {
		machineid = (int)get_random_int();
		if (machineid == 0)
			machineid = 1;
		old = atomic_cmpxchg(&machine_rand, 0, machineid);

		/* If someone beat us, use their value. */
		if (old != 0)
			machineid = old;
	}

	return (u32)machineid;
}

/*
 * Generate a 128-bit unique identifier for the process by appending:
 *  - A machine identifier unique per boot.
 *  - The start time of the process in nanoseconds.
 *  - The tgid for the set of threads in a process.
 */
static int get_process_uuid(struct task_struct *task, char *buffer, size_t size)
{
	union process_uuid id = {};

	memset(buffer, 0, size);

	if (WARN_ON(size < PROCESS_UUID_STR_SIZE))
		return -EINVAL;

	id.machineid = get_machine_id();
	id.start_time = ktime_mono_to_real(task->start_time);
	id.tgid = task_tgid_nr(task);

	bin2hex(buffer, id.data, sizeof(id.data));
	return 0;
}

static int get_process_uuid_by_pid(pid_t pid_nr, char *buffer, size_t size)
{
	int err;
	struct task_struct *task = NULL;

	rcu_read_lock();
	task = find_task_by_pid_ns(pid_nr, &init_pid_ns);
	if (!task) {
		err = -ENOENT;
		goto out;
	}
	err = get_process_uuid(task, buffer, size);
out:
	rcu_read_unlock();
	return err;
}

int csm_bprm_check_security(struct linux_binprm *bprm)
{
	char *buf;
	struct dentry *dentry;
	char *path;
	char *puuid = NULL, *parent_puuid = NULL;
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

	/* Generate unique identifier for the process and its parent */
	puuid = mempool_alloc(uuid_pool, GFP_KERNEL);
	if (!puuid) {
		err = -ENOMEM;
		goto out_free_buf;
	}

	parent_puuid = mempool_alloc(uuid_pool, GFP_KERNEL);
	if (!parent_puuid) {
		err = -ENOMEM;
		goto out_free_buf;
	}

	err = get_process_uuid(current, puuid, PROCESS_UUID_STR_SIZE);
	if (err)
		goto out_free_buf;

	proc->uuid.funcs.encode = encode_string;
	proc->uuid.arg = puuid;

	if (proc->parent_pid) {
		err = get_process_uuid_by_pid(proc->parent_pid, parent_puuid,
					      PROCESS_UUID_STR_SIZE);
		/* Report the parent process if available. */
		if (!err) {
			proc->parent_uuid.funcs.encode = encode_string;
			proc->parent_uuid.arg = parent_puuid;
		} else if (err != -ENOENT) {
			goto out_free_buf;
		}
	}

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
	mempool_free(parent_puuid, uuid_pool);
	mempool_free(puuid, uuid_pool);
	free_page((unsigned long)buf);
	return err;
}

int process_initialize(void)
{
	uuid_pool = mempool_create_kmalloc_pool(NR_CPUS * 2,
						PROCESS_UUID_STR_SIZE);
	if (!uuid_pool) {
		pr_err("failed to allocate process uuid memory pool\n");
		return -ENOMEM;
	}

	return 0;
}
