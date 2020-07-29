/*
 *  Host Clock Virtio Driver
 *  Copyright (C) 2020 Google, Inc.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 */

/*
  XXX
 */

#include <linux/cdev.h>
#include <linux/compat.h>
#include <linux/completion.h>
#include <linux/err.h>
#include <linux/fdtable.h>
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/idr.h>
#include <linux/kfifo.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/poll.h>
#include <linux/scatterlist.h>
#include <linux/syscalls.h>
#include <linux/uaccess.h>
#include <linux/virtio.h>
#include <linux/virtio_ids.h>
#include <linux/virtio_config.h>

#define VIRTHOSTCLOCK_IOCTL_BASE 'h'
#define VIRTHOSTCLOCK_IO(nr)		_IO(VIRTHOSTCLOCK_IOCTL_BASE, nr)
#define VIRTHOSTCLOCK_IOR(nr, type)	_IOR(VIRTHOSTCLOCK_IOCTL_BASE, nr, type)
#define VIRTHOSTCLOCK_IOW(nr, type)	_IOW(VIRTHOSTCLOCK_IOCTL_BASE, nr, type)
#define VIRTHOSTCLOCK_IOWR(nr, type)	_IOWR(VIRTHOSTCLOCK_IOCTL_BASE, nr, type)

enum virtio_host_clock_ctrl_type {
	VIRTIO_HOST_CLOCK_CMD_GET = 0x100, /* virtio_host_clock_ctrl_get */
	VIRTIO_HOST_CLOCK_RESP_GET = 0x1000, /* virtio_host_clock_ctrl_get */
};

struct virthostclock_ioctl_get {
  clockid_t clockid;
  struct timespec time;
};

#define VIRTHOSTCLOCK_IOCTL_GET VIRTHOSTCLOCK_IOWR(0x00, struct virthostclock_ioctl_get)

struct virtio_host_clock_ctrl_hdr {
	__le32 type; /* one of virtio_host_clock_ctrl_type */
	__le32 flags; /* always 0 */
};

struct virtio_host_clock_ctrl_get {
	struct virtio_host_clock_ctrl_hdr hdr;
	__le32 clockid;
	__le64 tv_sec;
	__le64 tv_nsec;
};

struct virthostclock_info {
	dev_t dev_num;
	struct device *dev;
	struct class *class;
	struct cdev cdev;

	struct mutex vq_lock;
	struct virtqueue *vq;
	struct work_struct out_vq_work;

	wait_queue_head_t out_waitq;
};

static int virthostclock_resp_err(unsigned int type)
{
	switch (type) {
	case VIRTIO_HOST_CLOCK_RESP_GET:
		return 0;
	default:
		pr_warn("virthostclock: invalid resp value: %d\n", type);
		return -EPROTO;
	}
}

static int vq_queue_out(struct virthostclock_info *vi, struct scatterlist *out_sg,
			struct scatterlist *in_sg,
			struct completion *finish_completion,
			bool nonblock)
{
	struct virtqueue *vq = vi->vq;
	struct mutex *vq_lock = &vi->vq_lock;
	struct scatterlist *sgs[] = { out_sg, in_sg };
	int ret = 0;

	mutex_lock(vq_lock);
	while ((ret = virtqueue_add_sgs(vq, sgs, 1, 1, finish_completion,
					GFP_KERNEL)) == -ENOSPC) {
		mutex_unlock(vq_lock);
		if (nonblock)
			return -EAGAIN;
		if (!wait_event_timeout(vi->out_waitq, vq->num_free > 0, HZ))
			return -EBUSY;
		mutex_lock(vq_lock);
	}
	if (!ret)
		virtqueue_kick(vq);
	mutex_unlock(vq_lock);

	return ret;
}

