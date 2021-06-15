// SPDX-License-Identifier: GPL-2.0
#include <linux/types.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/mktme.h>
#include <linux/fs.h>
#include <linux/key-type.h>
#include <linux/miscdevice.h>
#include <linux/pseudo_fs.h>
#include <linux/mount.h>
#include <linux/pagemap.h>

#include <asm/cacheflush.h>
#include <asm/mktme.h>

static struct kmem_cache *mktmefs_inode_cache __read_mostly;
static struct vfsmount *mktmefs_mnt __read_mostly;

struct mktmefs_inode {
	struct inode inode;
	struct key *key;
	unsigned long size;
	unsigned long flags;
};

static struct mktmefs_inode *to_mktmefs_inode(struct inode *inode)
{
	return container_of(inode, struct mktmefs_inode, inode);
}

struct mktme_file_data {
	struct key *key;
	struct mm_struct *mm;
};

static int deny_access(struct vm_area_struct *vma, unsigned long addr,
		      void *buf, int len, int write)
{
	return 0;
}

/*
 * Flush the possible dirty CPU cache lines related with
 * this kernel VA without the keyid before handling this
 * to the user space.
 */
static void mktme_flush_page_cache_atomic(struct page *page)
{
	void *va;

	if (!page)
		return;

	va = kmap_atomic(page);
	clflush_cache_range(va, PAGE_SIZE);
	kunmap_atomic(va);
}

static vm_fault_t mktme_mem_fault(struct vm_fault *vmf)
{
	vm_fault_t ret = filemap_fault(vmf);

	if (ret & (VM_FAULT_ERROR | VM_FAULT_NOPAGE | VM_FAULT_RETRY))
		return ret;

	mktme_flush_page_cache_atomic(vmf->page);

	return ret;
}

static struct vm_operations_struct mktme_mem_vmops = {
	.access		= deny_access,
	.fault		= mktme_mem_fault,
};

extern int mktme_keyid_from_key(struct key *key);
static int mktme_file_mmap(struct file *file, struct vm_area_struct *vma)
{
	pgprotval_t new_prot;
	struct mktme_file_data *data = file->private_data;
	int keyid;

	if (unlikely(!data->key))
		return -ENOKEY;

	keyid = mktme_keyid_from_key(data->key);

	WARN_ON_ONCE(keyid == 0);

	/*
	 * Set keyID to vm_page_prot so that #PF handler can correctly setup
	 * keyID into PTE.
	 */
	new_prot = pgprot_val(vma->vm_page_prot);
	new_prot &= ~mktme_keyid_mask();
	new_prot |= (unsigned long)keyid << mktme_keyid_shift();
	vma->vm_page_prot = __pgprot(new_prot);

	vma->vm_flags &= ~(VM_MAYWRITE | VM_MAYEXEC);

	/* Don't include in core dump */
	vma->vm_flags |= VM_DONTDUMP;
	/* Mark it as VM_IO to prevent the possible kernel accessing */
	vma->vm_flags |= VM_IO;

	vma->vm_ops = &mktme_mem_vmops;

	vma->vm_private_data = (void *)data->key;

	/*
	 * Mapped as private will use copy-on-write which cannot be supported.
	 */
	if (!(vma->vm_flags & VM_SHARED) && vma->vm_mm)
		set_bit(MMF_UNSTABLE, &vma->vm_mm->flags);

	return 0;
}

static int mktme_file_release(struct inode *inode, struct file *file)
{
	struct mktme_file_data *data = file->private_data;

	file->private_data = NULL;
	kfree(data);

	return 0;
}

static const struct file_operations mktme_file_ops = {
	.mmap = mktme_file_mmap,
	.release = mktme_file_release,
	.llseek = noop_llseek,
};

static int mktmefs_migrate_page(struct address_space *mapping,
				struct page *newpage, struct page *page,
				enum migrate_mode mode)
{
	/*
	 * Does not support migrate page
	 */
	return -EBUSY;
}

