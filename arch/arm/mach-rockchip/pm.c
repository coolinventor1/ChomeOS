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
#include <asm/suspend.h>
#include "pm.h"

struct rockchip_suspend_of_device_id {
	const char *compatible;
	const struct platform_suspend_ops *ops;
	int (*init)(void);
};

static char bootram_save_data[RK3288_BOOTRAM_SIZE];
static u32 bootdata_data[RKPM_BOOTDATA_ARR_SIZE];
static void __iomem *rk3288_pmu_base;
static void __iomem *rk3288_cru_base;
static void __iomem *rk3288_bootram_base;
static u32 rk3288_bootram_phy;
static void __iomem *rk3288_sgrf_base;

static struct rk_cpu_resume_data rk_cpu_data;

void rk_cpu_resume_data_init(void)
{
	rk_cpu_data.bootram_save = (char *)bootram_save_data;
	rk_cpu_data.bootram_save_size = sizeof(bootram_save_data);

	rk_cpu_data.bootram_base = (char *)rk3288_bootram_base;
	rk_cpu_data.bootram_phy = (char *)rk3288_bootram_phy;
	rk_cpu_data.bootram_size = RK3288_BOOTRAM_SIZE;

	rk_cpu_data.bootcode_base = rk_cpu_data.bootram_base
					+ RKPM_BOOT_CODE_OFFSET;

	rk_cpu_data.bootcode_phy = rk_cpu_data.bootram_phy
					+ RKPM_BOOT_CODE_OFFSET;

	rk_cpu_data.bootcode_src = (char *)rockchip_slp_cpu_resume;
	rk_cpu_data.bootcode_size = RKPM_BOOT_CODE_SIZE;

	rk_cpu_data.bootdata_base = rk_cpu_data.bootram_base
					+ RKPM_BOOT_DATA_OFFSET;

	rk_cpu_data.bootdata_phy = rk_cpu_data.bootram_phy
					+ RKPM_BOOT_DATA_OFFSET;

	rk_cpu_data.bootdata_src = (char *)bootdata_data;
	rk_cpu_data.bootdata_size = sizeof(bootdata_data);
}

static void sram_data_for_sleep(struct rk_cpu_resume_data *rdata)
{
	unsigned long data_base, data_end;

	/* save root sram data in ddr mem */
	memcpy(rdata->bootram_save, rdata->bootram_base,
	       rdata->bootram_size);

	/* move resume code and data to bootsram */
	memcpy(rdata->bootcode_base, rdata->bootcode_src,
	       rdata->bootcode_size);

	memcpy(rdata->bootdata_base, rdata->bootdata_src,
	       rdata->bootdata_size);

	data_base = (unsigned long)rdata->bootram_base;
	data_end = (unsigned long)rdata->bootram_base + rdata->bootram_size;
	flush_icache_range(data_base, data_end);

	data_base = (unsigned long)rdata->bootram_phy;
	data_end = (unsigned long)rdata->bootram_phy + rdata->bootram_size;
	outer_clean_range(data_base, data_end);
}

static void sram_data_resume(struct rk_cpu_resume_data *rdata)
{
	unsigned long data_base, data_end;

	memcpy(rdata->bootram_save, rdata->bootram_base, rdata->bootram_size);

	data_base = (unsigned long)rdata->bootram_base;
	data_end = (unsigned long)rdata->bootram_base + rdata->bootram_size;
	flush_icache_range(data_base, data_end);

	data_base = (unsigned long)rdata->bootram_phy;
	data_end = (unsigned long)rdata->bootram_phy + rdata->bootram_size;
	outer_clean_range(data_base, data_end);
}

static inline u32 rk3288_l2_config(void)
{
	u32 l2ctlr;

	asm("mrc p15, 1, %0, c9, c0, 2" : "=r" (l2ctlr));
	return l2ctlr;
}

static inline u32 rk3288_armerrata_818325(void)
{
	u32 armerrata;

	asm("mrc p15, 0, %0, c15, c0, 1" : "=r" (armerrata));
	return armerrata;
}

