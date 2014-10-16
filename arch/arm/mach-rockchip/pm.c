/*
 * Copyright (c) 2014, Fuzhou Rockchip Electronics Co., Ltd
 * Author: Tony Xie <tony.xie@rock-chips.com>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 */

#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/suspend.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <asm/cacheflush.h>
#include <asm/tlbflush.h>
#include <linux/regmap.h>
#include <linux/mfd/syscon.h>
#include <asm/suspend.h>
#include <linux/regulator/machine.h>
#include "pm.h"

struct rockchip_suspend_of_device_id {
	const char *compatible;
	const struct platform_suspend_ops *ops;
	int (*init)(void);
};

static char bootram_save_data[SZ_4K];

static void __iomem *rk3288_cru_base;
static void __iomem *rk3288_bootram_base;
static phys_addr_t rk3288_bootram_phy;

static struct regmap *pmu_regmap;
static struct regmap *sgrf_regmap;

static inline void rk3288_copy_data_to_sram(void)
{
	/* save root sram data in ddr mem */
	memcpy(rk3288_bootram_base, bootram_save_data, SZ_4K);
	/* move resume code and data to bootsram */
	memcpy(rk3288_bootram_base, rockchip_slp_cpu_resume,
	       RKPM_BOOT_CODE_SIZE);
}

static inline void rk3288_restore_original_sram(void)
{
	memcpy(bootram_save_data, rk3288_bootram_base, SZ_4K);
}

static inline u32 rk3288_l2_config(void)
{
	u32 l2ctlr;

	asm("mrc p15, 1, %0, c9, c0, 2" : "=r" (l2ctlr));
	return l2ctlr;
}

static void rk3288_fill_in_bootram(u32 level)
{
	rkpm_bootdata_cpusp = rk3288_bootram_phy + (SZ_4K - 8);
	rkpm_bootdata_cpu_code = virt_to_phys(cpu_resume);

	rkpm_bootdata_l2ctlr_f  = 1;
	rkpm_bootdata_l2ctlr  = rk3288_l2_config();

	if (level == ROCKCHIP_ARM_OFF_LOGIC_DEEP) {
		/*
		* In this mode the SDRAM power domain will be off,
		* so it need to be resumed,
		* but now the sdram resume code is not ready.
		* i have to set "rkpm_bootdata_ddr_code" 0.
		*/
		rkpm_bootdata_ddr_code = 0;
	} else {
		rkpm_bootdata_ddr_code = 0;
	}

	rk3288_copy_data_to_sram();
}

static u32 rk3288_sgrf_soc_con0, rk3288_pmu_pwr_mode_con;

