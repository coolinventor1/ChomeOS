/*
 *  Wayland Virtio Driver
 *  Copyright (C) 2017 Zach Reizner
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

#include <linux/anon_inodes.h>
#include <linux/cdev.h>
#include <linux/completion.h>
#include <linux/err.h>
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/idr.h>
#include <linux/kfifo.h>
#include <linux/module.h>
#include <linux/poll.h>
#include <linux/scatterlist.h>
#include <linux/mutex.h>
#include <linux/virtio.h>
#include <linux/virtio_wl.h>
#include <linux/syscalls.h>
#include <linux/uaccess.h>

/*
TODO:
ref count vfd
*/

struct virtwl_vbuffer {
	void (*finish)(struct virtwl_vbuffer *, unsigned int len);

	struct scatterlist out_sg[1];
	struct scatterlist in_sg[1];
};

struct virtwl_vfd_qentry {
	struct list_head list;
	struct virtio_wl_ctrl_hdr *hdr;
	unsigned int len; /* total byte length of ctrl_vfd_* + vfds + data */
	unsigned int vfd_offset; /* int offset into vfds */
	unsigned int data_offset; /* byte offset into data */
};

struct virtwl_vfd {
	struct kobject kobj;

	struct virtwl_info *vi;
	uint32_t id;
	uint32_t flags;
	uint64_t pfn;
	uint32_t size;

	atomic_t readable_count;
	struct mutex in_lock;
	struct list_head in_queue; /* list of virtwl_vfd_qentry */
	wait_queue_head_t in_waitq;
};

struct virtwl_info {
	dev_t dev_num;
	struct device *dev;
	struct class *class;
	struct cdev cdev;
	struct virtqueue *vqs[VIRTWL_QUEUE_COUNT];
	struct work_struct in_vq_work;
	struct work_struct out_vq_work;

	struct mutex out_lock;
	DECLARE_KFIFO(out_fifo, struct virtwl_vbuffer *, 16);
	wait_queue_head_t out_waitq;

	struct mutex vfds_lock;
	struct idr vfds;
};

static struct file_operations virtwl_vfd_fops;

static int virtlwl_resp_err(unsigned int type) {
	switch (type) {
		case VIRTIO_WL_RESP_OK:
		case VIRTIO_WL_RESP_VFD_NEW:
			return 0;
		case VIRTIO_WL_RESP_ERR:
			return -ENODEV; /* Device is no longer reliable */
		case VIRTIO_WL_RESP_OUT_OF_MEMORY:
			return -ENOMEM;
		case VIRTIO_WL_RESP_INVALID_ID:
		case VIRTIO_WL_RESP_INVALID_TYPE:
		default:
			return -EINVAL;
	}
}

static int vq_return_inbuf(struct virtqueue *vq, void *buffer)
{
	int ret;
	struct scatterlist sg[1];
	sg_init_one(sg, buffer, PAGE_SIZE);

	ret = virtqueue_add_inbuf(vq, sg, 1, buffer, GFP_KERNEL);
	if (ret) {
		printk("virtwl: failed to give inbuf to host: %d\n", ret);
		return ret;
	}

	return 0;
}

static int vq_fill(struct virtqueue *vq)
{
	void *buffer;
	int ret = 0;

	while (vq->num_free > 0) {
		buffer = kmalloc(PAGE_SIZE, GFP_KERNEL);
		if (!buffer) {
			ret = -ENOMEM;
			goto clear_queue;
		}

		ret = vq_return_inbuf(vq, buffer);
		if (ret)
			goto clear_queue;
	}

	virtqueue_kick(vq);

	return 0;

clear_queue:
	while ((buffer = virtqueue_detach_unused_buf(vq))) {
		kfree(buffer);
	}
	return ret;
}

static struct virtwl_vfd *virtwl_vfd_alloc(struct virtwl_info *vi)
{
	struct virtwl_vfd *vfd = kzalloc(sizeof(struct virtwl_vfd), GFP_KERNEL);
	if (!vfd)
		return ERR_PTR(-ENOMEM);

	vfd->vi = vi;

	atomic_set(&vfd->readable_count, 0);
	mutex_init(&vfd->in_lock);
	INIT_LIST_HEAD(&vfd->in_queue);
	init_waitqueue_head(&vfd->in_waitq);

	return vfd;
}

static void virtwl_vfd_free(struct virtwl_vfd *vfd)
{
	struct virtwl_info *vi = vfd->vi;
	struct virtqueue *vq = vi->vqs[VIRTWL_VQ_IN];
	struct virtwl_vfd_qentry *qentry, *next;
	list_for_each_entry_safe(next, qentry, &vfd->in_queue, list) {
		vq_return_inbuf(vq, qentry->hdr);
		list_del(&qentry->list);
		kfree(qentry);
	}
	mutex_lock(&vi->vfds_lock);
	idr_remove(&vi->vfds, vfd->id);
	mutex_unlock(&vi->vfds_lock);
	kfree(vfd);
}

static void vfd_qentry_free_if_empty(struct virtwl_vfd *vfd,
				     struct virtwl_vfd_qentry *qentry)
{
	struct virtwl_info *vi = vfd->vi;
	struct virtqueue *vq = vi->vqs[VIRTWL_VQ_IN];

