// SPDX-License-Identifier: GPL-2.0
/*
 * Experimental driver for user space interrupt handler.
 *
 * Copyright 2020 Google LLC
 *
 */

#include <linux/acpi.h>
#include <linux/cdev.h>
#include <linux/compat.h>
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/irq.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/sched.h>
#include <linux/vfio.h>
#include <linux/eventfd.h>
#include <linux/delay.h>
#include <uapi/linux/platirqforward.h>
#include <linux/plat_irqfd.h>

#define VERSION	"0.1"
#define AUTHOR	"Micah Morton <mortonm@chromium.org>"
#define DESC	"Platform IRQ Forwarding"

MODULE_VERSION(VERSION);
MODULE_LICENSE("GPL v2");
MODULE_AUTHOR(AUTHOR);
MODULE_DESCRIPTION(DESC);
MODULE_ALIAS("devname:plat-irq-forward");

static DEFINE_MUTEX(plat_fwd_irq_mutex);
static LIST_HEAD(plat_fwd_irq_list);

static int plat_irq_forward_unmask_handler_level(int irq, void *data)
{
	unsigned long flags;
	struct plat_irq_forward *l = (struct plat_irq_forward *)data;

	spin_lock_irqsave(&(l->spinlock), flags);
	if (l->is_masked) {
		enable_irq(l->irq_num);
		l->is_masked = false;
	}
	spin_unlock_irqrestore(&(l->spinlock), flags);
	return 0;
}


static irqreturn_t plat_irq_forward_handler_level(int irq, void *data)
{
	unsigned long flags;
	int ret = IRQ_NONE;
	struct plat_irq_forward *l = (struct plat_irq_forward *)data;
	spin_lock_irqsave(&(l->spinlock), flags);

	disable_irq_nosync(irq);
	l->is_masked = true;
	ret = IRQ_HANDLED;

	spin_unlock_irqrestore(&(l->spinlock), flags);

	if (ret == IRQ_HANDLED)
		eventfd_signal(l->trigger, 1);

	return ret;
}

static irqreturn_t plat_irq_forward_handler_edge(int irq, void *data)
{
	struct plat_irq_forward *e = (struct plat_irq_forward *)data;
	eventfd_signal(e->trigger, 1);

	return IRQ_HANDLED;
}

static int plat_irq_forward_request(struct plat_irq_forward *irq,
				    irq_handler_t handler)
{
	int ret;

	ret = request_irq(irq->irq_num, handler, IRQF_SHARED, irq->name, irq);
	if (ret == -EINVAL) {
		ret = acpi_register_gsi(NULL, irq->irq_num,
					ACPI_LEVEL_SENSITIVE, ACPI_ACTIVE_LOW);
		if (ret < 0)
			goto out;

		ret = request_irq(irq->irq_num, handler, IRQF_SHARED, irq->name,
				  irq);
	}

out:
	return ret;
}

static struct plat_irq_forward *plat_irq_forward_find(
						uint32_t irq_number_host)
{
	struct plat_irq_forward *cur, *irq = NULL;

	list_for_each_entry(cur, &plat_fwd_irq_list, list) {
		if (cur->irq_num == irq_number_host) {
			irq = cur;
			break;
		}
	}

	return irq;
}

static void plat_irq_forward_del(uint32_t irq_number_host)
{
	struct plat_irq_forward *irq, *tmp;

	mutex_lock(&plat_fwd_irq_mutex);
	list_for_each_entry_safe(irq, tmp, &plat_fwd_irq_list, list) {
		if (irq->irq_num == irq_number_host) {
			if (irq->trigger) {
				irq_clear_status_flags(irq->irq_num,
						       IRQ_NOAUTOEN);
				free_irq(irq->irq_num, irq);
				kfree(irq->name);
				eventfd_ctx_put(irq->trigger);
				irq->trigger = NULL;
			}
			list_del(&irq->list);
			kfree(irq);
			break;
		}
	}
	mutex_unlock(&plat_fwd_irq_mutex);
}

