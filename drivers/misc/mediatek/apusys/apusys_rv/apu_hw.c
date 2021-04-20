// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/io.h>
#include <linux/delay.h>
#include <linux/sched/clock.h>
#include <linux/arm-smccc.h>
#include <linux/soc/mediatek/mtk_sip_svc.h>

#include "apu.h"
#include "apu_hw.h"
#include "apu_config.h"

void apu_reset_mcu(struct mtk_apu *apu)
{
	u32 reg;

	/* assert mcu reset */
	reg = ioread32(apu->md32_sysctrl);
	iowrite32(reg & ~0x1, apu->md32_sysctrl);

	mdelay(10);

	iowrite32(reg | 0x1, apu->md32_sysctrl);
}

#if 0
int __apu_start_mcu(struct mtk_apu *apu)
{
	/* setup boundary (addr[33:32]) of mcu in reviser */
	iowrite32(0, apu->apu_sctrl_reviser + 0x300);
	iowrite32(0, apu->apu_sctrl_reviser + 0x304);

	/* setup secure sideband of M mode in reviser: NS=1, D=0 */
	iowrite32((1 << 4) | 0, apu->apu_ao_ctl + 0x10);

	/* initialize IOMMU and ACP config (iommu_tr_en=1, acp_en=0) */
	iowrite32(0xEA9, apu->md32_sysctrl);

	/* setup boot address 0 and boot from TCM */
	iowrite32(0, apu->apu_ao_ctl + 0x4);

	/* setup cache/TCM access for predefined regions */
	iowrite32(0xAB, apu->apu_ao_ctl);

	/* release mcu runstall */
	iowrite32(0x0, apu->apu_ao_ctl + 8);

	return 0;
}
#else
int __apu_start_mcu(struct mtk_apu *apu)
{
	struct arm_smccc_res ares;

	/* initialize IOMMU and ACP config (iommu_tr_en=1, acp_en=0) */
	iowrite32(0xEA9, apu->md32_sysctrl);

	arm_smccc_smc(MTK_SIP_APUSYS_CONTROL, MTK_SIP_APU_START_MCU,
				0, 0, 0, 0, 0, 0, &ares);
	if (ares.a0) {
		dev_err(apu->dev, "start mcu fail: %lu\n", ares.a0);
	}

	return 0;
}
#endif

#if 0
int __apu_stop_mcu(struct mtk_apu *apu)
{
	/* hold mcu runstall */
	iowrite32(0x1, apu->apu_ao_ctl + 8);

	return 0;
}
#else
int __apu_stop_mcu(struct mtk_apu *apu)
{
	struct arm_smccc_res ares;

	arm_smccc_smc(MTK_SIP_APUSYS_CONTROL, MTK_SIP_APU_STOP_MCU,
				0, 0, 0, 0, 0, 0, &ares);
	if (ares.a0) {
		dev_err(apu->dev, "stop mcufail: %lu\n", ares.a0);
	}

	return 0;
}
#endif

int apu_start_mcu(struct mtk_apu *apu)
{
	return __apu_start_mcu(apu);
}

int apu_stop_mcu(struct mtk_apu *apu)
{
	return __apu_stop_mcu(apu);
}

void apu_setup_dump(struct mtk_apu *apu, dma_addr_t da)
{
	/* Set dump addr in mbox */
	apu->conf_buf->ramdump_offset = da;

	/* Set coredump type(AP dump by default) */
	apu->conf_buf->ramdump_type = 0;
}