static void rk3288_pmupin_setfun(u8 port, u8 bank, u8 b_gpio, u8 fun)
{
	u32 off_set, val;

	bank -= 0xa;

	if (port == 0) {
		if (bank > 2)
			return;

		off_set = RK3288_PMU_GPIO0_A_IOMUX+bank*4;

		val = readl_relaxed(rk3288_pmu_base+off_set);
		val = RKPM_VAL_SETBITS(val, fun, b_gpio*2, 0x3);

		writel_relaxed(val, rk3288_pmu_base+off_set);
	}
}

static void rk3288_sram_data_prepare(u32 level)
{
	bootdata_data[RKPM_BOOTDATA_L2LTY_F] = 1;
	bootdata_data[RKPM_BOOTDATA_L2LTY] = rk3288_l2_config();

	bootdata_data[RKPM_BOOTDATA_ARM_ERRATA_818325_F] = 1;
	bootdata_data[RKPM_BOOTDATA_ARM_ERRATA_818325] =
					rk3288_armerrata_818325();

	bootdata_data[RKPM_BOOTDATA_CPUSP] = rk3288_bootram_phy  +
				((RK3288_BOOTRAM_SIZE-1)&~0x7);

	bootdata_data[RKPM_BOOTDATA_CPUCODE] = virt_to_phys(cpu_resume);

	if (level == ROCKCHIP_ARM_OFF_LOGIC_DEEP) {
		/*
		* In this mode the SDRAM power domain will be off,
		* so it need to be resumed,
		* but now the sdram resume code is not ready.
		* i have to set "RKPM_BOOTDATA_DDR_F" 0.
		*/
		bootdata_data[RKPM_BOOTDATA_DDR_F] = 0; /* */
	} else {
		bootdata_data[RKPM_BOOTDATA_DDR_F] = 0;
	}

	sram_data_for_sleep(&rk_cpu_data);
	flush_cache_all();
}

static u32 rk3288_sgrf_soc_con0, rk3288_pmu_wakeup_cfg0,
	rk3288_pmu_wakeup_cfg1, rk3288_pmu_pwr_mode_con0,
	rk3288_pmu_pwr_mode_con1;

static void rk3288_slp_mode_set(int level)
{
	u32 mode_set, mode_set1;

	rk3288_sgrf_soc_con0 =
		readl_relaxed(rk3288_sgrf_base+RK3288_SGRF_SOC_CON0);

	rk3288_pmu_wakeup_cfg0 =
		readl_relaxed(rk3288_pmu_base+RK3288_PMU_WAKEUP_CFG0);

	rk3288_pmu_wakeup_cfg1 =
		readl_relaxed(rk3288_pmu_base+RK3288_PMU_WAKEUP_CFG1);

	rk3288_pmu_pwr_mode_con0 =
		readl_relaxed(rk3288_pmu_base+RK3288_PMU_PWRMODE_CON);

	rk3288_pmu_pwr_mode_con1 =
		readl_relaxed(rk3288_pmu_base+RK3288_PMU_PWRMODE_CON1);

	/* setting gpio0_a0 arm off pin */
	rk3288_pmupin_setfun(0x0, 0xa, 0x0, 0x0);

	writel_relaxed(0x1<<0, rk3288_pmu_base+RK3288_PMU_WAKEUP_CFG1);

	/* set bit 8 so that system will resume to FAST_BOOT_ADDR */
	writel_relaxed((0x1<<8)|(0x1<<(8+16)),
		       rk3288_sgrf_base+RK3288_SGRF_SOC_CON0);

	/* booting address of resuming system is from this register value */
	writel_relaxed(rk3288_bootram_phy,
		       rk3288_sgrf_base+RK3288_SGRF_FAST_BOOT_ADDR);

	mode_set = BIT(PMU_GLOBAL_INT_DISABLE) | BIT(PMU_L2FLUSH_EN)
		| BIT(PMU_SREF0_ENTER_EN) | BIT(PMU_SREF1_ENTER_EN)
		| BIT(PMU_DDR0_GATING_EN) | BIT(PMU_DDR1_GATING_EN)
		| BIT(PMU_PWR_MODE_EN)
		| BIT(PMU_CHIP_PD_EN);

	mode_set1 = BIT(PMU_CLR_CORE) | BIT(PMU_CLR_CPUP);

	if (level == ROCKCHIP_ARM_OFF_LOGIC_DEEP) {
		/* arm off,logic deep sleep */
		mode_set |= BIT(PMU_SCU_EN) | BIT(PMU_BUS_PD_EN)
			| BIT(PMU_DDR1IO_RET_EN) | BIT(PMU_DDR0IO_RET_EN)
			| BIT(PMU_OSC_24M_DIS) | BIT(PMU_PMU_USE_LF)
			| BIT(PMU_ALIVE_USE_LF) | BIT(PMU_PLL_PD_EN);

		mode_set1 |= BIT(PMU_CLR_ALIVE) | BIT(PMU_CLR_BUS)
			| BIT(PMU_CLR_PERI) | BIT(PMU_CLR_DMA);

	} else {
		/*
		 * arm off,logic normal
		 * if pmu_clk_core_src_gate_en is not set,
		 * wakeup will  be error
		*/
		mode_set |= BIT(PMU_SCU_EN) | BIT(PMU_CLK_CORE_SRC_GATE_EN);
	}

	writel_relaxed(mode_set, rk3288_pmu_base + RK3288_PMU_PWRMODE_CON);

	writel_relaxed(mode_set1, rk3288_pmu_base + RK3288_PMU_PWRMODE_CON1);
}