static int platform_set_irqs_ioctl_trigger(uint32_t irq_number_host, int32_t fd,
					   uint32_t flags)
{
	bool is_level = !!(flags & PLAT_IRQ_FORWARD_SET_LEVEL_TRIGGER_EVENTFD);
	struct plat_irq_forward *irq;
	irq_handler_t handler;
	int ret;

	/* Disable only */
	if (fd < 0) {
		plat_irq_forward_del(irq_number_host);
		return 0;
	}

	mutex_lock(&plat_fwd_irq_mutex);
	irq = plat_irq_forward_find(irq_number_host);
	if (irq) {
		ret = -EEXIST;
		goto err;
	}

	irq = kzalloc(sizeof(struct plat_irq_forward), GFP_KERNEL);
	if (!irq) {
		ret = -ENOMEM;
		goto err;
	}

	irq->name = kasprintf(GFP_KERNEL, "%s-triggered-irq[%d]",
			      is_level ? "level" : "edge", irq_number_host);
	if (!irq->name) {
		ret = -ENOMEM;
		goto err;
	}

	irq->trigger = eventfd_ctx_fdget(fd);
	if (IS_ERR(irq->trigger)) {
		ret = PTR_ERR(irq->trigger);
		goto err;
	}

	irq->irq_num = irq_number_host;
	irq->flags = flags;
	irq->is_masked = true;
	spin_lock_init(&irq->spinlock);
	list_add(&(irq->list), &plat_fwd_irq_list);

	if (is_level)
		handler = plat_irq_forward_handler_level;
	else
		handler = plat_irq_forward_handler_edge;

	ret = plat_irq_forward_request(irq, handler);

err:
	mutex_unlock(&plat_fwd_irq_mutex);
	if (!ret)
		return 0;

	if (irq->name)
		kfree(irq->name);
	if (irq->trigger)
		eventfd_ctx_put(irq->trigger);
	list_del(&irq->list);
	kfree(irq);
	return ret;
}
int platform_set_irqs_ioctl_level_unmask(uint32_t irq_number_host, int32_t fd)
{
	struct plat_irq_forward *irq;

	if (fd < 0)
		return -EINVAL;

	mutex_lock(&plat_fwd_irq_mutex);
	irq = plat_irq_forward_find(irq_number_host);
	mutex_unlock(&plat_fwd_irq_mutex);
	if (!irq)
		return -ENXIO;

	return plat_irq_forward_irqfd_enable(
				plat_irq_forward_unmask_handler_level,
				irq, &irq->unmask, fd);
}

int plat_irq_forward_ioctl(void *device_data, unsigned long arg)
{
	int32_t fd;
	unsigned long minsz;
	struct plat_irq_forward_set hdr;

	minsz = offsetofend(struct plat_irq_forward_set, count);

	if (copy_from_user(&hdr, (void __user *)arg, minsz))
		return -EFAULT;

	if (copy_from_user(&fd, (void __user *)(arg + minsz),
			   sizeof(int32_t)))
		return -EFAULT;

	switch (hdr.action_flags) {
	case PLAT_IRQ_FORWARD_SET_LEVEL_TRIGGER_EVENTFD:
		return platform_set_irqs_ioctl_trigger(
				hdr.irq_number_host, fd,
				hdr.action_flags);
	case PLAT_IRQ_FORWARD_SET_LEVEL_UNMASK_EVENTFD:
		return platform_set_irqs_ioctl_level_unmask(
				hdr.irq_number_host, fd);
	case PLAT_IRQ_FORWARD_SET_EDGE_TRIGGER:
		return platform_set_irqs_ioctl_trigger(
				hdr.irq_number_host, fd,
				hdr.action_flags);
	default:
		return -EINVAL;
	}

	return 0;
}

/**
 * Platform IRQ Forwarding fd, /dev/plat-irq-forward
 */
static long plat_irq_forward_fops_unl_ioctl(struct file *filep,
		unsigned int cmd, unsigned long arg)
{
	long ret = -EINVAL;

	switch (cmd) {
	case PLAT_IRQ_FORWARD_SET:
		ret = (long) plat_irq_forward_ioctl(filep, arg);
		break;
	default:
		ret = -EINVAL;
	}

	return ret;
}

#ifdef CONFIG_COMPAT
static long plat_irq_forward_fops_compat_ioctl(struct file *filep,
		unsigned int cmd, unsigned long arg)
{
	arg = (unsigned long)compat_ptr(arg);
	return plat_irq_forward_fops_unl_ioctl(filep, cmd, arg);
}
#endif	/* CONFIG_COMPAT */

static int plat_irq_forward_fops_open(struct inode *inode, struct file *filep)
{
	return 0;
}

static int plat_irq_forward_fops_release(struct inode *inode,
					 struct file *filep)
{
	return 0;
}

static const struct file_operations plat_irq_forward_fops = {
	.owner		= THIS_MODULE,
	.open		= plat_irq_forward_fops_open,
	.release	= plat_irq_forward_fops_release,
	.unlocked_ioctl	= plat_irq_forward_fops_unl_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl	= plat_irq_forward_fops_compat_ioctl,
#endif
};

static struct miscdevice plat_irq_forward_dev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "plat-irq-forward",
	.fops = &plat_irq_forward_fops,
	.nodename = "plat-irq-forward",
	.mode = 0660,
};

static int __init plat_irq_forward_init(void)
{
	int ret;

	ret = misc_register(&plat_irq_forward_dev);
	if (ret) {
		pr_err("plat-irq-forward: misc device register failed\n");
		return ret;
	}

	pr_info(DESC " version: " VERSION "\n");

	return 0;
}

// TODO: cleanup/free/disconnect stuff
static void __exit plat_irq_forward_cleanup(void)
{
	misc_deregister(&plat_irq_forward_dev);
}

module_init(plat_irq_forward_init);
module_exit(plat_irq_forward_cleanup);