	if (qentry->hdr->type == VIRTIO_WL_CMD_VFD_RECV) {
		struct virtio_wl_ctrl_vfd_recv *recv = (struct virtio_wl_ctrl_vfd_recv *)qentry->hdr;
		unsigned int data_len = qentry->len - sizeof(*recv) -
					recv->vfd_count * sizeof(__le32);

		if (qentry->vfd_offset < recv->vfd_count)
			return;

		if (qentry->data_offset < data_len)
			return;
	}

	vq_return_inbuf(vq, qentry->hdr);
	list_del(&qentry->list);
	kfree(qentry);
}

static ssize_t vfd_out_locked(struct virtwl_vfd *vfd, char __user *buffer, size_t len) {
	struct virtwl_vfd_qentry *qentry, *next;
	ssize_t read_count = 0;

	list_for_each_entry_safe(qentry, next, &vfd->in_queue, list) {
		struct virtio_wl_ctrl_vfd_recv *recv = (struct virtio_wl_ctrl_vfd_recv *)qentry->hdr;
		size_t recv_offset = sizeof(*recv) + recv->vfd_count *
			      sizeof(__le32) + qentry->data_offset;
		u8 *buf = (u8 *)recv + recv_offset;
		ssize_t to_read = qentry->len - recv_offset;
		if (read_count >= len)
			break;
		if (to_read <= 0)
			continue;
		if (qentry->hdr->type != VIRTIO_WL_CMD_VFD_RECV)
			continue;

		if ((to_read + read_count) > len)
			to_read = len - read_count;

		if (copy_to_user(buffer + read_count, buf, to_read)) {
			read_count = -EFAULT;
			break;
		}

		read_count += to_read;

		qentry->data_offset += to_read;
		atomic_sub(to_read, &vfd->readable_count);
		vfd_qentry_free_if_empty(vfd, qentry);
	}

	return read_count;
}

static size_t vfd_out_vfds_locked(struct virtwl_vfd *vfd, struct virtwl_vfd **vfds, size_t count) {
	struct virtwl_info *vi = vfd->vi;
	struct virtwl_vfd_qentry *qentry, *next;
	size_t i;
	size_t read_count = 0;

	list_for_each_entry_safe(qentry, next, &vfd->in_queue, list) {
		struct virtio_wl_ctrl_vfd_recv *recv = (struct virtio_wl_ctrl_vfd_recv *)qentry->hdr;
		size_t recv_offset = sizeof(*recv) + qentry->vfd_offset * sizeof(__le32);
		__le32 *vfds_le = (__le32 *)((void *)recv + recv_offset);
		size_t vfds_to_read = recv->vfd_count - qentry->vfd_offset;
		if (read_count >= count)
			break;
		if (vfds_to_read == 0)
			continue;
		if (qentry->hdr->type != VIRTIO_WL_CMD_VFD_RECV)
			continue;

		if ((vfds_to_read + read_count) > count)
			vfds_to_read = count - read_count;

		for (i = 0; i < vfds_to_read; i++) {
			uint32_t vfd_id = le32_to_cpu(vfds_le[i]);
			mutex_lock(&vi->vfds_lock);
			vfds[read_count] = idr_find(&vi->vfds, vfd_id);
			mutex_unlock(&vi->vfds_lock);
			if (vfds[read_count]) {
				read_count++;
			} else {
				printk("virtwl: received a vfd with unrecognized id: %u\n", vfd_id);
			}
			qentry->vfd_offset++;
		}

		vfd_qentry_free_if_empty(vfd, qentry);
	}

	return read_count;
}

struct virtwl_vfd_close_vbuffer {
	struct virtwl_vbuffer vbuffer;
	struct virtio_wl_ctrl_vfd close;
};

static void vbuffer_finish_vfd_close(struct virtwl_vbuffer *vbuffer, unsigned int len)
{
	struct virtwl_vfd_close_vbuffer *vfd_close_vbuffer = container_of(vbuffer, struct virtwl_vfd_close_vbuffer, vbuffer);
	unsigned int resp_type = vfd_close_vbuffer->close.hdr.type;
	if (resp_type != VIRTIO_WL_RESP_OK)
		printk("virtwl: device reported vfd close failure: %u\n", resp_type);

	kfree(vfd_close_vbuffer);
}

