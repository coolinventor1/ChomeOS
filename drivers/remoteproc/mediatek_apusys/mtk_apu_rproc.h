/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2025 MediaTek Inc.
 */

#ifndef MTK_APU_RPROC_H
#define MTK_APU_RPROC_H

#include <linux/platform_device.h>
#include <linux/remoteproc/mtk_apu_config.h>
#include <linux/remoteproc/mtk_apu.h>

#define MBOX_HOST_CONFIG_ADDR (0x48)

#define CONFIG_SIZE		(round_up(sizeof(struct mtk_apu_config_v1), PAGE_SIZE))
#define DRAM_OFFSET		(0x00000UL)
#define TCM_OFFSET		(0x4d000000UL)
#define CODE_BUF_DA		(DRAM_OFFSET)
#define MTK_APU_SEC_FW_IOVA	(0x200000UL)
#define MDLA_RESERVE_MEM_SZ	(0x10000)

#define MIN_DTIME		(0)
#define MAX_DTIME		(10000)

struct mtk_apu;

struct mtk_apu_hw_ops {
	int (*init)(struct mtk_apu *apu);
	int (*exit)(struct mtk_apu *apu);
	int (*start)(struct mtk_apu *apu);
	int (*setup)(struct mtk_apu *apu);
	int (*stop)(struct mtk_apu *apu);
	int (*mtk_apu_memmap_init)(struct mtk_apu *apu);
	void (*mtk_apu_memmap_remove)(struct mtk_apu *apu);
	int (*power_on_off)(struct mtk_apu *apu, u32 id, u32 on, u32 off);

	int (*suspend)(struct mtk_apu *apu);
	int (*resume)(struct mtk_apu *apu);
};

struct mtk_apu_plat_config {
	uint64_t up_code_buf_sz;
	uint64_t up_coredump_buf_sz;
	uint64_t regdump_buf_sz;
	uint64_t mdla_coredump_buf_sz;
	uint64_t mvpu_coredump_buf_sz;
	uint64_t mvpu_sec_coredump_buf_sz;
	uint64_t up_tcm_sz;
	uint64_t ce_coredump_buf_sz;
};

struct mtk_apu_flag {
	bool auto_boot;
	bool bypass_iommu;
	bool debug_log_on;
	bool fast_on_off;
	bool infra_wa;
	bool kernel_load_image;
	bool map_iova;
	bool preload_firmware;
	bool secure_boot;
	bool secure_coredump;
	bool smmu_support;
};

struct mtk_apu_platdata {
	struct mtk_apu_flag flags;
	struct mtk_apu_plat_config config;
	struct mtk_apu_hw_ops ops;
	char *fw_name;
};

extern const struct mtk_apu_platdata mt8196_platdata;

int mtk_apu_exception_init(struct platform_device *pdev, struct mtk_apu *apu);
void mtk_apu_exception_exit(struct platform_device *pdev, struct mtk_apu *apu);
void mtk_apu_init_mdw_dtime_setting(void (*update_power_dtime)(int dtime));
uint32_t mtk_apu_rv_smc_call(struct device *dev, uint32_t smc_id, uint32_t a2);
struct regmap *mtk_apu_get_mbox_regmap(struct device_node *node);
void mtk_apu_init_mdw_dev(struct device *dev);

#endif /* MTK_APU_RPROC_H */
