/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef MTK_DIP_H
#define MTK_DIP_H

#include <linux/videodev2.h>
#include <linux/v4l2-controls.h>

#define FD_MAX (32)

struct fd_info {
	uint8_t		fd_num;
	uint32_t	fds[FD_MAX];
	uint32_t	fds_size[FD_MAX];
	phys_addr_t	fds_phys_addr[FD_MAX];
} __attribute__ ((__packed__));
#define MTKDIP_IOC_ADD_KVA _IOW('V', BASE_VIDIOC_PRIVATE + 8, struct fd_info)
#define MTKDIP_IOC_DEL_KVA _IOW('V', BASE_VIDIOC_PRIVATE + 9, struct fd_info)

#endif