static void vq_out_work_handler(struct work_struct *work)
{
	struct virthostclock_info *vi = container_of(work, struct virthostclock_info,
					      out_vq_work);
	struct virtqueue *vq = vi->vq;
	struct mutex *vq_lock = &vi->vq_lock;
	unsigned int len;
	struct completion *finish_completion;
	bool wake_waitq = false;

	mutex_lock(vq_lock);
	while ((finish_completion = virtqueue_get_buf(vq, &len)) != NULL) {
		wake_waitq = true;
		complete(finish_completion);
	}
	mutex_unlock(vq_lock);

	if (wake_waitq)
		wake_up_interruptible_all(&vi->out_waitq);
}

static void vq_out_cb(struct virtqueue *vq)
{
	struct virthostclock_info *vi = vq->vdev->priv;

	schedule_work(&vi->out_vq_work);
}

static int virthostclock_open(struct inode *inodep, struct file *filp)
{
	struct virthostclock_info *vi = container_of(inodep->i_cdev,
					      struct virthostclock_info, cdev);

	filp->private_data = vi;

	return 0;
}

static int do_get(struct virthostclock_info *vi,
		  struct virthostclock_ioctl_get *ioctl_get,
		  size_t ioctl_get_size, bool nonblock)
{
	struct virtio_host_clock_ctrl_get *ctrl_get;
	struct completion finish_completion;
	struct scatterlist out_sg;
	struct scatterlist in_sg;
	int ret = 0;

	if (ioctl_get->clockid != CLOCK_BOOTTIME)
		return -EINVAL;

	ctrl_get = kzalloc(sizeof(*ctrl_get), GFP_KERNEL);
	if (!ctrl_get)
		return -ENOMEM;

	ctrl_get->hdr.type = VIRTIO_HOST_CLOCK_CMD_GET;
	ctrl_get->clockid = ioctl_get->clockid;

	init_completion(&finish_completion);
	sg_init_one(&out_sg, ctrl_get, sizeof(*ctrl_get));
	sg_init_one(&in_sg, ctrl_get, sizeof(*ctrl_get));

	ret = vq_queue_out(vi, &out_sg, &in_sg, &finish_completion, nonblock);
	if (ret)
		goto free_ctrl_get;

	wait_for_completion(&finish_completion);

	ret = virthostclock_resp_err(ctrl_get->hdr.type);
	if (ret)
		goto free_ctrl_get;

	ioctl_get->time.tv_sec = ctrl_get->tv_sec;
	ioctl_get->time.tv_nsec = ctrl_get->tv_nsec;

	ret = 0;

free_ctrl_get:
	kfree(ctrl_get);
	return ret;
}

static long virthostclock_ioctl_get(struct file *filp, void __user *ptr,
				    size_t in_size)
{
	struct virthostclock_info *vi = filp->private_data;
	struct virthostclock_ioctl_get ioctl_get = {};
	size_t size = min(in_size, sizeof(ioctl_get));
	int ret;

	/* Early check for user error. */
	ret = !access_ok(ptr, size);
	if (ret)
		return -EFAULT;

	ret = copy_from_user(&ioctl_get, ptr, size);
	if (ret)
		return -EFAULT;

	ret = do_get(vi, &ioctl_get, size, filp->f_flags & O_NONBLOCK);
	if (ret)
	  return ret;

	ret = copy_to_user(ptr, &ioctl_get, size);
	if (ret)
		return -EFAULT;

	return 0;
}

static long virthostclock_ioctl_ptr(struct file *filp, unsigned int cmd,
			     void __user *ptr)
{
	switch (_IOC_NR(cmd)) {
	case _IOC_NR(VIRTHOSTCLOCK_IOCTL_GET):
		return virthostclock_ioctl_get(filp, ptr, _IOC_SIZE(cmd));
	default:
		return -ENOTTY;
	}
}

static long virthostclock_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	return virthostclock_ioctl_ptr(filp, cmd, (void __user *)arg);
}

#ifdef CONFIG_COMPAT
static long virthostclock_ioctl_compat(struct file *filp, unsigned int cmd,
				unsigned long arg)
{
	return virthostclock_ioctl_ptr(filp, cmd, compat_ptr(arg));
}
#else
#define virthostclock_ioctl_compat NULL
#endif

