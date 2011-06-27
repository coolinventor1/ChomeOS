/*
 *  linux/drivers/char/anonshm.c
 *
 *  Copyright (C) 2011 The Chromium OS Authors <chromium-os-dev@chromium.org>
 *
 */

#include <linux/mm.h>
#include <linux/miscdevice.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/mman.h>
#include <linux/module.h>
#include <linux/capability.h>
#include <linux/ptrace.h>
#include <linux/device.h>
#include <linux/backing-dev.h>
#include <linux/file.h>

/* Allows anonshm to override ~VM_MAYEXEC if /dev is noexec. */
static int mayexec;
module_param(mayexec, bool, 0);

struct anonshm_state {
	struct file *vm_file;
	unsigned long vm_flags;
	const struct vm_operations_struct *vm_ops;
};

static int mmap_anonshm(struct file *file, struct vm_area_struct *vma)
{
	int ret = -ENOSYS;
	struct anonshm_state *state = NULL;
#ifndef CONFIG_MMU
	goto out;
#endif
	/* Private mappings should be done via /dev/zero. */
	ret = -EINVAL;
	if ((vma->vm_flags & VM_SHARED) == 0)
		goto out;

	state = file->private_data;
	ret = 0;
	if (!state) {
		state = kzalloc(sizeof(struct anonshm_state), GFP_KERNEL);
		ret = -ENOMEM;
		if (!state)
			goto out;
		/* XXX: If this is dropped, then what happens when remapped
		 * with a different size VMA?
		 */
		vma->vm_flags |= VM_NORESERVE;
		ret = shmem_zero_setup(vma);
		if (ret)
			goto out;
		if (mayexec)
			vma->vm_flags |= VM_MAYEXEC;

		get_file(vma->vm_file);  /* for the life of @state */
		state->vm_file = vma->vm_file;
		state->vm_ops = vma->vm_ops;
		state->vm_flags = vma->vm_flags;
		file->private_data = state;
		goto out;
	}
	get_file(state->vm_file);  /* for the life of the mapping */
	vma->vm_file = state->vm_file;
	vma->vm_ops = state->vm_ops;
	/* Enforce sharing of the original flags except permissions */
	vma->vm_flags = (state->vm_flags & (~(VM_READ|VM_WRITE|VM_EXEC))) |
			(vma->vm_flags & (VM_READ|VM_WRITE|VM_EXEC));
out:
	if (ret)
		kfree(state);
	return ret;
}

static int open_anonshm(struct inode *inode, struct file *file)
{
	file->f_mapping->backing_dev_info = &anonshm_bdi;
}

static int release_anonshm(struct inode *inode, struct file *file)
{
	struct anonshm_state *state = file->private_data;
	if (state)
		fput(state->vm_file);
	kfree(state);
	return 0;
}

static const struct file_operations anonshm_fops = {
	.mmap		= mmap_anonshm,
	.open		= open_anonshm,
	.release	= release_anonshm,
};

/*
 * capabilities for /dev/anonshm
 * - permits private mappings, "copies" are taken of the source of zeros
 * - no writeback happens
 * Maps may be shared by remapping the same opened file.
 */
static struct backing_dev_info zero_bdi = {
	.name		= "char/anonshm",
	.capabilities	= BDI_CAP_MAP_COPY | BDI_CAP_NO_ACCT_AND_WRITEBACK,
};

static const struct miscdevice anonshm_miscdev = {
	MISC_DYNAMIC_MINOR,
	"anonshm",
	 anonshm_fops,
};

static int anonshm_init(void)
{
	int err;

	err = bdi_init(&anonshm_bdi);
	if (err)
		return err;

	err = misc_register(&anonshm_miscdev);
	if (err)
		printk(KERN_ERR "unable to register /dev/anonshm\n");
	return err;
}

static void anonshm_fini(void)
{
	if (misc_unregister(&anonshm_miscdev))
		printk(KERN_ERR "unable to unregister /dev/anonshm\n");
}

module_init(anonshm_init);
module_exit(anonshm_fini);
