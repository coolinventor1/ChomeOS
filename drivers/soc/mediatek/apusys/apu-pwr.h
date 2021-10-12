/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef APU_PWR_H
#define APU_PWR_H

#include <linux/platform_device.h>
#include <linux/rpmsg.h>

enum DVFS_USER {
	VPU0 = 0,
	VPU1,
	MDLA0,
	MDLA1,
	APUSYS_DVFS_USER_NUM,
};

enum DVFS_VOLTAGE_DOMAIN {
	V_VPU0 = 0,
	V_VPU1,
	V_MDLA0,
	V_APU_CONN,
	V_VCORE,
	APUSYS_BUCK_DOMAIN_NUM,
};

enum DVFS_USER_TYPE {
	TYPE_VPU,
	TYPE_MDLA,
	DVFS_USER_TYPE_NUM,
	TYPE_UNKNOWN,
};

/* mt8192 apu clocks*/
enum {
	CLK_TOP_DSP_SEL = 0,
	CLK_TOP_DSP1_SEL,
	CLK_TOP_DSP1_NPUPLL_SEL,
	CLK_TOP_DSP2_SEL,
	CLK_TOP_DSP2_NPUPLL_SEL,
	CLK_TOP_DSP5_SEL,
	CLK_TOP_DSP5_APUPLL_SEL,
	CLK_TOP_IPU_IF_SEL,
	CLK_CLK26M,
	CLK_TOP_MAINPLL_D4_D2,
	CLK_TOP_UNIVPLL_D4_D2,
	CLK_TOP_UNIVPLL_D6_D2,
	CLK_TOP_MMPLL_D6,
	CLK_TOP_MMPLL_D5,
	CLK_TOP_MMPLL_D4,
	CLK_TOP_UNIVPLL_D5,
	CLK_TOP_UNIVPLL_D4,
	CLK_TOP_UNIVPLL_D3,
	CLK_TOP_MAINPLL_D6,
	CLK_TOP_MAINPLL_D4,
	CLK_TOP_MAINPLL_D3,
	CLK_TOP_TVDPLL,
	CLK_TOP_APUPLL,
	CLK_TOP_NPUPLL,
	CLK_APMIXED_APUPLL,
	CLK_APMIXED_NPUPLL,
	CLK_NUM
};

/* mt8195 apu clocks*/
enum {
	MT8195_CLK_PLL_APUPLL = 0,
	MT8195_CLK_PLL_NPUPLL,
	MT8195_CLK_PLL_APUPLL1,
	MT8195_CLK_PLL_APUPLL2,
	MT8195_CLK_NUM,
};

enum DVFS_VOLTAGE {
	DVFS_VOLT_NOT_SUPPORT = 0,
	DVFS_VOLT_00_550000_V = 550000,
	DVFS_VOLT_00_575000_V = 575000,
	DVFS_VOLT_00_600000_V = 600000,
	DVFS_VOLT_00_650000_V = 650000,
	DVFS_VOLT_00_700000_V = 700000,
	DVFS_VOLT_00_725000_V = 725000,
	DVFS_VOLT_00_750000_V = 750000,
	DVFS_VOLT_00_775000_V = 775000,
	DVFS_VOLT_00_800000_V = 800000,
	DVFS_VOLT_00_825000_V = 825000,
	DVFS_VOLT_MAX = 825000 + 1,
};

enum DVFS_FREQ {
	DVFS_FREQ_NOT_SUPPORT = 0,
	DVFS_FREQ_00_026000_F = 26000,
	DVFS_FREQ_00_208000_F = 208000,
	DVFS_FREQ_00_273000_F = 273000,
	DVFS_FREQ_00_312000_F = 312000,
	DVFS_FREQ_00_499200_F = 499200,
	DVFS_FREQ_00_525000_F = 525000,
	DVFS_FREQ_00_546000_F = 546000,
	DVFS_FREQ_00_594000_F = 594000,
	DVFS_FREQ_00_624000_F = 624000,
	DVFS_FREQ_00_688000_F = 688000,
	DVFS_FREQ_00_687500_F = 687500,
	DVFS_FREQ_00_728000_F = 728000,
	DVFS_FREQ_00_800000_F = 800000,
	DVFS_FREQ_00_832000_F = 832000,
	DVFS_FREQ_00_960000_F = 960000,
	DVFS_FREQ_00_1100000_F = 1100000,
	DVFS_FREQ_MAX,
};

enum APU_POWER_PARAM {
	POWER_PARAM_FIX_OPP,
	POWER_PARAM_DVFS_DEBUG,
	POWER_PARAM_GET_POWER_REG,
	POWER_PARAM_POWER_STRESS,
	POWER_PARAM_OPP_TABLE,
	POWER_PARAM_CURR_STATUS,
	POWER_PARAM_LOG_LEVEL,
	POWER_PARAM_ULOG_LEVEL,
};

struct apu_dev_power_data {
	int dev_type;
	int dev_core;
	void *pdata;
};