const struct address_space_operations mktmefs_aops = {
	.readpage	= simple_readpage,
	.migratepage	= mktmefs_migrate_page,
	.set_page_dirty	= __set_page_dirty_no_writeback,
};

static struct inode *mktmefs_get_inode(struct vfsmount *mnt,
				       struct key *key,
				       unsigned long flags,
				       loff_t size)
{
	struct inode *inode;
	struct mktmefs_inode *mkinode;

	inode = alloc_anon_inode(mnt->mnt_sb);
	if (IS_ERR(inode))
		return inode;

	mapping_set_gfp_mask(inode->i_mapping, GFP_HIGHUSER);
	mapping_set_unevictable(inode->i_mapping);

	/*
	 * Allow user space to specific the size. If size is 0, treated as largest
	 * size.
	 */
	if (size == 0)
		inode->i_size = MAX_LFS_FILESIZE;
	else
		inode->i_size = size;

	inode->i_mapping->a_ops = &mktmefs_aops;

	mkinode = to_mktmefs_inode(inode);

	/* Key usage count is increased here, so needs to decreased when free the inode */
	mkinode->key = key_get(key);

	return inode;
}

static int mktmefs_fd_setup(struct vfsmount *mnt, struct key *key,
			    int f_flags, loff_t size)
{
	struct mktme_file_data *private_data = NULL;
	struct inode *inode;
	struct file *file;
	char name[40];	/* enough to hold "intel-mktme-key-{serial}" */
	int fd, ret;

	fd = get_unused_fd_flags(f_flags);
	if (fd < 0)
		return fd;

	inode = mktmefs_get_inode(mnt, key, f_flags, size);
	if (IS_ERR(inode)) {
		ret = -ENOENT;
		goto err_put_unused_fd;
	}

	snprintf(name, sizeof(name), "intel-mktme-key-%d", key->serial);
	file = alloc_file_pseudo(inode, mnt, name, f_flags, &mktme_file_ops);
	if (IS_ERR(file)) {
		ret = PTR_ERR(file);
		goto err_put_inode;
	}

	private_data = kzalloc(sizeof(struct mktme_file_data), GFP_KERNEL);
	if (!private_data) {
		ret = -ENOMEM;
		goto err_put_file;
	}

	private_data->key = key;
	private_data->mm = current->mm;
	file->private_data = private_data;

	fd_install(fd, file);

	return fd;
err_put_file:
	fput(file);
err_put_inode:
	iput(inode);
err_put_unused_fd:
	put_unused_fd(fd);
	return ret;
}

static struct key *mktme_get_key(key_serial_t id, unsigned long lflags,
				 enum key_need_perm need_perm)
{
	key_ref_t keyref;
	struct key *key;

	/* lookup_user_key will increase key's reference */
	keyref = lookup_user_key(id, lflags, need_perm);
	if (IS_ERR(keyref))
		return NULL;

	key = key_ref_to_ptr(keyref);
	if (!key->type || strncmp(key->type->name, "mktme", 5)) {
		key_ref_put(keyref);
		return NULL;
	}

	return key;
}

static void mktme_put_key(struct key *key)
{
	key_put(key);
}

static int mktme_create_mem(struct mktme_create_mem *param)
{
	struct key *key;
	int ret;

	key = mktme_get_key(param->serial, 0, KEY_NEED_VIEW | KEY_NEED_SEARCH);
	if (!key)
		return -ENOKEY;

	ret = mktmefs_fd_setup(mktmefs_mnt, key,
			       O_RDWR | O_CLOEXEC,
			       param->size);
	if (ret < 0)
		pr_err("%s: failed to setup fd: %d\n", __func__, ret);

	mktme_put_key(key);

	return ret;
}