static void rk3288_slp_mode_set(int level)
{
	u32 mode_set, mode_set1;
	u32 val;

	regmap_read(sgrf_regmap, RK3288_SGRF_SOC_CON0, &rk3288_sgrf_soc_con0);

	regmap_read(pmu_regmap, RK3288_PMU_PWRMODE_CON,
		    &rk3288_pmu_pwr_mode_con);

	/* set bit 8 so that system will resume to FAST_BOOT_ADDR */
	regmap_write(sgrf_regmap, RK3288_SGRF_SOC_CON0,
		     BIT(SGRF_FAST_BOOT_EN) | BIT(SGRF_FAST_BOOT_EN + 16));

	/* booting address of resuming system is from this register value */
	regmap_write(sgrf_regmap, RK3288_SGRF_FAST_BOOT_ADDR,
		     rk3288_bootram_phy);

	regmap_write(pmu_regmap, RK3288_PMU_WAKEUP_CFG1,
		     PMU_ARMINT_WAKEUP_EN);

	mode_set = BIT(PMU_GLOBAL_INT_DISABLE) | BIT(PMU_L2FLUSH_EN) |
		   BIT(PMU_SREF0_ENTER_EN) | BIT(PMU_SREF1_ENTER_EN) |
		   BIT(PMU_DDR0_GATING_EN) | BIT(PMU_DDR1_GATING_EN) |
		   BIT(PMU_PWR_MODE_EN) | BIT(PMU_CHIP_PD_EN) |
		   BIT(PMU_SCU_EN);

	mode_set1 = BIT(PMU_CLR_CORE) | BIT(PMU_CLR_CPUP);

	if (level == ROCKCHIP_ARM_OFF_LOGIC_DEEP) {
		/* arm off,logic deep sleep */
		mode_set |= BIT(PMU_BUS_PD_EN) |
			    BIT(PMU_DDR1IO_RET_EN) | BIT(PMU_DDR0IO_RET_EN) |
			    BIT(PMU_OSC_24M_DIS) | BIT(PMU_PMU_USE_LF) |
			    BIT(PMU_ALIVE_USE_LF) | BIT(PMU_PLL_PD_EN);

		mode_set1 |= BIT(PMU_CLR_ALIVE) | BIT(PMU_CLR_BUS) |
			     BIT(PMU_CLR_PERI) | BIT(PMU_CLR_DMA);

		/* power off DDR Controller */
		regmap_read(pmu_regmap, 0x84, &val);

		if (PMU_DDR0_GATING_EN)
			regmap_write(pmu_regmap, 0x84,
			val | (BIT(0) | BIT(2) | BIT(4) | BIT(6)));
	} else {
		/*
		 * arm off,logic normal
		 * if pmu_clk_core_src_gate_en is not set,
		 * wakeup will  be error
		*/
		mode_set |= BIT(PMU_CLK_CORE_SRC_GATE_EN);
	}

	regmap_write(pmu_regmap, RK3288_PMU_PWRMODE_CON, mode_set);

	regmap_write(pmu_regmap, RK3288_PMU_PWRMODE_CON1, mode_set1);
}

static inline void  rk3288_slp_mode_set_resume(void)
{
	regmap_write(pmu_regmap, RK3288_PMU_PWRMODE_CON,
		     rk3288_pmu_pwr_mode_con);

	regmap_write(sgrf_regmap, RK3288_SGRF_SOC_CON0,
		     rk3288_sgrf_soc_con0 | BIT(SGRF_FAST_BOOT_EN + 16));
}


static const int rk3288_saved_cru_reg_ids[] = {
	RK3288_CRU_MODE_CON,
	RK3288_CRU_SEL0_CON,
	RK3288_CRU_SEL1_CON,
	RK3288_CRU_SEL10_CON,
	RK3288_CRU_SEL33_CON,
	RK3288_CRU_SEL37_CON,
};

static u32 rk3288_saved_cru_regs[ARRAY_SIZE(rk3288_saved_cru_reg_ids)];

/*
* cru will be set in maskrom when system wake up from fastboot mode in suspend,
* so the operation is saving the changed regs.
* The apll/cpll/gpll will be set into slow mode in maskrom.
* It is mean that resume code run in 24m quit slowly!
* so we must resume these plls as soon as possible.
*/
void rk3288_cru_save(void)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(rk3288_saved_cru_reg_ids); i++) {
		int reg_id = rk3288_saved_cru_reg_ids[i];

		rk3288_saved_cru_regs[i] =
				readl_relaxed(rk3288_cru_base + reg_id);
	}
}

void rk3288_cru_resume(void)
{
	int i;

	for (i = ARRAY_SIZE(rk3288_saved_cru_reg_ids) - 1; i >= 0; i--) {
		int reg_id = rk3288_saved_cru_reg_ids[i];

		writel_relaxed(rk3288_saved_cru_regs[i] | 0xffff0000,
			       rk3288_cru_base + reg_id);
	}
}

/*
* level: used to control the level of sleep mode.
* ROCKCHIP_ARM_OFF_LOGIC_NORMAL : arm is off and logic is in normal sleep mode
* ROCKCHIP_ARM_OFF_LOGIC_DEEP : arm is off and logic is in deep sleep mode
*/
static void rk3288_save_settings(u32 level)
{
	rk3288_fill_in_bootram(level);

	rk3288_slp_mode_set(level);

	rk3288_cru_save();
}