static int virthostclock_release(struct inode *inodep, struct file *filp)
{
	return 0;
}

static const struct file_operations virthostclock_fops = {
	.open = virthostclock_open,
	.unlocked_ioctl = virthostclock_ioctl,
	.compat_ioctl = virthostclock_ioctl_compat,
	.release = virthostclock_release,
};

static int probe_common(struct virtio_device *vdev)
{
	int ret;
	struct virthostclock_info *vi = NULL;
	vq_callback_t *vq_callbacks[] = { vq_out_cb };
	static const char * const vq_names[] = { "out" };

	vi = kzalloc(sizeof(struct virthostclock_info), GFP_KERNEL);
	if (!vi)
		return -ENOMEM;

	vdev->priv = vi;

	ret = alloc_chrdev_region(&vi->dev_num, 0, 1, "hostclock");
	if (ret) {
		ret = -ENOMEM;
		pr_warn("virthostclock: failed to allocate hostclock chrdev region: %d\n",
			ret);
		goto free_vi;
	}

	vi->class = class_create(THIS_MODULE, "hostclock");
	if (IS_ERR(vi->class)) {
		ret = PTR_ERR(vi->class);
		pr_warn("virthostclock: failed to create hostclock class: %d\n", ret);
		goto unregister_region;

	}

	vi->dev = device_create(vi->class, NULL, vi->dev_num, vi, "hostclock%d", 0);
	if (IS_ERR(vi->dev)) {
		ret = PTR_ERR(vi->dev);
		pr_warn("virthostclock: failed to create hostclock0 device: %d\n", ret);
		goto destroy_class;
	}

	cdev_init(&vi->cdev, &virthostclock_fops);
	ret = cdev_add(&vi->cdev, vi->dev_num, 1);
	if (ret) {
		pr_warn("virthostclock: failed to add virtio wayland character device to system: %d\n",
			ret);
		goto destroy_device;
	}

	mutex_init(&vi->vq_lock);

	ret = virtio_find_vqs(vdev, 1, &vi->vq, vq_callbacks, vq_names, NULL);
	if (ret) {
		pr_warn("virthostclock: failed to find virtio wayland queues: %d\n",
			ret);
		goto del_cdev;
	}

	INIT_WORK(&vi->out_vq_work, vq_out_work_handler);
	init_waitqueue_head(&vi->out_waitq);

	virtio_device_ready(vdev);
	return 0;

del_cdev:
	cdev_del(&vi->cdev);
destroy_device:
	put_device(vi->dev);
destroy_class:
	class_destroy(vi->class);
unregister_region:
	unregister_chrdev_region(vi->dev_num, 0);
free_vi:
	kfree(vi);
	return ret;
}

static void remove_common(struct virtio_device *vdev)
{
	struct virthostclock_info *vi = vdev->priv;

	cdev_del(&vi->cdev);
	put_device(vi->dev);
	class_destroy(vi->class);
	unregister_chrdev_region(vi->dev_num, 0);
	kfree(vi);
}

static int virthostclock_probe(struct virtio_device *vdev)
{
	return probe_common(vdev);
}

static void virthostclock_remove(struct virtio_device *vdev)
{
	remove_common(vdev);
}

static void virthostclock_scan(struct virtio_device *vdev)
{
}

static struct virtio_device_id id_table[] = {
	{ VIRTIO_ID_HOST_CLOCK, VIRTIO_DEV_ANY_ID },
	{ 0 },
};

static struct virtio_driver virtio_host_clock_driver = {
	.driver.name =	KBUILD_MODNAME,
	.driver.owner =	THIS_MODULE,
	.id_table =	id_table,
	.probe =	virthostclock_probe,
	.remove =	virthostclock_remove,
	.scan =		virthostclock_scan,
};

module_virtio_driver(virtio_host_clock_driver);
MODULE_DEVICE_TABLE(virtio, id_table);
MODULE_DESCRIPTION("Virtio wayland driver");
MODULE_LICENSE("GPL");
