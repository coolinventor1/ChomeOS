/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#ifndef MTK_APU_RPROC_H
#define MTK_APU_RPROC_H

#define TCM_SIZE (128UL * 1024UL)
#define CODE_BUF_SIZE (1024UL * 1024UL)
#define CONFIG_SIZE (round_up(sizeof(struct config_v1), PAGE_SIZE))
#define DRAM_OFFSET (0x00000UL)
#define TCM_OFFSET (0x1d000000UL)
#define CODE_BUF_DA (DRAM_OFFSET)
#define MTK_APU_SEC_FW_IOVA (0x200000UL)

#define F_PRELOAD_FIRMWARE	BIT(0)
#define F_AUTO_BOOT		BIT(1)
#define F_BYPASS_IOMMU		BIT(2)
#define F_SECURE_BOOT		BIT(3)
#define F_SECURE_COREDUMP	BIT(4)
#define F_DEBUG_LOG_ON		BIT(5)
#define F_KERNALLOAD_IMAGE	BIT(6)
#define F_MAP_IOVA		BIT(30)

extern const struct mtk_apu_platdata mt8188_platdata;

int mtk_apu_config_setup(struct mtk_apu *apu);
void mtk_apu_config_remove(struct mtk_apu *apu);
int mtk_apu_debug_init(struct mtk_apu *apu);
void mtk_apu_debug_remove(struct mtk_apu *apu);
int mtk_apu_deepidle_init(struct mtk_apu *apu);
void mtk_apu_deepidle_exit(struct mtk_apu *apu);
int mtk_apu_deepidle_power_on_aputop(struct mtk_apu *apu);
int mtk_apu_exception_init(struct platform_device *pdev, struct mtk_apu *apu);
void mtk_apu_exception_exit(struct platform_device *pdev, struct mtk_apu *apu);
int mtk_apu_ipi_init(struct platform_device *pdev, struct mtk_apu *apu);
int mtk_apu_ipi_send(struct mtk_apu *apu, u32 id, void *data, u32 len, u32 wait_ms);
int mtk_apu_mem_init(struct mtk_apu *apu);
uint32_t mtk_apu_rv_smc_call(struct device *dev, uint32_t smc_id, uint32_t a2);
int mtk_apu_timesync_init(struct mtk_apu *apu);
void mtk_apu_timesync_remove(struct mtk_apu *apu);

int platform_load_apusys_rv(struct mtk_apu *apu, struct platform_device *pdev);

#endif /* MTK_APU_RPROC_H */