static int do_vfd_close(struct virtwl_vfd *vfd)
{
	struct virtwl_vfd_close_vbuffer *vfd_close_vbuffer;
	struct virtwl_info *vi = vfd->vi;
	struct virtwl_vbuffer *vbuffer;
	int ret = 0;

	vfd_close_vbuffer = kzalloc(sizeof(struct virtwl_vfd_close_vbuffer), GFP_KERNEL);
	if (!vfd_close_vbuffer)
		return -ENOMEM;

	vbuffer = &vfd_close_vbuffer->vbuffer;

	vfd_close_vbuffer->close.hdr.type = VIRTIO_WL_CMD_VFD_CLOSE;
	vfd_close_vbuffer->close.vfd_id = vfd->id;
	vfd_close_vbuffer->vbuffer.finish = vbuffer_finish_vfd_close;

	sg_init_one(vbuffer->out_sg, &vfd_close_vbuffer->close.hdr, sizeof(struct virtio_wl_ctrl_vfd));
	sg_init_one(vbuffer->in_sg, &vfd_close_vbuffer->close.hdr, sizeof(struct virtio_wl_ctrl_hdr));

	mutex_lock(&vi->out_lock);
	while (kfifo_is_full(&vi->out_fifo)) {
		mutex_unlock(&vi->out_lock);
		if (wait_event_timeout(vi->out_waitq, !kfifo_is_full(&vi->out_fifo), HZ)) {
			printk("virtwl: giving up close after timeout\n");
			ret = -ERESTARTSYS;
			goto free_vfd;
		}

		mutex_lock(&vi->out_lock);
	}

	/* After the following line, we can not undo this command. */
	kfifo_in(&vi->out_fifo, &vbuffer, 1);
	mutex_unlock(&vi->out_lock);

	/*
	 * We need to know that out_vq_work isn't running so that we can
	 * schedule work with it.
	 */
	flush_work(&vi->out_vq_work);
	schedule_work(&vi->out_vq_work);

free_vfd:
	virtwl_vfd_free(vfd);
	/* vfd_close_vbuffer is freed by vbuffer_finish_vfd_close */
	return ret;
}


static ssize_t virtwl_vfd_read(struct file *filp, char __user *buffer, size_t len, loff_t *offset)
{
	struct virtwl_vfd *vfd = filp->private_data;
	ssize_t read_count = 0;

	mutex_lock(&vfd->in_lock);

	while (read_count == 0) {
		while (!atomic_read(&vfd->readable_count)) {
			mutex_unlock(&vfd->in_lock);
			if (filp->f_flags & O_NONBLOCK ) {
				return -EAGAIN;
			}

			if (wait_event_interruptible(vfd->in_waitq, atomic_read(&vfd->readable_count))) {
				return -ERESTARTSYS;
			}

			mutex_lock(&vfd->in_lock);
		}

		read_count = vfd_out_locked(vfd, buffer, len);
	}

	mutex_unlock(&vfd->in_lock);
	return read_count;
}

static ssize_t virtwl_vfd_recv(struct file *filp, char __user *buffer, size_t len,
							   struct virtwl_vfd **vfds, size_t *vfd_count)
{
	struct virtwl_vfd *vfd = filp->private_data;
	ssize_t read_count = 0;
	size_t vfd_read_count = 0;

	if (!vfds || !vfd_count || *vfd_count == 0)
		return virtwl_vfd_read(filp, buffer, len, NULL);

	mutex_lock(&vfd->in_lock);

	while (read_count == 0 && vfd_read_count == 0) {
		while (list_empty(&vfd->in_queue)) {
			mutex_unlock(&vfd->in_lock);
			if (filp->f_flags & O_NONBLOCK ) {
				return -EAGAIN;
			}

			if (wait_event_interruptible(vfd->in_waitq, !list_empty(&vfd->in_queue))) {
				return -ERESTARTSYS;
			}

			mutex_lock(&vfd->in_lock);
		}

		read_count = vfd_out_locked(vfd, buffer, len);
		if (read_count < 0)
			return read_count;
		vfd_read_count = vfd_out_vfds_locked(vfd, vfds, *vfd_count);
	}

	*vfd_count = vfd_read_count;

	mutex_unlock(&vfd->in_lock);
	return read_count;
}

static ssize_t virtwl_vfd_write(struct file *filp, const char __user *buffer, size_t len, loff_t *offset)
{
	printk("virtwl: vfd write not implemented\n");
	return -ENOSYS;
}

static int virtwl_vfd_mmap(struct file *filp, struct vm_area_struct *vma)
{
	struct virtwl_vfd *vfd = filp->private_data;
	unsigned long vm_size = vma->vm_end - vma->vm_start;
	int ret;

	if (!(vfd->flags & VIRTIO_WL_VFD_MAP))
		return -EACCES;

	if ((vma->vm_flags & VM_WRITE) && !(vfd->flags & VIRTIO_WL_VFD_WRITE))
		return -EACCES;

	if (vm_size + (vma->vm_pgoff << PAGE_SHIFT) > PAGE_ALIGN(vfd->size))
		return -EINVAL;

	ret = io_remap_pfn_range(vma, vma->vm_start, vfd->pfn, vm_size, vma->vm_page_prot);
	if (ret)
		return ret;

	vma->vm_flags |= VM_PFNMAP | VM_IO | VM_DONTEXPAND | VM_DONTDUMP;

	return 0;
}

static unsigned int virtwl_vfd_poll(struct file *filp, struct poll_table_struct *wait)
{
	struct virtwl_vfd *vfd = filp->private_data;
	struct virtwl_info *vi = vfd->vi;
	unsigned int mask = 0;

	poll_wait(filp, &vi->out_waitq, wait);
	poll_wait(filp, &vfd->in_waitq, wait);

	mutex_lock(&vi->out_lock);
	if (!kfifo_is_full(&vi->out_fifo))
		mask |= POLLOUT | POLLWRNORM;
	mutex_unlock(&vi->out_lock);

	mutex_lock(&vfd->in_lock);
	if (!list_empty(&vfd->in_queue))
		mask |= POLLIN | POLLRDNORM;
	mutex_unlock(&vfd->in_lock);

	return mask;
}

