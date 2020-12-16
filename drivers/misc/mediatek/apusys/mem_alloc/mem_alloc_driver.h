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

#ifndef __MEM_ALLOC_DRIVER_H__
#define __MEM_ALLOC_DRIVER_H__


struct mem_alloc_device;

struct mem_alloc_device {
	struct device *dev;

	dev_t mem_alloc_devt;
	struct cdev mem_alloc_chardev;
	
//	struct mutex user_mutex;
//	struct list_head user_list;
	int mem_alloc_num_users;
};

struct mem_alloc_user {
	pid_t open_pid;
	pid_t open_tgid;
	u32 id;
	struct device *dev;
};

struct apusys_mem {
	unsigned long long uva;
	unsigned int iova;
	unsigned int size;
	unsigned int iova_size;

	unsigned int align;
	unsigned int cache;

	int mem_type;
	int fd;
	unsigned long long khandle;

//	struct apusys_mem_ctl ctl_data;
};

long mem_alloc_ioctl(struct file *flip, unsigned int cmd, unsigned long arg);
int mem_alloc_initialize(struct mem_alloc_device *mem_alloc_device);

#endif /* __MEM_ALLOC_DRIVER_H__ */