static void  rk3288_slp_mode_set_resume(void)
{
	writel_relaxed(rk3288_pmu_wakeup_cfg0,
		       rk3288_pmu_base+RK3288_PMU_WAKEUP_CFG0);

	writel_relaxed(rk3288_pmu_wakeup_cfg1,
		       rk3288_pmu_base+RK3288_PMU_WAKEUP_CFG1);

	writel_relaxed(rk3288_pmu_pwr_mode_con0,
		       rk3288_pmu_base+RK3288_PMU_PWRMODE_CON);

	writel_relaxed(rk3288_pmu_pwr_mode_con1,
		       rk3288_pmu_base+RK3288_PMU_PWRMODE_CON1);

	writel_relaxed(rk3288_sgrf_soc_con0|(0x1<<(8+16)),
		       rk3288_sgrf_base+RK3288_SGRF_SOC_CON0);
}

#define RK3288_CRU_MODE_CON (0x50)
#define RK3288_CRU_SEL0_CON (0x60)
#define RK3288_CRU_SEL1_CON (0x64)
#define RK3288_CRU_SEL10_CON (0x88)
#define RK3288_CRU_SEL33_CON (0xe4)
#define RK3288_CRU_SEL37_CON (0xf4)

static u32 rk3288_cru_mode, rk3288_cru_sel0, rk3288_cru_sel1,
	rk3288_cru_sel10, rk3288_cru_sel33, rk3288_cru_sel37;

/*
* cru will be set in maskrom when system wake up from fastboot mode in suspend,
* so the operation is saving the set regs.
*/
void rk3288_cru_save(void)
{
	rk3288_cru_mode = readl_relaxed(rk3288_cru_base + RK3288_CRU_MODE_CON);

	rk3288_cru_sel0 = readl_relaxed(rk3288_cru_base + RK3288_CRU_SEL0_CON);

	rk3288_cru_sel1 = readl_relaxed(rk3288_cru_base + RK3288_CRU_SEL1_CON);

	rk3288_cru_sel10 =
		readl_relaxed(rk3288_cru_base + RK3288_CRU_SEL10_CON);

	rk3288_cru_sel33 =
		readl_relaxed(rk3288_cru_base + RK3288_CRU_SEL33_CON);

	rk3288_cru_sel37 =
		readl_relaxed(rk3288_cru_base + RK3288_CRU_SEL37_CON);
	/*
	* set plls into slow mode except dpll,
	* because current codes is running in ddr.
	*/
	writel_relaxed(0xff0f0010, rk3288_cru_base + RK3288_CRU_MODE_CON);
}