static int virtwl_vfd_release(struct inode *inodep, struct file *filp)
{
	struct virtwl_vfd *vfd = filp->private_data;
	uint32_t vfd_id = vfd->id;
	int ret = do_vfd_close(vfd);
	if (ret)
		printk("virtwl: failed to release vfd id %u: %d\n", vfd_id, ret);
	return 0;
}


static void vq_in_cb(struct virtqueue *vq)
{
	struct virtwl_info *vi = vq->vdev->priv;
	schedule_work(&vi->in_vq_work);
}

static void vq_out_cb(struct virtqueue *vq)
{
	struct virtwl_info *vi = vq->vdev->priv;
	schedule_work(&vi->out_vq_work);
}

static bool vq_handle_new(struct virtwl_info *vi, struct virtio_wl_ctrl_vfd_new *new, unsigned int len)
{
	struct virtwl_vfd *vfd;
	u32 id = new->vfd_id;
	int ret;

	if (id == 0)
		return true; /* return the inbuf to vq */

	if (!(id & 0x40000000) || (id & 0x80000000)) {
		printk("virtwl: received a vfd with invalid id: %u\n", id);
		return true; /* return the inbuf to vq */
	}

	mutex_lock(&vi->vfds_lock);
	if (idr_find(&vi->vfds, id)) {
		printk("virtwl: received a vfd with id that is already in use: %u\n", id);
		return true; /* return the inbuf to vq */
	}
	mutex_unlock(&vi->vfds_lock);

	vfd = virtwl_vfd_alloc(vi);
	if (!vfd)
		return true; /* return the inbuf to vq */

	vfd->id = id;
	vfd->size = new->size;
	vfd->pfn = new->pfn;
	vfd->flags = new->flags;

	mutex_lock(&vi->vfds_lock);
	ret = idr_alloc(&vi->vfds, vfd, id, id + 1, GFP_KERNEL);
	mutex_unlock(&vi->vfds_lock);

	if (ret <= 0) {
		kfree(vfd);
		printk("virtwl: failed to place received vfd: %d\n", ret);
		return true; /* return the inbuf to vq */
	}

	return true; /* return the inbuf to vq */
}

static bool vq_handle_recv(struct virtwl_info *vi, struct virtio_wl_ctrl_vfd_recv *recv, unsigned int len)
{
	struct virtwl_vfd *vfd;
	struct virtwl_vfd_qentry *qentry;
	size_t recv_offset = sizeof(*recv) + recv->vfd_count * sizeof(__le32);
	size_t recv_readable = len - recv_offset;

	mutex_lock(&vi->vfds_lock);
	vfd = idr_find(&vi->vfds, recv->vfd_id);
	mutex_unlock(&vi->vfds_lock);

	if (!vfd) {
		printk("virtwl: recv for unknown vfd_id %u\n", recv->vfd_id);
		return true; /* return the inbuf to vq */
	}

	qentry = kzalloc(sizeof(*qentry), GFP_KERNEL);
	if (!qentry) {
		printk("virtwl: failed to allocate qentry for vfd\n");
		return true; /* return the inbuf to vq */
	}

	qentry->hdr = &recv->hdr;
	qentry->len = len;

	mutex_lock(&vfd->in_lock);
	list_add_tail(&qentry->list, &vfd->in_queue);
	mutex_unlock(&vfd->in_lock);
	atomic_add((int)recv_readable, &vfd->readable_count);
	wake_up_interruptible(&vfd->in_waitq);

	return false; /* no return the inbuf to vq */
}

static bool vq_dispatch_hdr(struct virtwl_info *vi, unsigned int len, struct virtio_wl_ctrl_hdr *hdr)
{
	struct virtqueue *vq = vi->vqs[VIRTWL_VQ_IN];
	bool return_vq = true;
	int ret;

	switch (hdr->type) {
	case VIRTIO_WL_CMD_VFD_NEW:
		return_vq = vq_handle_new(vi, (struct virtio_wl_ctrl_vfd_new *)hdr, len);
		break;
	case VIRTIO_WL_CMD_VFD_RECV:
		return_vq = vq_handle_recv(vi, (struct virtio_wl_ctrl_vfd_recv *)hdr, len);
		break;
	default:
		printk("virtwl: unhandled ctrl command: %u\n", hdr->type);
		break;
	}

	if (!return_vq)
		return false; /* no kick the vq */

	ret = vq_return_inbuf(vq, hdr);
	if (ret) {
		printk("virtwl: failed to return inbuf to host: %d\n", ret);
		kfree(hdr);
	}

	return true; /* kick the vq */
}

static void vq_in_work_handler(struct work_struct *work)
{
	struct virtwl_info *vi = container_of(work, struct virtwl_info, in_vq_work);
	struct virtqueue *vq = vi->vqs[VIRTWL_VQ_IN];
	void *buffer;
	unsigned int len;
	bool kick_vq = false;

	while ((buffer = virtqueue_get_buf(vq, &len)) != NULL) {
		struct virtio_wl_ctrl_hdr *hdr = buffer;
		kick_vq |= vq_dispatch_hdr(vi, len, hdr);
	}

	if (kick_vq)
		virtqueue_kick(vq);
}