static void rk3288_restore_settings(void)
{
	rk3288_cru_resume();

	rk3288_slp_mode_set_resume();

	rk3288_restore_original_sram();
}

static int rockchip_lpmode_enter(unsigned long arg)
{
	flush_cache_all();

	cpu_do_idle();

	pr_info("Failed to suspend the system\n");

	return 1;
}

static int rk3288_suspend_enter(suspend_state_t state)
{
	local_fiq_disable();

	rk3288_save_settings(ROCKCHIP_ARM_OFF_LOGIC_DEEP);

	cpu_suspend(0, rockchip_lpmode_enter);

	rk3288_restore_settings();

	local_fiq_enable();

	return 0;
}

static int rk3288_suspend_prepare(void)
{
	return regulator_suspend_prepare(PM_SUSPEND_MEM);
}

static int rk3288_suspend_iomap(void)
{
	struct device_node *node;
	struct resource res;

	node = of_find_compatible_node(NULL, NULL, "rockchip,rk3288-pmu-sram");
	if (!node) {
		pr_err("%s: could not find bootram dt node\n", __func__);
		return -1;
	}

	rk3288_bootram_base = of_iomap(node, 0);
	if (!rk3288_bootram_base) {
		pr_err("%s: could not map bootram base\n", __func__);
		return -1;
	}

	if (of_address_to_resource(node, 0, &res)) {
		pr_err("%s: could not get bootram phy addr\n", __func__);
		return -1;
	}

	rk3288_bootram_phy = res.start;

	node = of_find_compatible_node(NULL, NULL, "rockchip,rk3288-cru");
	if (!node) {
		pr_err("%s: could not find cru dt node\n", __func__);
		return -1;
	}

	rk3288_cru_base = of_iomap(node, 0);
	if (!rk3288_cru_base) {
		pr_err("%s: could not map cru registers\n", __func__);
		return -1;
	}

	return 0;
}

static int rk3288_suspend_init(void)
{
	int ret;

	pmu_regmap = syscon_regmap_lookup_by_compatible(
				"rockchip,rk3288-pmu");

	if (IS_ERR(pmu_regmap)) {
		pr_err("%s: could not find pmu regmap\n", __func__);
		return -1;
	}

	sgrf_regmap = syscon_regmap_lookup_by_compatible(
				"rockchip,rk3288-sgrf");

	if (IS_ERR(sgrf_regmap)) {
		pr_err("%s: could not find sgrf regmap\n", __func__);
		return -1;
	}

	ret = rk3288_suspend_iomap();

	return ret;
}

static const struct platform_suspend_ops rk3288_suspend_ops = {
	.enter = rk3288_suspend_enter,
	.valid = suspend_valid_only_mem,
	.prepare = rk3288_suspend_prepare,
	.finish = regulator_suspend_finish,
};

static const struct rockchip_suspend_of_device_id
	rockchip_suspend_dt_match[] __initconst = {
	{
		.compatible = "rockchip,rk3288",
		.ops = &rk3288_suspend_ops,
		.init = rk3288_suspend_init,
	},
	{ /* sentinel */ },
};

void __init rockchip_suspend_init(void)
{
	int ret = -1;
	const struct rockchip_suspend_of_device_id *matches =
		rockchip_suspend_dt_match;

	while (matches->compatible && matches->ops) {
		if (of_machine_is_compatible(matches->compatible)) {
			if (matches->init) {
				ret = matches->init();
				if (ret) {
					pr_err("%s: matches init error\n",
					       __func__);
					return;
				}
			}
			suspend_set_ops(matches->ops);
			return;
		}
		matches++;
	}

	pr_err("%s: there is not a machine matched\n", __func__);

	return;
}
