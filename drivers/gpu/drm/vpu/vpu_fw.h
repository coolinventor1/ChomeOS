/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright © 2020-2022 Intel Corporation
 */

#ifndef __VPU_FW_H__
#define __VPU_FW_H__

struct vpu_device;
struct vpu_bo;
struct vpu_boot_params;

struct vpu_fw_info {
	const struct firmware *file;
	struct vpu_bo *mem;
	struct vpu_bo *mem_shave_nn;
	struct vpu_bo *mem_log_crit;
	struct vpu_bo *mem_log_verb;
	u64 runtime_addr;
	u32 runtime_size;
	u64 image_load_offset;
	u32 image_size;
	u32 shave_nn_size;
	u64 entry_point; /* Cold or warm boot entry point for next boot */
	u64 cold_boot_entry_point;
};

int vpu_fw_init(struct vpu_device *vdev);
void vpu_fw_fini(struct vpu_device *vdev);
int vpu_fw_load(struct vpu_device *vdev);
void vpu_fw_boot_params_setup(struct vpu_device *vdev, struct vpu_boot_params *bp);

static inline bool vpu_fw_is_cold_boot(struct vpu_device *vdev)
{
	return vdev->fw->entry_point == vdev->fw->cold_boot_entry_point;
}

#endif /* __VPU_FW_H__ */