static void vq_out_work_handler(struct work_struct *work)
{
	struct virtwl_info *vi = container_of(work, struct virtwl_info, out_vq_work);
	struct virtqueue *vq = vi->vqs[VIRTWL_VQ_OUT];
	unsigned int len;
	struct virtwl_vbuffer *vbuffer;
	bool added_sgs = false;
	int ret;

	while ((vbuffer = virtqueue_get_buf(vq, &len)) != NULL) {
		vbuffer->finish(vbuffer, len);
	}

	mutex_lock(&vi->out_lock);
	while (kfifo_out(&vi->out_fifo, &vbuffer, 1)) {
		struct scatterlist *out_in_sgs[] = { vbuffer->out_sg, vbuffer->in_sg };
		mutex_unlock(&vi->out_lock);
		ret = virtqueue_add_sgs(vq, out_in_sgs, 1, 1, vbuffer, GFP_KERNEL);
		added_sgs = true;
		if (ret) {
			printk("virtwl: error adding out sg: %d\n", ret);
			break;
		}
		mutex_lock(&vi->out_lock);
	}
	mutex_unlock(&vi->out_lock);

	if (added_sgs) {
		wake_up_interruptible(&vi->out_waitq);
		virtqueue_kick(vq);
	}
}

static int virtwl_open(struct inode *inodep, struct file *filp)
{
	struct virtwl_info *vi = container_of(inodep->i_cdev, struct virtwl_info, cdev);

	filp->private_data = vi;

	return 0;
}

struct virtwl_send_vbuffer {
	struct virtwl_vbuffer vbuffer;
	struct completion finish_completion;
	struct virtio_wl_ctrl_vfd_send send;
};

static void vbuffer_finish_send(struct virtwl_vbuffer *vbuffer, unsigned int len)
{
	struct virtwl_send_vbuffer *send_vbuffer = container_of(vbuffer, struct virtwl_send_vbuffer, vbuffer);
	complete(&send_vbuffer->finish_completion);
}

static int do_send(struct virtwl_vfd *vfd, const char __user *buffer, size_t len, int *vfd_fds, bool nonblock)
{
	struct virtwl_info *vi = vfd->vi;
	struct fd vfd_files[VIRTWL_SEND_MAX_ALLOCS] = { { 0 } };
	struct virtwl_vfd *vfds[VIRTWL_SEND_MAX_ALLOCS] = { 0 };
	size_t vfd_count = 0;
	size_t post_send_size;
	struct virtwl_send_vbuffer *send_vbuffer;
	struct virtwl_vbuffer *vbuffer;
	__le32 *vfd_ids;
	u8 *out_buffer;
	unsigned long remaining;
	int ret;
	int i;

	if (vfd_fds) {
		for (i = 0; i < VIRTWL_SEND_MAX_ALLOCS; i++) {
			struct fd vfd_file;
			int fd = vfd_fds[i];
			if (fd < 0)
				break;

			vfd_file = fdget(vfd_fds[i]);
			if (!vfd_file.file) {
				ret = -EBADFD;
				goto put_files;
			}
			vfd_files[i] = vfd_file;

			if (vfd_file.file->f_op != &virtwl_vfd_fops) {
				ret = -EINVAL;
				goto put_files;
			}

			vfds[i] = vfd_file.file->private_data;
			if (!vfds[i] || !vfds[i]->id) {
				ret = -EINVAL;
				goto put_files;
			}

			vfd_count++;
		}
	}

	post_send_size = vfd_count * sizeof(__le32) + len;
	send_vbuffer = kzalloc(sizeof(struct virtwl_send_vbuffer) + post_send_size, GFP_KERNEL);
	if (!send_vbuffer) {
		ret = -ENOMEM;
		goto put_files;
	}

	vbuffer = &send_vbuffer->vbuffer;
	vfd_ids = (__le32 *)((u8*)&send_vbuffer->send + sizeof(struct virtio_wl_ctrl_vfd_send));
	out_buffer = ((u8*)&send_vbuffer->send + sizeof(struct virtio_wl_ctrl_vfd_send) + vfd_count * sizeof(__le32));
	init_completion(&send_vbuffer->finish_completion);

	send_vbuffer->send.hdr.type = VIRTIO_WL_CMD_VFD_SEND;
	send_vbuffer->send.vfd_id = vfd->id;
	send_vbuffer->send.vfd_count = vfd_count;
	for (i = 0; i < vfd_count; i++) {
		struct virtwl_vfd *vfd = vfds[i];
		if (!vfd)
			break;

		vfd_ids[i] = cpu_to_le32(vfd->id);
	}

	remaining = copy_from_user(out_buffer, buffer, len);
	if (remaining) {
		kfree(send_vbuffer);
		goto put_files;
	}

	sg_init_one(vbuffer->out_sg, &send_vbuffer->send, sizeof(struct virtio_wl_ctrl_vfd_send) + post_send_size);
	sg_init_one(vbuffer->in_sg, &send_vbuffer->send, sizeof(struct virtio_wl_ctrl_hdr));
	vbuffer->finish = vbuffer_finish_send;

	mutex_lock(&vi->out_lock);
	while (kfifo_is_full(&vi->out_fifo)) {
		mutex_unlock(&vi->out_lock);
		if (nonblock) {
			ret = -EAGAIN;
			goto free_vbuffer;
		}
		if (wait_event_interruptible(vi->out_waitq, !kfifo_is_full(&vi->out_fifo))) {
			ret = -ERESTARTSYS;
			goto free_vbuffer;
		}

		mutex_lock(&vi->out_lock);
	}

	kfifo_in(&vi->out_fifo, &vbuffer, 1);
	mutex_unlock(&vi->out_lock);

	/*
	 * We need to know that out_vq_work isn't running so that we can
	 * schedule work with it.
	 */
	flush_work(&vi->out_vq_work);
	schedule_work(&vi->out_vq_work);

	ret = wait_for_completion_killable(&send_vbuffer->finish_completion);
	if (ret)
		goto free_vbuffer;

	ret = virtlwl_resp_err(send_vbuffer->send.hdr.type);

free_vbuffer:
	kfree(send_vbuffer);
put_files:
	for (i = 0; i < VIRTWL_SEND_MAX_ALLOCS; i++) {
		if (!vfd_files[i].file)
			continue;
		fdput(vfd_files[i]);
	}
	return ret;
}

