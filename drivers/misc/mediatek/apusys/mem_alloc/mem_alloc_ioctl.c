/*
 * Copyright (c) 2020 MediaTek Inc.
 * Author: JB Tsai <jb.tsai@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/platform_device.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/fs.h>
#include <linux/dma-buf.h>
#include <linux/dma-mapping.h>

#include "mem_alloc_driver.h"
#include "mem_alloc_ioctl.h"
#include "vpubuf-core.h"

long mem_alloc_ioctl(struct file *flip, unsigned int cmd, unsigned long arg)
{
	int ret = 0;
	struct mem_alloc_user *user = flip->private_data;
	struct mem_alloc_device *mem_alloc_device = dev_get_drvdata(user->dev);
	struct device *dev = mem_alloc_device->dev;

	switch (cmd) {
	case MEM_ALLOC_IOCTL_ALLOC:{
			struct vbuf_alloc alloc_buf;

			ret =
			    copy_from_user((void *)&alloc_buf, (void *)arg,
					   sizeof(struct vbuf_alloc));
			if (ret) {
				LOG_ERR("[VBUF_ALLOC] get params failed, ret=%d\n",
					ret);
				goto out;
			}

			ret = vbuf_std_alloc(&alloc_buf);
			if (ret) {
				LOG_ERR("[MEM_ALLOC_ALLOC] alloc buf failed, ret=%d\n",
					ret);
				goto out;
			}

			ret =
			    copy_to_user((void *)arg, (void *)&alloc_buf,
					 sizeof(struct vbuf_alloc));
			if (ret) {
				LOG_ERR("[MEM_ALLOC_ALLOC] update params failed, ret=%d\n",
					ret);
				goto out;
			}

			break;
		}

	case MEM_ALLOC_IOCTL_FREE:{
			struct vbuf_free free_buf;

			ret =
			    copy_from_user((void *)&free_buf, (void *)arg,
					   sizeof(struct vbuf_free));
			if (ret) {
				LOG_ERR("[VBUF_FREE] get params failed, ret=%d\n",
					ret);
				goto out;
			}

			ret = vbuf_std_free(&free_buf);
			if (ret) {
				LOG_ERR("[VBUF_FREE] free buf failed, ret=%d\n",
					ret);
				goto out;
			}

			break;
		}

	default:
		dev_notice(dev, "ioctl: no such command!\n");
		ret = -EINVAL;
		break;
	}
out:
	if (ret) {
		dev_notice(dev,
			"fail, cmd(%d), pid(%d), (process, pid, tgid)=(%s, %d, %d)\n",
			cmd, user->open_pid, current->comm, current->pid,
			current->tgid);
	}

	return ret;
}


