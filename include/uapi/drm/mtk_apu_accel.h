/*
 * Copyright (c) 2023, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef MTK_APU_ACCEL_H_
#define MTK_APU_ACCEL_H_

#include "drm.h"

#if defined(__cplusplus)
extern "C" {
#endif

struct mdw_mem_in {
	uint32_t op; //enum mdw_mem_ioctl_op
	uint64_t flags;
	union {
		/* alloc */
		struct {
			uint32_t type; //enum mdw_mem_type
			uint32_t size;
			uint32_t align;
			uint64_t flags;
		} alloc;
		struct {
			uint64_t handle;
		} free;

		/* map */
		struct {
			uint64_t handle;
			uint32_t size;
		} map;
		struct {
			uint64_t handle;
		} unmap;

		/* cache operation */
		struct {
			uint64_t handle;
			uint32_t offset;
			uint32_t size;
		} flush;
		struct {
			uint64_t handle;
			uint32_t offset;
			uint32_t size;
		} invalidate;
	};
};

struct mdw_mem_out {
	union {
		struct {
			uint64_t handle;
		} alloc;
		struct {
			uint32_t type;
			uint64_t device_va;
		} map;
		struct {
			uint64_t device_va;
			uint32_t size;
		} import;
	};
};

union mdw_mem_args {
	struct mdw_mem_in in;
	struct mdw_mem_out out;
};

#define DRM_MTK_APU_CREATE_BO			0x00
#define DRM_MTK_APU_MMAP_BO			0x01
#define DRM_MTK_APU_EXECUTE_BO			0x02
#define DRM_MTK_APU_WAIT_BO			0x03

#define DRM_IOCTL_MTK_APU_CREATE_BO		DRM_IOWR(DRM_COMMAND_BASE + DRM_MTK_APU_CREATE_BO, union mdw_mem_args)
#define DRM_IOCTL_MTK_APU_MMAP_BO		DRM_IOWR(DRM_COMMAND_BASE + DRM_MTK_APU_MMAP_BO, int)
#define DRM_IOCTL_MTK_APU_EXECUTE_BO		DRM_IOW(DRM_COMMAND_BASE + DRM_MTK_APU_EXECUTE_BO, int)
#define DRM_IOCTL_MTK_APU_WAIT_BO		DRM_IOW(DRM_COMMAND_BASE + DRM_MTK_APU_WAIT_BO, int)

#if defined(__cplusplus)
}
#endif

#endif /* MTK_APU_ACCEL_H_ */
