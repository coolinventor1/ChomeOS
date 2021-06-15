/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef __LINUX_MKTME_H
#define __LINUX_MKTME_H

#include <linux/types.h>
#include <linux/ioctl.h>
#include <linux/key.h>

#define	MKTMEIO	0x9F	/* Documents/ioctl/ioctl-number.txt */

struct mktme_create_mem {
	key_serial_t	serial;
	__u64		size;
};

#define	MKTME_CREATE_MEM _IOW(MKTMEIO, 0x01, struct mktme_create_mem)

#endif