struct virtwl_new_vbuffer {
	struct virtwl_vbuffer vbuffer;
	struct completion finish_completion;
	struct virtio_wl_ctrl_vfd_new new;
	struct virtio_wl_ctrl_vfd_new resp;
};

static void vbuffer_finish_new(struct virtwl_vbuffer *vbuffer, unsigned int len)
{
	struct virtwl_new_vbuffer *new_vbuffer = container_of(vbuffer, struct virtwl_new_vbuffer, vbuffer);
	complete(&new_vbuffer->finish_completion);
}

static struct virtwl_vfd *do_new(struct virtwl_info *vi, uint32_t type, uint32_t size, bool nonblock)
{
	struct virtwl_new_vbuffer *new_vbuffer;
	struct virtwl_vbuffer *vbuffer;
	struct virtwl_vfd *vfd;
	int ret = 0;

	if (type != VIRTWL_IOCTL_NEW_CTX && type != VIRTWL_IOCTL_NEW_ALLOC)
		return ERR_PTR(-EINVAL);

	new_vbuffer = kzalloc(sizeof(struct virtwl_new_vbuffer), GFP_KERNEL);
	if (!new_vbuffer)
		return ERR_PTR(-ENOMEM);

	vfd = virtwl_vfd_alloc(vi);
	if (!vfd) {
		ret = -ENOMEM;
		goto free_vbuffer;
	}

	mutex_lock(&vi->vfds_lock);
	ret = idr_alloc(&vi->vfds, vfd, 1, VIRTWL_MAX_ALLOC, GFP_KERNEL);
	mutex_unlock(&vi->vfds_lock);
	if (ret <= 0)
		goto free_vfd;

	vfd->id = ret;
	ret = 0;

	vbuffer = &new_vbuffer->vbuffer;

	init_completion(&new_vbuffer->finish_completion);

	new_vbuffer->new.vfd_id = vfd->id;
	switch (type) {
	case VIRTWL_IOCTL_NEW_CTX:
		new_vbuffer->new.hdr.type = VIRTIO_WL_CMD_VFD_NEW_CTX;
		new_vbuffer->new.flags = VIRTIO_WL_VFD_CONTROL;
		new_vbuffer->new.size = 0;
		break;
	case VIRTWL_IOCTL_NEW_ALLOC:
		new_vbuffer->new.hdr.type = VIRTIO_WL_CMD_VFD_NEW;
		new_vbuffer->new.flags = VIRTIO_WL_VFD_WRITE | VIRTIO_WL_VFD_MAP;
		new_vbuffer->new.size = size;
		break;
	default:
		ret = -EINVAL;
		goto free_vfd;
	}
	vbuffer->finish = vbuffer_finish_new;

	sg_init_one(vbuffer->out_sg, &new_vbuffer->new, sizeof(struct virtio_wl_ctrl_vfd_new));
	sg_init_one(vbuffer->in_sg, &new_vbuffer->resp, sizeof(struct virtio_wl_ctrl_vfd_new));

	mutex_lock(&vi->out_lock);
	while (kfifo_is_full(&vi->out_fifo)) {
		mutex_unlock(&vi->out_lock);
		if (nonblock) {
			ret = -EAGAIN;
			goto free_vfd;
		}
		if (wait_event_interruptible(vi->out_waitq, !kfifo_is_full(&vi->out_fifo))) {
			ret = -ERESTARTSYS;
			goto free_vfd;
		}

		mutex_lock(&vi->out_lock);
	}

	/* After the following line, we can not undo this command. */
	kfifo_in(&vi->out_fifo, &vbuffer, 1);
	mutex_unlock(&vi->out_lock);

	/*
	 * We need to know that out_vq_work isn't running so that we can
	 * schedule work with it.
	 */
	flush_work(&vi->out_vq_work);
	schedule_work(&vi->out_vq_work);

	ret = wait_for_completion_killable(&new_vbuffer->finish_completion);
	if (ret)
		goto free_vfd;

	ret = virtlwl_resp_err(new_vbuffer->resp.hdr.type);

	if (ret)
		goto free_vfd;


