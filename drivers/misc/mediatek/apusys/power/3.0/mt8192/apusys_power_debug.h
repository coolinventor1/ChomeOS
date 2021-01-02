/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef _APUSYS_POWER_DEBUG_H_
#define _APUSYS_POWER_DEBUG_H_

#include "apusys_core.h"

enum APUSYS_POWER_PARAM {
	POWER_PARAM_FIX_OPP,
	POWER_PARAM_DVFS_DEBUG,
	POWER_PARAM_GET_POWER_REG,
	POWER_PARAM_POWER_STRESS,
	POWER_PARAM_OPP_TABLE,
	POWER_PARAM_CURR_STATUS,
	POWER_PARAM_LOG_LEVEL,
};

struct apu_power_info {
	unsigned int dump_div;
	unsigned int vvpu;
	unsigned int vmdla;
	unsigned int vcore;
	unsigned int vsram;
	unsigned int dsp_freq;          // dsp conn
	unsigned int dsp1_freq;         // vpu core0
	unsigned int dsp2_freq;         // vpu core1
	unsigned int dsp5_freq;         // mdla core0
	unsigned int apupll_freq;       // apupll for mdla usage
	unsigned int npupll_freq;	// npupll for vpu usage
	unsigned int ipuif_freq;        // ipu interface
	unsigned int spm_wakeup;
	unsigned int rpc_intf_rdy;
	unsigned int vcore_cg_stat;
	unsigned int conn_cg_stat;
	unsigned int vpu0_cg_stat;
	unsigned int vpu1_cg_stat;
	unsigned int mdla0_cg_stat;
	unsigned int max_opp_limit;
	unsigned int min_opp_limit;
	unsigned int thermal_cond;
	unsigned int power_lock;
	unsigned int type;
	unsigned int force_print;
	int uP_boot_stat;
	unsigned long long id;
};

extern bool is_power_debug_lock;
extern int power_on_off_stress;

//void apusys_power_debugfs_init(struct apusys_power_device *apusys_power,
//		struct apusys_core_info *info);
void apusys_power_debugfs_init(struct apusys_power_device *apusys_power);
void apusys_power_debugfs_exit(void);
void fix_dvfs_debug(void);
void get_current_power_info(struct apusys_power_device *apusys_power,
				struct apu_power_info *info);
int apusys_power_reg_dump(struct apusys_power_device *apusys_power,
				struct apu_power_info *info);
#endif
