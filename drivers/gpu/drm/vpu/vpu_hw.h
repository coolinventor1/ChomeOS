/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright © 2020-2022 Intel Corporation
 */

#ifndef __VPU_HW_H__
#define __VPU_HW_H__

#include "vpu_drv.h"

struct vpu_hw_ops {
	int (*info_init)(struct vpu_device *vdev);
	int (*power_up)(struct vpu_device *vdev);
	int (*boot_fw)(struct vpu_device *vdev);
	int (*power_down)(struct vpu_device *vdev);
	bool (*is_idle)(struct vpu_device *vdev);
	void (*wdt_disable)(struct vpu_device *vdev);
	u32 (*reg_pll_freq_get)(struct vpu_device *vdev);
	u32 (*reg_telemetry_offset_get)(struct vpu_device *vdev);
	u32 (*reg_telemetry_size_get)(struct vpu_device *vdev);
	u32 (*reg_telemetry_enable_get)(struct vpu_device *vdev);
	void (*reg_db_set)(struct vpu_device *vdev, u32 db_id);
	u32 (*reg_ipc_rx_addr_get)(struct vpu_device *vdev);
	u32 (*reg_ipc_rx_count_get)(struct vpu_device *vdev);
	void (*reg_ipc_tx_set)(struct vpu_device *vdev, u32 vpu_addr);
	void (*irq_clear)(struct vpu_device *vdev);
	void (*irq_enable)(struct vpu_device *vdev);
	void (*irq_disable)(struct vpu_device *vdev);
	irqreturn_t (*irq_handler)(int irq, void *ptr);
};

struct vpu_addr_range {
	u64 start;
	u64 end;
};

struct vpu_hw_info {
	const struct vpu_hw_ops *ops;
	struct {
		struct vpu_addr_range global_low;
		struct vpu_addr_range global_high;
		struct vpu_addr_range user_low;
		struct vpu_addr_range user_high;
		struct vpu_addr_range global_aliased_pio;
	} ranges;
	struct {
		u8 min_ratio;
		u8 max_ratio;
	} pll;
	u32 tile_fuse;
	u32 sku;
	u16 config;
};

extern const struct vpu_hw_ops vpu_hw_mtl_ops;

static inline int vpu_hw_info_init(struct vpu_device *vdev)
{
	return vdev->hw->ops->info_init(vdev);
};

static inline int vpu_hw_power_up(struct vpu_device *vdev)
{
	vpu_dbg(PM, "HW power up\n");

	return vdev->hw->ops->power_up(vdev);
};

static inline int vpu_hw_boot_fw(struct vpu_device *vdev)
{
	return vdev->hw->ops->boot_fw(vdev);
};

static inline bool vpu_hw_is_idle(struct vpu_device *vdev)
{
	return vdev->hw->ops->is_idle(vdev);
};

static inline int vpu_hw_power_down(struct vpu_device *vdev)
{
	vpu_dbg(PM, "HW power down\n");

	return vdev->hw->ops->power_down(vdev);
};

static inline void vpu_hw_wdt_disable(struct vpu_device *vdev)
{
	vdev->hw->ops->wdt_disable(vdev);
};

/* Register indirect accesses */
static inline u32 vpu_hw_reg_pll_freq_get(struct vpu_device *vdev)
{
	return vdev->hw->ops->reg_pll_freq_get(vdev);
};

static inline u32 vpu_hw_reg_telemetry_offset_get(struct vpu_device *vdev)
{
	return vdev->hw->ops->reg_telemetry_offset_get(vdev);
};

static inline u32 vpu_hw_reg_telemetry_size_get(struct vpu_device *vdev)
{
	return vdev->hw->ops->reg_telemetry_size_get(vdev);
};

static inline u32 vpu_hw_reg_telemetry_enable_get(struct vpu_device *vdev)
{
	return vdev->hw->ops->reg_telemetry_enable_get(vdev);
};

static inline void vpu_hw_reg_db_set(struct vpu_device *vdev, u32 db_id)
{
	vdev->hw->ops->reg_db_set(vdev, db_id);
};

static inline u32 vpu_hw_reg_ipc_rx_addr_get(struct vpu_device *vdev)
{
	return vdev->hw->ops->reg_ipc_rx_addr_get(vdev);
};

static inline u32 vpu_hw_reg_ipc_rx_count_get(struct vpu_device *vdev)
{
	return vdev->hw->ops->reg_ipc_rx_count_get(vdev);
};

static inline void vpu_hw_reg_ipc_tx_set(struct vpu_device *vdev, u32 vpu_addr)
{
	vdev->hw->ops->reg_ipc_tx_set(vdev, vpu_addr);
};

static inline void vpu_hw_irq_clear(struct vpu_device *vdev)
{
	vdev->hw->ops->irq_clear(vdev);
};

static inline void vpu_hw_irq_enable(struct vpu_device *vdev)
{
	vdev->hw->ops->irq_enable(vdev);
};

static inline void vpu_hw_irq_disable(struct vpu_device *vdev)
{
	vdev->hw->ops->irq_disable(vdev);
};

static inline void vpu_hw_init_range(struct vpu_addr_range *range, u64 start, u64 size)
{
	range->start = start;
	range->end = start + size;
}

static inline u64 vpu_hw_range_size(const struct vpu_addr_range *range)
{
	return range->end - range->start;
}

static inline u8 vpu_hw_get_pll_ratio_in_range(u8 pll_ratio, u8 min, u8 max)
{
	return min_t(u8, max_t(u8, pll_ratio, min), max);
}

#endif /* __VPU_HW_H__ */