	vfd->size = new_vbuffer->resp.size;
	vfd->pfn = new_vbuffer->resp.pfn;
	vfd->flags = new_vbuffer->resp.flags;

	kfree(new_vbuffer);
	return vfd;

free_vfd:
	virtwl_vfd_free(vfd);
free_vbuffer:
	kfree(new_vbuffer);
	return ERR_PTR(ret);
}

static long virtwl_ioctl_send(struct file *filp, unsigned long arg)
{
	struct virtwl_vfd *vfd = filp->private_data;
	struct virtwl_ioctl_send ioctl_send;
	void __user *user_data = (void __user *)arg + sizeof(struct virtwl_ioctl_send);
	int ret;


	ret = copy_from_user(&ioctl_send, (void __user *)arg, sizeof(struct virtwl_ioctl_send));
	if (ret)
		return -EFAULT;

	ret = !access_ok(VERIFY_READ, user_data, ioctl_send.len);
	if (ret)
		return -EFAULT;

	return do_send(vfd, user_data, ioctl_send.len, ioctl_send.fds, filp->f_flags & O_NONBLOCK);
}

static long virtwl_ioctl_recv(struct file *filp, unsigned long arg)
{
	struct virtwl_ioctl_recv ioctl_recv;
	void __user *user_data = (void __user *)arg + sizeof(struct virtwl_ioctl_recv);
	int __user *user_fds = (int __user *)arg;
	size_t vfd_count = VIRTWL_SEND_MAX_ALLOCS;
	struct virtwl_vfd *vfds[VIRTWL_SEND_MAX_ALLOCS] = { 0 };
	int fds[VIRTWL_SEND_MAX_ALLOCS];
	size_t i;
	int ret = 0;


	for (i = 0; i < VIRTWL_SEND_MAX_ALLOCS; i++) {
		fds[i] = -1;
	}

	ret = copy_from_user(&ioctl_recv, (void __user *)arg, sizeof(struct virtwl_ioctl_recv));
	if (ret)
		return -EFAULT;

	ret = !access_ok(VERIFY_WRITE, user_data, ioctl_recv.len);
	if (ret)
		return -EFAULT;

	ret = virtwl_vfd_recv(filp, user_data, ioctl_recv.len, vfds, &vfd_count);
	if (ret < 0)
		return ret;

	ret = copy_to_user(&((struct virtwl_ioctl_recv __user *)arg)->len, &ret, sizeof(ioctl_recv.len));
	if (ret) {
		ret = -EFAULT;
		goto free_vfds;
	}

	for (i = 0; i < vfd_count; i++) {
		ret = anon_inode_getfd("[virtwl_vfd]", &virtwl_vfd_fops, vfds[i], O_CLOEXEC | O_RDWR);
		if (ret < 0) {
			do_vfd_close(vfds[i]);
			goto free_vfds;
		}
		vfds[i] = NULL;
		fds[i] = ret;
	}

	ret = copy_to_user(user_fds, fds, sizeof(int) * VIRTWL_SEND_MAX_ALLOCS);
	if (ret) {
		ret = -EFAULT;
		goto free_vfds;
	}

	return 0;

free_vfds:
	for (i = 0; i < vfd_count; i++) {
		if (vfds[i])
			do_vfd_close(vfds[i]);
		if (fds[i] >= 0)
			sys_close(fds[i]);
	}
	return ret;
}

static long virtwl_vfd_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	switch (cmd) {
	case VIRTWL_IOCTL_SEND:
		return virtwl_ioctl_send(filp, arg);
	case VIRTWL_IOCTL_RECV:  {
		long ret = virtwl_ioctl_recv(filp, arg);
		return ret;
	}
	default:
		return -ENOTTY;
	}
}

static long virtwl_ioctl_new(struct file *filp, unsigned long arg)
{
	struct virtwl_info *vi = filp->private_data;
	struct virtwl_vfd *vfd;
	struct virtwl_ioctl_new ioctl_new;
	int ret;

	ret = copy_from_user(&ioctl_new, (void __user *)arg, sizeof(struct virtwl_ioctl_new));
	if (ret)
		return -EFAULT;

	ioctl_new.size = PAGE_ALIGN(ioctl_new.size);

	vfd = do_new(vi, ioctl_new.type, ioctl_new.size, filp->f_flags & O_NONBLOCK);
	if (IS_ERR(vfd))
		return PTR_ERR(vfd);

	ret = anon_inode_getfd("[virtwl_vfd]", &virtwl_vfd_fops, vfd, O_CLOEXEC | O_RDWR);
	if (ret < 0) {
		do_vfd_close(vfd);
		return ret;
	}

	ioctl_new.fd = ret;
	ret = copy_to_user((void __user *)arg, &ioctl_new, sizeof(struct virtwl_ioctl_new));
	if (ret) {
		/* The release operation will handle freeing this alloc */
		sys_close(ioctl_new.fd);
		return -EFAULT;
	}

	return 0;
}

