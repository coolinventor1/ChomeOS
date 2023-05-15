/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2023 MediaTek Inc.
 */

#ifndef __APUSYS_PM_H__
#define __APUSYS_PM_H__

#define APU_PD_DEFAULT_SLV		BIT(4)
#define APU_PD_THERMAL_TIMER		BIT(5)
#define APU_PD_CAPS(_pd, _x)		((_pd)->data->caps & (_x))

/* apu_mbox spare register: mbox 4, spare 0..17 */
#define REG_MBOX_SPARE(mbox, reg)	\
	(((0x100 * (mbox))) + ((reg) * 0x4))

#define MTK_SIP_APUPWR_BUS_PROT_CG_ON		(0x02U)
#define MTK_SIP_APUPWR_BULK_PLL			(0x03U)
#define MTK_SIP_APUPWR_ACC_INIT_ALL		(0x04U)
#define MTK_SIP_APUPWR_ACC_TOP			(0x05U)

#define to_apu_domain(gpd) container_of(gpd, struct apu_domain, genpd)

struct apu_top_domain {
	u32 spm_ext_buck_iso;
	u32 spm_ext_buck_iso_mask;
	u32 spm_cross_wake_m01;
	u32 wake_apu;
	u32 spm_other_pwr;
	u32 pwr_status;
	u32 conn_clr;
	u32 conn1_clr;
	u32 vcore_clr;
	u32 rpc_top_con;
	u32 rpc_top_con_init_mask;
	u32 rpc_top_sel;
	u32 rpc_top_intf_pwr_rdy;
	u32 pwr_rdy;
	u32 si11_ctrl_0;
	u32 si21_ctrl_0;
	u32 si22_ctrl_0;
	u32 si24_ctrl_0;
	u32 mbox_thermal_sync_temp;
	const struct reg_sequence *rpc_sw_type;
	int num_rpc_sw;
};

struct apusys {
	struct device *dev;
	struct regmap *scpsys;
	struct regmap *conn;
	struct regmap *conn1;
	struct regmap *vcore;
	struct regmap *mbox;
	struct regmap *rpc;
	struct regmap *fmem;
	struct regmap *apu_mbox;
	struct regulator *vsram_supply;
	struct wakeup_source *ws;
	const char *tz_name;
	struct work_struct thermal_work;
	struct timer_list thermal_timer;
	const struct apu_pm_data *data;
	struct genpd_onecell_data pd_data;
	struct generic_pm_domain *domains[];
};

struct apu_domain {
	struct generic_pm_domain genpd;
	const struct apu_domain_data *data;
	struct apusys *apusys;
	struct regulator *domain_supply;
	int num_clks;
	struct clk_bulk_data *clks;
	struct clk *clk_top_conn;
	struct clk *clk_top_ipu_if;
	struct clk *clk_off;
	struct clk *clk_on_def;
};

struct apu_domain_data {
	int domain_idx;
	char *name;
	struct apu_top_domain *topd;
	u8 caps;
};

struct apu_pm_data {
	const struct apu_domain_data *domains_data;
	int num_domains;
};


#endif