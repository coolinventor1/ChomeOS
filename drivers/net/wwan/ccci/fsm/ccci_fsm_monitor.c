// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":ccci_fsm:%s: " fmt, __func__

#include "ccci_fsm_internal.h"

static char *fsm_monitor_name = "ccci_monitor";

static int dev_char_open(struct inode *inode, struct file *file)
{
	struct ccci_fsm_ctl *ctl;
	struct ccci_fsm_monitor *monitor_ctl;

	ctl = fsm_get_entity_by_device_number(inode->i_rdev);
	if (!ctl)
		return -EINVAL;

	monitor_ctl = &ctl->monitor_ctl;
	if (atomic_read(&monitor_ctl->usage_cnt))
		return -EBUSY;

	monitor_ctl = &ctl->monitor_ctl;
	atomic_inc(&monitor_ctl->usage_cnt);
	file->private_data = monitor_ctl;
	nonseekable_open(inode, file);
	return 0;
}

static int dev_char_close(struct inode *inode, struct file *file)
{
	struct ccci_fsm_monitor *monitor_ctl = file->private_data;
	struct sk_buff *skb;

	atomic_dec(&monitor_ctl->usage_cnt);
	while ((skb = ccci_skb_dequeue(&monitor_ctl->rx_skb_list)) != NULL)
		ccci_free_skb(skb);
	return 0;
}

static ssize_t dev_char_read(struct file *file,
			     char __user *buf, size_t count, loff_t *ppos)
{
	struct ccci_fsm_monitor *monitor_ctl = file->private_data;
	struct sk_buff *skb;
	int ret = 0, read_len = 0;

	if (skb_queue_empty(&monitor_ctl->rx_skb_list.skb_list)) {
		ret = wait_event_interruptible(monitor_ctl->rx_wq,
					       !skb_queue_empty(&monitor_ctl->rx_skb_list.skb_list
								));
		if (ret == -ERESTARTSYS) {
			ret = -EINTR;
			goto exit;
		}
	}

	skb = ccci_skb_dequeue(&monitor_ctl->rx_skb_list);
	if (skb) {
		read_len = skb->len;
		if (read_len > count || copy_to_user(buf, skb->data, read_len)) {
			pr_err("read on monitor, copy to user failed, %d/%zu\n",
			       read_len, count);
			ret = -EFAULT;
		}
		ccci_free_skb(skb);
	}

 exit:
	return ret ? ret : read_len;
}

static ssize_t dev_char_write(struct file *file,
			      const char __user *buf, size_t count, loff_t *ppos)
{
	return -EACCES;
}

static const struct file_operations char_dev_fops = {
	.owner = THIS_MODULE,
	.open = &dev_char_open,
	.read = &dev_char_read,
	.write = &dev_char_write,
	.release = &dev_char_close,
};

int fsm_monitor_send_message(enum ccci_md_msg msg, u32 resv)
{
	struct sk_buff *skb;
	struct ccci_header *ccci_h;
	struct ccci_fsm_ctl *ctl = fsm_get_entry();
	struct ccci_fsm_monitor *monitor_ctl = &ctl->monitor_ctl;

	if (!ctl)
		return -EINVAL;

	if (unlikely(in_interrupt())) {
		pr_err("sending virtual msg from IRQ context %ps\n",
		       __builtin_return_address(0));
		return -1;
	}

	skb = ccci_alloc_skb(sizeof(struct ccci_header), 1, 1);
	ccci_h = (struct ccci_header *)skb_put(skb, sizeof(struct ccci_header));
	ccci_h->data[0] = CCCI_MAGIC_NUM;
	ccci_h->data[1] = msg;
	*(((u32 *)ccci_h) + 2) = CCCI_MONITOR_CH_ID;
	ccci_h->reserved = resv;
	ccci_skb_enqueue(&monitor_ctl->rx_skb_list, skb);
	wake_up_all(&monitor_ctl->rx_wq);
	return 0;
}

void fsm_monitor_reset(struct ccci_fsm_monitor *monitor_ctl)
{
	atomic_set(&monitor_ctl->usage_cnt, 0);
}

int fsm_monitor_init(struct ccci_fsm_monitor *monitor_ctl)
{
	int err;

	fsm_monitor_reset(monitor_ctl);
	ccci_skb_queue_init(&monitor_ctl->rx_skb_list, 16, 1024, 0);
	init_waitqueue_head(&monitor_ctl->rx_wq);

	monitor_ctl->char_dev = kmalloc(sizeof(*monitor_ctl->char_dev), GFP_KERNEL);
	if (unlikely(!monitor_ctl->char_dev))
		return -ENOMEM;

	cdev_init(monitor_ctl->char_dev, &char_dev_fops);
	monitor_ctl->char_dev->owner = THIS_MODULE;

	err = alloc_chrdev_region(&monitor_ctl->dev_n, 0, 1, FSM_NAME);
	if (err) {
		pr_err("alloc_chrdev_region fail, err=%d\n", err);
		goto err_free;
	}
	err = cdev_add(monitor_ctl->char_dev, monitor_ctl->dev_n, 1);
	if (err) {
		pr_err("cdev_add fail, err=%d\n", err);
		goto err_add;
	}
	err = ccci_register_dev_node(fsm_monitor_name,
				     MAJOR(monitor_ctl->dev_n),
				     MINOR(monitor_ctl->dev_n));
	if (err) {
		pr_err("device_create fail, err=%d\n", err);
		goto err_add;
	}

	return 0;

err_add:
	cdev_del(monitor_ctl->char_dev);
err_free:
	kfree(monitor_ctl->char_dev);
	return err;
}

void fsm_monitor_uninit(struct ccci_fsm_monitor *monitor_ctl)
{
	struct sk_buff *skb;

	ccci_unregister_dev_node(MAJOR(monitor_ctl->dev_n),
				 MINOR(monitor_ctl->dev_n));

	if (monitor_ctl->char_dev) {
		cdev_del(monitor_ctl->char_dev);
		kfree(monitor_ctl->char_dev);
	}

	while ((skb = ccci_skb_dequeue(&monitor_ctl->rx_skb_list)) != NULL)
		ccci_free_skb(skb);

	unregister_chrdev_region(monitor_ctl->dev_n, 1);
}