static long virtwl_ioctl2(struct file *filp, unsigned int cmd, unsigned long arg)
{
	int err = 0;

	if (_IOC_TYPE(cmd) != VIRTWL_IOCTL_BASE)
		return -ENOTTY;
	if (_IOC_NR(cmd) > VIRTWL_IOCTL_MAXNR)
		return -ENOTTY;

	if (_IOC_DIR(cmd) & _IOC_READ)
		err = !access_ok(VERIFY_WRITE, (void __user *)arg, _IOC_SIZE(cmd));
	else if (_IOC_DIR(cmd) & _IOC_WRITE)
		err = !access_ok(VERIFY_READ, (void __user *)arg, _IOC_SIZE(cmd));
	if (err)
		return -EFAULT;

	if (filp->f_op == &virtwl_vfd_fops)
		return virtwl_vfd_ioctl(filp, cmd, arg);

	switch (cmd) {
	case VIRTWL_IOCTL_NEW:
		return virtwl_ioctl_new(filp, arg);
	default:
		return -ENOTTY;
	}
}

static long virtwl_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	/* for now, only one ioctl at a time */
	static DEFINE_MUTEX(stupid_mutex);
	long ret;
	mutex_lock(&stupid_mutex);
	ret = virtwl_ioctl2(filp, cmd, arg);
	mutex_unlock(&stupid_mutex);
	return ret;
}

static int virtwl_release(struct inode *inodep, struct file *filp)
{
	return 0;
}

static struct file_operations virtwl_fops =
{
	.open = virtwl_open,
	.unlocked_ioctl = virtwl_ioctl,
	.release = virtwl_release,
};

static struct file_operations virtwl_vfd_fops = {
	.read = virtwl_vfd_read,
	.write = virtwl_vfd_write,
	.mmap = virtwl_vfd_mmap,
	.poll = virtwl_vfd_poll,
	.unlocked_ioctl = virtwl_ioctl,
	.release = virtwl_vfd_release,
};

static int probe_common(struct virtio_device *vdev)
{
	int ret;
	struct virtwl_info *vi = NULL;
	vq_callback_t *vq_callbacks[] = { vq_in_cb, vq_out_cb };
	const char *vq_names[] = { "in", "out" };

	vi = kzalloc(sizeof(struct virtwl_info), GFP_KERNEL);
	if (!vi) {
		printk("virtwl: failed to alloc virtwl_info struct\n");
		return -ENOMEM;
	}

	vdev->priv = vi;

	mutex_init(&vi->vfds_lock);
	idr_init(&vi->vfds);

	mutex_init(&vi->out_lock);
	INIT_KFIFO(vi->out_fifo);
	init_waitqueue_head(&vi->out_waitq);

	ret = alloc_chrdev_region(&vi->dev_num, 0, 1, "wl");
	if (ret) {
		ret = -ENOMEM;
		printk("virtwl: failed to allocate wl chrdev region: %d\n", ret);
		goto free_vi;
	}

	vi->class = class_create(THIS_MODULE, "wl");
	if (IS_ERR(vi->class)) {
		ret = PTR_ERR(vi->class);
		printk("virtwl: failed to create wl class: %d\n", ret);
		goto unregister_region;

	}

	vi->dev = device_create(vi->class, NULL, vi->dev_num, vi, "wl%d", 0);
	if (IS_ERR(vi->dev)) {
		ret = PTR_ERR(vi->dev);
		printk("virtwl: failed to create wl0 device: %d\n", ret);
		goto destroy_class;
	}

	cdev_init(&vi->cdev, &virtwl_fops);
	ret = cdev_add(&vi->cdev, vi->dev_num, 1);
	if (ret) {
		printk("virtwl: failed to add virtio wayland character device to system: %d\n", ret);
		goto destroy_device;
	}


	ret = vdev->config->find_vqs(vdev, VIRTWL_QUEUE_COUNT, vi->vqs,
					      vq_callbacks,
					      vq_names);
	if (ret) {
		printk("virtwl: failed to find virtio wayland queues: %d\n", ret);
		goto del_cdev;
	}

	INIT_WORK(&vi->in_vq_work, vq_in_work_handler);
	INIT_WORK(&vi->out_vq_work, vq_out_work_handler);

	virtio_device_ready(vdev);
	vq_fill(vi->vqs[VIRTWL_VQ_IN]);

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
	struct virtwl_info *vi = vdev->priv;

	cdev_del(&vi->cdev);
	put_device(vi->dev);
	class_destroy(vi->class);
	unregister_chrdev_region(vi->dev_num, 0);
	kfree(vi);
}

static int virtwl_probe(struct virtio_device *vdev)
{
	return probe_common(vdev);
}

static void virtwl_remove(struct virtio_device *vdev)
{
	remove_common(vdev);
}

static void virtwl_scan(struct virtio_device *vdev)
{
}


static struct virtio_device_id id_table[] = {
	{ VIRTIO_ID_WL, VIRTIO_DEV_ANY_ID },
	{ 0 },
};

static struct virtio_driver virtio_wl_driver = {
	.driver.name =	KBUILD_MODNAME,
	.driver.owner =	THIS_MODULE,
	.id_table =	id_table,
	.probe =	virtwl_probe,
	.remove =	virtwl_remove,
	.scan =		virtwl_scan,
};

module_virtio_driver(virtio_wl_driver);
MODULE_DEVICE_TABLE(virtio, id_table);
MODULE_DESCRIPTION("Virtio wayland driver");
MODULE_LICENSE("GPL");
