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

#ifndef __MEM_ALLOC_IOCTL_H__
#define __MEM_ALLOC_IOCTL_H__

enum vbuf_alloc_type {
	VBUF_TYPE_ALLOC,
	VBUF_TYPE_IMPORT,
};

struct vbuf_alloc {
	uint32_t type;		/* alloc or import */
	uint32_t req_size;	/* Type: alloc */
	uint32_t cache_flag;	/* Type: alloc, to enable cache */
	uint32_t exp_flag;	/* Type: alloc, to get exp_fd */
	uint32_t imp_fd;	/* Type: import */

	uint64_t handle;	/* output */
	uint32_t buf_size;	/* output */
	uint32_t iova_addr;	/* output */
	uint32_t iova_size;	/* output */
	uint32_t exp_fd;	/* output */
	uint64_t kva;		/* output */
};

struct vbuf_free {
	uint64_t handle;
};

#define MEM_ALLOC_MAGICNO			'v'
#define MEM_ALLOC_IOCTL_ALLOC					_IOWR(MEM_ALLOC_MAGICNO,  0,\
					struct vbuf_alloc)
#define MEM_ALLOC_IOCTL_FREE					_IOWR(MEM_ALLOC_MAGICNO,  1,\
					struct vbuf_alloc)

#endif /* __MEM_ALLOC_IOCTL_H__ */