void rk3288_cru_resume(void)
{
	writel_relaxed(rk3288_cru_sel0 | 0xffff0000,
		       rk3288_cru_base + RK3288_CRU_SEL0_CON);

	writel_relaxed(rk3288_cru_sel1 | 0xffff0000,
		       rk3288_cru_base + RK3288_CRU_SEL1_CON);

	writel_relaxed(rk3288_cru_sel10 | 0xffff0000,
		       rk3288_cru_base + RK3288_CRU_SEL10_CON);

	writel_relaxed(rk3288_cru_sel33 | 0xffff0000,
		       rk3288_cru_base + RK3288_CRU_SEL33_CON);

	writel_relaxed(rk3288_cru_sel37 | 0xffff0000,
		       rk3288_cru_base + RK3288_CRU_SEL37_CON);

	writel_relaxed(rk3288_cru_mode | 0xffff0000,
		       rk3288_cru_base + RK3288_CRU_MODE_CON);
}

/*
* level: used to control the level of sleep mode.
* ROCKCHIP_ARM_OFF_LOGIC_NORMAL : arm is off and logic is in normal sleep mode
* ROCKCHIP_ARM_OFF_LOGIC_DEEP : arm is off and logic is in deep sleep mode
*/
static void rk3288_save_settings(u32 level)
{
	rk3288_slp_mode_set(level);

	rk3288_sram_data_prepare(level);

	rk3288_cru_save();
}

static void rk3288_restore_settings(void)
{
	rk3288_cru_resume();

	rk3288_slp_mode_set_resume();

	sram_data_resume(&rk_cpu_data);
}

static int rockchip_lpmode_enter(unsigned long arg)
{
	flush_cache_all();

	cpu_do_idle();

	return 1;
}

static int rk3288_suspend_enter(suspend_state_t state)
{
	local_fiq_disable();

	rk3288_save_settings(ROCKCHIP_ARM_OFF_LOGIC_NORMAL);

	cpu_suspend(0, rockchip_lpmode_enter);

	rk3288_restore_settings();

	local_fiq_enable();

	return 0;
}

static int rk3288_suspend_iomap(void)
{
	struct device_node *node;

	node = of_find_compatible_node(NULL, NULL, "rockchip,rk3288-pmu");
	if (!node) {
		pr_err("%s: could not find pmu dt node\n", __func__);
		return -1;
	}

	rk3288_pmu_base = of_iomap(node, 0);
	if (!rk3288_pmu_base) {
		pr_err("%s: could not map pmu registers\n", __func__);
		return -1;
	}


	node = of_find_compatible_node(NULL, NULL, "rockchip,rk3288-pmu-sram");
	if (!node) {
		pr_err("%s: could not find bootram dt node\n", __func__);
		return -1;
	}

	rk3288_bootram_base = of_iomap(node, 0);
	if (!rk3288_bootram_base) {
		pr_err("%s: could not map bootram registers\n", __func__);
		return -1;
	}
	rk3288_bootram_phy = RK3288_BOOTRAM_PHYS;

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

	node = of_find_compatible_node(NULL, NULL, "rockchip,rk3288-sgrf");
	if (!node) {
		pr_err("%s: could not find sgrf dt node\n", __func__);
		return -1;
	}

	rk3288_sgrf_base = of_iomap(node, 0);
	if (!rk3288_sgrf_base) {
		pr_err("%s: could not map sgrf registers\n", __func__);
		return -1;
	}
	/*
	rk3288_bootram_base = ioremap(RK3288_BOOTRAM_PHYS, RK3288_BOOTRAM_SIZE);
	rk3288_sgrf_base = ioremap(RK3288_SGRF_PHYS, RK3288_SGRF_SIZE);
	*/
	return 0;
}

static int rk3288_suspend_init(void)
{
	int ret;

	ret = rk3288_suspend_iomap();
	rk_cpu_resume_data_init();

	return ret;
}

static const struct platform_suspend_ops rk3288_suspend_ops = {
	.enter = rk3288_suspend_enter,
	.valid	 = suspend_valid_only_mem,
};

static struct rockchip_suspend_of_device_id rockchip_suspend_dt_match[] = {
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
	struct rockchip_suspend_of_device_id *matches =
		rockchip_suspend_dt_match;

	while (&matches->compatible && matches->ops) {
		if (of_machine_is_compatible(matches->compatible)) {
			if (matches->init) {
				ret = matches->init();
				if (ret) {
					pr_err("%s: matches init error\n",
					       __func__);
					break;
				}
			}
			suspend_set_ops(matches->ops);
			ret = 0;
		}
		matches++;
	}
	if (ret)
		pr_err("%s:there is not a machine matched\n", __func__);
}

