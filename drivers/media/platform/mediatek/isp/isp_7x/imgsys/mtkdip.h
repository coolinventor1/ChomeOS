/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef MTK_DIP_H
#define MTK_DIP_H

#include <linux/videodev2.h>
#include <linux/v4l2-controls.h>
#include "mtk-img-ipi.h"

#define FD_MAX (32)

struct fd_info {
	uint8_t fd_num;
	uint32_t fds[FD_MAX];
	uint32_t fds_size[FD_MAX];
} __attribute__ ((__packed__));
#define MTKDIP_IOC_ADD_KVA _IOW('V', BASE_VIDIOC_PRIVATE + 8, struct fd_info)
#define MTKDIP_IOC_DEL_KVA _IOW('V', BASE_VIDIOC_PRIVATE + 9, struct fd_info)

struct fd_tbl {
	uint8_t fd_num;
	uint64_t fds; // user address, point to unsigned int array
} __attribute__ ((__packed__));

#if 0 //#ifdef CONFIG_COMPAT
struct fd_tbl_compat {
	uint8_t fd_num;
	compat_uptr_t fds;
} __attribute__ ((__packed__));
#define MTKDIP_IOC_ADD_IOVA _IOW('V', BASE_VIDIOC_PRIVATE + 10, struct fd_tbl_compat)
#define MTKDIP_IOC_DEL_IOVA _IOW('V', BASE_VIDIOC_PRIVATE + 11, struct fd_tbl_compat)
#else
#define MTKDIP_IOC_ADD_IOVA _IOW('V', BASE_VIDIOC_PRIVATE + 10, struct fd_tbl)
#define MTKDIP_IOC_DEL_IOVA _IOW('V', BASE_VIDIOC_PRIVATE + 11, struct fd_tbl)
#endif

struct sensor_info {
	uint16_t full_wd;
	uint16_t full_ht;
};

struct init_info {
	struct sensor_info sensor;
	uint32_t sec_tag;
	uint32_t is_smvr;
};

#define BATCH_MODE_MAX_FRAMES (32)

enum imgsys_user_enum {
	DIP_DEFAULT,
	DIP_AIHDRCORE_FE_FM,
	DIP_AINRCORE_FE_FM,
	DIP_BOKEHNODE,
	DIP_CAPTURE,
	DIP_DEPTH_MAP,
	DIP_MFLLCORE_MFB,
	DIP_STREAMING,
};

/*
 * New added for v4l2 dip driver - batch mode/multi-frames.
 * Use case:
 *    ioctl(fd, MTKDIP_IOC_QBUF, struct frame_param_pack);
 */
struct frame_param_pack {
	uint8_t num_frames;
	struct img_ipi_frameparam *frame_params;

	uint64_t seq_num;   // used by user
	void *cookie;       // used by user
} __attribute__ ((__packed__));


/*
 * Used in driver internaly. (kernel driver <-> user space daemon)
 * User should not use this structure.
 */
struct framepack_buf_data {
	struct frame_param_pack header;
	uint8_t unprocessed_count;
	struct img_ipi_frameparam params[BATCH_MODE_MAX_FRAMES];
} __attribute__ ((__packed__));

#endif

