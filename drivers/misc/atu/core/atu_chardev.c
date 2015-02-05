/*
 *  Atu Char Device
 *
 * Copyright (C) 2015 Imagination Technologies Ltd.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include <linux/uaccess.h>
#include <linux/io.h>
#include <linux/clocksource.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>

#include "img_atu_timer.h"
#include "atu_chardev.h"
#include "atu_clk_maintainer.h"
#include "atu_clk_ntp.h"
#include "atu_timer.h"


static struct miscdevice miscdev;

static int img_atu_gettimestamp(struct atu_event *event)
{
	struct timespec timeofday;
	__u32 mult = 0, shift = 0;

	if (event->counter < ATU_MAX_COUNTERS) {
		/*todo is this order important ?*/
		/*event->txtimer = TBI_GETREG(TXTIMER);*/
		event->timestamp_counter = pAtuTimeCounter ?
			(pAtuTimeCounter->cc->read(pAtuTimeCounter->cc)) : 0;
		event->timestamp = 0x0;

		atu_getnstimeofday(&timeofday);
		event->timeofday_sec = timeofday.tv_sec;
		event->timeofday_ns = timeofday.tv_nsec;

		/* get timekeeper's mult and shift vals to
		   convert ticks to nsecs */
		atu_get_mult_shift_val(&mult, &shift);
		event->timekeeping_shift = shift;
		event->timekeeping_mult = mult;

		return 0;
	} else {
		return -ERANGE;
	}
}



static long
ioctl_img_atu(struct file *file, unsigned int cmd, unsigned long arg)
{
	void __user *argp = (void __user *)arg;
	struct atu_event event;
	int ret;

	switch (cmd) {
	default:
		return -ENOTTY;

	case ATUIO_GETEVTS:
		{
		if (!argp)
			return -EFAULT;

		if (copy_from_user(&event, argp, sizeof(event)))
			return -EFAULT;

		ret = img_atu_gettimestamp(&event);
		if (ret)
			return ret;

		if (copy_to_user(argp, &event, sizeof(event)))
			return -EFAULT;
		}
		break;

	case ATUIO_ADJTIMEX:
		{
		struct timex u_txc;

		if (!argp)
			return -EFAULT;

		if (copy_from_user(&u_txc, argp, sizeof(u_txc)))
			return -EFAULT;
		ret = do_atu_adjtimex(&u_txc);

		if (copy_to_user(argp, &u_txc, sizeof(u_txc)))
			return -EFAULT;

		if (ret)
			return ret;
		}
		break;

	case ATUIO_SETTIMEOFDAY:
		{
		struct timeval u_tv;
		struct timespec	u_ts;

		if (!argp)
			return -EFAULT;

		if (copy_from_user(&u_tv, argp, sizeof(u_tv)))
			return -EFAULT;
		u_ts.tv_sec = u_tv.tv_sec;
		u_ts.tv_nsec = u_tv.tv_usec * NSEC_PER_USEC;
		ret = do_atu_settimeofday(&u_ts);
		if (ret)
			return ret;
		}
		break;

	case ATUIO_GETTIMESPEC:
		{
		struct timespec kts;
		if (!argp)
			return -EFAULT;
		atu_getnstimeofday(&kts);

		if (copy_to_user(argp, &kts, sizeof(kts)))
			return -EFAULT;
		}
		break;

	}

	return 0;
}

static const struct file_operations atu_dev_fops = {
	.unlocked_ioctl		= ioctl_img_atu,
};


int atu_chardev_init(void)
{
	int error;

	miscdev.minor = MISC_DYNAMIC_MINOR;
	miscdev.fops = &atu_dev_fops;
	miscdev.name = "img-atu";

	error = misc_register(&miscdev);
	if (error) {
		printk(KERN_ERR "unable to register misc device\n");
		goto err_misc_reg;
	}

	printk(KERN_INFO "ATU Timer Registered\n");

	atu_timer_init();

	return 0;

err_misc_reg:
	return error;
}

int atu_chardev_remove(void)
{
	misc_deregister(&miscdev);
	atu_timer_exit();
	return 0;
}