static long mktme_ioctl(struct file *file, unsigned int ioctl, unsigned long arg)
{
	void __user *argp = (void __user *)arg;
	int ret;

	switch(ioctl) {
	case MKTME_CREATE_MEM: {
		struct mktme_create_mem param;

		ret = -EFAULT;
		if (copy_from_user(&param, argp, sizeof(param)))
			goto out;

		ret = mktme_create_mem(&param);

		break;
	}
	default:
		ret = -EINVAL;
	}
out:
	return ret;
}

static const struct file_operations mktme_dev_fops = {
	.owner		= THIS_MODULE,
	.unlocked_ioctl = mktme_ioctl,
	.llseek		= noop_llseek,
};

static struct inode *mktmefs_alloc_inode(struct super_block *sb)
{
	struct mktmefs_inode *mkinode;
	struct inode *inode;

	mkinode = kmem_cache_alloc(mktmefs_inode_cache, GFP_KERNEL);
	if (!mkinode)
		return NULL;

	inode = &mkinode->inode;
	inode->i_rdev = 0;
	return inode;
}

static void mktmefs_free_inode(struct inode *inode)
{
	struct mktmefs_inode *mkinode = to_mktmefs_inode(inode);

	if (mkinode->key) {
		key_put(mkinode->key);
	}

	kmem_cache_free(mktmefs_inode_cache, mkinode);
}

static const struct super_operations mktmefs_sops = {
	.statfs = simple_statfs,
	.alloc_inode = mktmefs_alloc_inode,
	.free_inode = mktmefs_free_inode,
};

#define MKTME_MAGIC	0x9abcdef9
static int mktme_init_fs_context(struct fs_context *fc)
{
	struct pseudo_fs_context *ctx = init_pseudo(fc, MKTME_MAGIC);
	if (!ctx)
		return -ENOMEM;
	ctx->ops = &mktmefs_sops;
	return 0;
}

static struct file_system_type mktme_fs_type = {
	.name = "mktmefs",
	.init_fs_context = mktme_init_fs_context,
	.kill_sb = kill_anon_super,
};

static struct miscdevice mktme_dev = {
	MISC_DYNAMIC_MINOR,
	"mktme",
	&mktme_dev_fops,
};

static void init_once(void *_mkinode)
{
	struct mktmefs_inode *mkinode = _mkinode;
	struct inode *inode = &mkinode->inode;

	memset(mkinode, 0, sizeof(*mkinode));
	inode_init_once(inode);
}

static int mktme_fs_init(void)
{
	int ret;

	mktmefs_inode_cache = kmem_cache_create("mktmefs_inode_cache",
			sizeof(struct mktmefs_inode), 0,
			(SLAB_PANIC|SLAB_ACCOUNT),
			init_once);

	if (!mktmefs_inode_cache)
		return -ENOMEM;

	mktmefs_mnt = kern_mount(&mktme_fs_type);
	if(IS_ERR(mktmefs_mnt)) {
		ret = PTR_ERR(mktmefs_mnt);
		goto mnt_err;
	}

	return 0;

mnt_err:
	kmem_cache_destroy(mktmefs_inode_cache);
	return ret;
}

static void mktme_fs_exit(void)
{
	kern_unmount(mktmefs_mnt);
	kmem_cache_destroy(mktmefs_inode_cache);
}

static int __init mktme_init(void)
{
	int ret;

	/* Verify MKTME is present */
	if (mktme_nr_keyids() < 1)
		return -ENODEV;

	ret = mktme_fs_init();
	if (ret)
		return ret;

	ret = misc_register(&mktme_dev);
	if (ret) {
		pr_err("%s: failed to register misc device mktme: %d\n", __func__, ret);
		goto misc_err;
	}

	return 0;

misc_err:
	mktme_fs_exit();
	return ret;
}

static void mktme_exit(void)
{
	misc_deregister(&mktme_dev);
	mktme_fs_exit();
}

module_init(mktme_init);
module_exit(mktme_exit);