struct apupwr_plat_reg {
	u32 opp_user;
	u32 opp_thermal;
	u32 opp_curr;
	u32 opp_mask;
};

struct apupwr_plat_ops {
	int (*clock_init)(struct device *dev);
	int (*enable_dev_clksrc)(struct device *dev, enum DVFS_USER user);
	void (*disable_dev_clksrc)(struct device *dev, enum DVFS_USER user);
	int (*set_clk_freq)(struct device *dev, enum DVFS_FREQ freq,
			    enum DVFS_VOLTAGE_DOMAIN domain);
	int (*set_vcore)(struct device *dev, enum DVFS_VOLTAGE volt);
};

struct apupwr_plat_data {
	u32 flags;
	int dvfs_user;
	const struct apupwr_plat_reg *plat_regs;
	const struct apupwr_plat_ops *ops;
};

struct apu_power {
	struct device *dev;
	void __iomem *spare_base;
	const struct apupwr_plat_data *plat_data;
	struct clk **clk;
	struct regulator *vvpu_reg_id;
	struct regulator *vmdla_reg_id;

	/* rpmsg device for power ipi */
	struct rpmsg_driver tx_rpmsg_driver;
	struct rpmsg_device *tx_rpmsg_device;
	struct rpmsg_driver rx_rpmsg_driver;
	struct rpmsg_device *rx_rpmsg_device;

	/*debug*/
	struct dentry *dbg_root;
	u32 dbg_option;
	u32 ulog_level;
};

/* request send from AP to uP */
enum request_id_AP {
	DVFS_STAT_UPDATE = 0,
	OPP_LIMIT_THERM,
	OPP_LIMIT_FIX_OPP,
	OPP_LIMIT_DVFS_DEBUG,
	CHANGE_LOG_LEVEL,
	STRESS_TEST,
};

/* request send from uP to AP */
enum request_id_uP {
	CHANGE_DEV_CLKSRC = 0,
	CHANGE_DEV_CLOCK,
	CHANGE_SYS_VCORE,
	SYNC_STAT_UP_POWER,
	SYNC_STAT_DEV_POWER,
	DUMP_POWER_INFO,
};

/* power cmd format (from AP to uP) */
struct power_cmd_AP {
	u32 req_id:4,
	    reserved0:4,
	    reserved1:4,
	    reserved2:4,
	    reserved3:4,
	    reserved4:4,
	    reserved5:4,
	    need_handle_ack:4;
};

/* ipi cmd format (from AP to uP) */
struct power_ipi_cmd_AP {
	u32 cmd_sn;
	struct power_cmd_AP pwr_cmd;
	u32 data0;
	u32 data1;
};

/*power cmd format (from uP to AP) */
struct power_cmd_uP {
	u32 req_id:4,
	    dev_id:4,
	    target_opp:4,
	    reserved0:4,
	    reserved1:4,
	    reserved2:4,
	    reserved3:4,
	    need_handle_ack:4;
};

/* ipi cmd format (from uP to AP) */
struct power_ipi_cmd_uP {
	u32 cmd_sn;
	struct power_cmd_uP pwr_cmd;
	u32 data0;
	u32 data1;
};

/* reply to remote that we are completed */
struct power_ipi_cmd_reply {
	u32 cmd_sn;
	u32 data0;
	u32 data1;
	u32 reserved3[61];
};

int apu_enable_dev_clksrc(struct device *dev, enum DVFS_USER);
void apu_disable_dev_clksrc(struct device *dev, enum DVFS_USER);
int apu_set_clk_freq(struct device *dev,
		     enum DVFS_FREQ freq,
		     enum DVFS_VOLTAGE_DOMAIN domain);

void apu_update_fixed_opp_by_reg(struct device *dev,
				 u32 opp_limit_stat);
void apu_check_curr_opp_by_reg(struct device *dev,
			       enum DVFS_USER specify_usr);
void apu_update_thermal_opp_by_reg(struct device *dev,
				   enum DVFS_USER user, int therm_opp);

int apu_config_vcore_volt(struct device *dev, enum DVFS_VOLTAGE volt);

int apu_power_ipi_init(struct apu_power *apupwr);
void apu_power_ipi_exit(struct apu_power *apupwr);
void apu_power_set_ulog_level(struct apu_power *apupwr,
			      int level);
void apu_power_notify_uP_opp_limit(struct apu_power *apu_power,
				   enum request_id_AP req);

#if IS_ENABLED(CONFIG_MTK_APU_DEBUG)
void apu_power_debugfs_init(struct apu_power *apupwr);
void apu_power_debugfs_exit(void);
#else
static inline void apu_power_debugfs_init(struct apu_power *apupwr) { }
static inline void apu_power_debugfs_exit(void) { }
#endif

int apu_power_device_register(enum DVFS_USER user,
			      struct platform_device *pdev);
void apu_power_device_unregister(enum DVFS_USER user);
#endif
