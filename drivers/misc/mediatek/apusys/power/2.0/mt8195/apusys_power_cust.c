// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2019 MediaTek Inc.
 */

#include "apusys_power_cust.h"


//	| VPU0 |		| VPU1 |		| MDLA0 |  --> DVFS_USER
//	(VPU0_VPU)    (VPU1_VPU)     (VMDLA0_MDLA)
//	   |              |               |
//	   v	          v               v
//   |APU_CONN|     |APU_CONN|     |APU_CONN |
//   (VPU0_APU_CONN)(VPU1_APU_CONN)(VMDLA0_APU_CONN)

char *user_str[APUSYS_DVFS_USER_NUM] = {
	"VPU0",
	"VPU1",
	"MDLA0",
	"MDLA1",
};


char *buck_domain_str[APUSYS_BUCK_DOMAIN_NUM] = {
	"V_VPU0",
	"V_VPU1",
	"V_MDLA0",
	"V_MDLA1",
	"V_APU_CONN",
	"V_TOP_IOMMU",
};

char *buck_str[APUSYS_BUCK_NUM] = {
	"VPU_BUCK",
	"MDLA_BUCK",
};


bool apusys_dvfs_user_support[APUSYS_DVFS_USER_NUM] = {
	true, true, true, true
};

#if VCORE_DVFS_SUPPORT
bool apusys_dvfs_buck_domain_support[APUSYS_BUCK_DOMAIN_NUM] = {
	true, true, true, true, true, true
};
#else
bool apusys_dvfs_buck_domain_support[APUSYS_BUCK_DOMAIN_NUM] = {
	true, true, true, true, true, true
};
#endif

enum DVFS_VOLTAGE_DOMAIN apusys_user_to_buck_domain[APUSYS_DVFS_USER_NUM] = {
	V_VPU0, V_VPU1, V_MDLA0, V_MDLA1
};


enum DVFS_BUCK apusys_user_to_buck[APUSYS_DVFS_USER_NUM] = {
	VPU_BUCK, VPU_BUCK, MDLA_BUCK, MDLA_BUCK
};


enum DVFS_USER apusys_buck_domain_to_user[APUSYS_BUCK_DOMAIN_NUM] = {
	VPU0, VPU1, MDLA0, MDLA1,
	APUSYS_DVFS_USER_NUM,
	APUSYS_DVFS_USER_NUM  // APUSYS_DVFS_USER_NUM means invalid
};


enum DVFS_BUCK apusys_buck_domain_to_buck[APUSYS_BUCK_DOMAIN_NUM] = {
	VPU_BUCK, VPU_BUCK, MDLA_BUCK, MDLA_BUCK,
	VPU_BUCK, VPU_BUCK
};


enum DVFS_VOLTAGE_DOMAIN apusys_buck_to_buck_domain[APUSYS_BUCK_NUM] = {
	V_VPU0, V_MDLA0
};


// voltage for clk path
uint8_t dvfs_clk_path[APUSYS_DVFS_USER_NUM][APUSYS_PATH_USER_NUM] = {
	{VPU0_VPU,   VPU0_APU_CONN},
	{VPU1_VPU,   VPU1_APU_CONN},
	{MDLA0_MDLA, MDLA0_APU_CONN},
	{MDLA1_MDLA, MDLA1_APU_CONN},
};

enum DVFS_VOLTAGE
	dvfs_clk_path_max_vol[APUSYS_DVFS_USER_NUM][APUSYS_PATH_USER_NUM] = {
	{DVFS_VOLT_00_775000_V, DVFS_VOLT_00_775000_V},
	{DVFS_VOLT_00_775000_V, DVFS_VOLT_00_775000_V},
	{DVFS_VOLT_00_800000_V, DVFS_VOLT_00_775000_V},
	{DVFS_VOLT_00_800000_V, DVFS_VOLT_00_775000_V},
};

// relation for dvfs_clk_path,
bool buck_shared[APUSYS_BUCK_NUM]
			[APUSYS_DVFS_USER_NUM][APUSYS_PATH_USER_NUM] = {
	// VPU BUCK
	{{true,  true},
	 {true,  true},
	 {false, true},
	 {false, true},
	},

	// MDLA BUCK
	{{false, false},
	 {false, false},
	 {true,  false},
	 {true,  false},
	},
};

// confirmed by Gary
// small voltage first [Fix me]
struct apusys_dvfs_constraint
	dvfs_constraint_table[APUSYS_DVFS_CONSTRAINT_NUM] = {
	{VPU_BUCK,  DVFS_VOLT_00_575000_V, MDLA_BUCK, DVFS_VOLT_00_800000_V},
	{MDLA_BUCK, DVFS_VOLT_00_575000_V, VPU_BUCK,  DVFS_VOLT_00_775000_V},
};

// confirmed by Arvin
enum DVFS_VOLTAGE vcore_opp_mapping[] = {
	DVFS_VOLT_00_725000_V,	// VCORE_OPP_0
	DVFS_VOLT_00_650000_V,	// VCORE_OPP_1
	DVFS_VOLT_00_600000_V,  // VCORE_OPP_2
	DVFS_VOLT_00_575000_V   // VCORE_OPP_3
};

#if SUPPORT_VCORE_TO_IPUIF
/**************************************************
 * IPUIF OPP table definition
 **************************************************/
/*
 *#define NUM_OF_IPUIF_OPP (sizeof(g_ipuif_opp_table) / \
 *				sizeof(g_ipuif_opp_table[0]))
 */

#define IPUIFOP(khz, apu_vcore)	\
{							\
	.ipuif_khz = khz,				\
	.ipuif_vcore = apu_vcore,				\
}

struct ipuif_opp_table g_ipuif_opp_table[] = {
	IPUIFOP(DVFS_FREQ_00_624000_F, DVFS_VOLT_00_725000_V), /* 0 */
	IPUIFOP(DVFS_FREQ_00_499200_F, DVFS_VOLT_00_650000_V), /* 1 */
	IPUIFOP(DVFS_FREQ_00_312000_F, DVFS_VOLT_00_600000_V), /* 2 */
	IPUIFOP(DVFS_FREQ_00_208000_F, DVFS_VOLT_00_575000_V), /* 3 */
};
#endif

struct apusys_dvfs_steps
	dvfs_table[APUSYS_MAX_NUM_OPPS][APUSYS_BUCK_DOMAIN_NUM] = {
	// opp 0
	{{DVFS_FREQ_00_832000_F, DVFS_VOLT_00_775000_V, POSDIV_4, 0x200000, false},
	 {DVFS_FREQ_00_832000_F, DVFS_VOLT_00_775000_V, POSDIV_4, 0x200000, false},
	 {DVFS_FREQ_00_960000_F, DVFS_VOLT_00_800000_V, POSDIV_2, 0x127627, false},
	 {DVFS_FREQ_00_960000_F, DVFS_VOLT_00_800000_V, POSDIV_2, 0x127627, false},
	 {DVFS_FREQ_00_728000_F, DVFS_VOLT_00_775000_V, POSDIV_4, 0x1c0000, false},
	 {DVFS_FREQ_00_728000_F, DVFS_VOLT_00_775000_V, POSDIV_4, 0x1c0000, false}
	},

	// opp 1
	{{DVFS_FREQ_00_728000_F, DVFS_VOLT_00_750000_V, POSDIV_4, 0x1c0000, false},
	 {DVFS_FREQ_00_728000_F, DVFS_VOLT_00_750000_V, POSDIV_4, 0x1c0000, false},
	 {DVFS_FREQ_00_832000_F, DVFS_VOLT_00_750000_V, POSDIV_2, 0x100000, false},
	 {DVFS_FREQ_00_832000_F, DVFS_VOLT_00_750000_V, POSDIV_2, 0x100000, false},
	 {DVFS_FREQ_00_624000_F, DVFS_VOLT_00_750000_V, POSDIV_4, 0x180000, false},
	 {DVFS_FREQ_00_624000_F, DVFS_VOLT_00_750000_V, POSDIV_4, 0x180000, false}
	},

	// opp 2
	{{DVFS_FREQ_00_624000_F, DVFS_VOLT_00_700000_V, POSDIV_4, 0x180000, false},
	 {DVFS_FREQ_00_624000_F, DVFS_VOLT_00_700000_V, POSDIV_4, 0x180000, false},
	 {DVFS_FREQ_00_688000_F, DVFS_VOLT_00_700000_V, POSDIV_4, 0x1a7627, false},
	 {DVFS_FREQ_00_688000_F, DVFS_VOLT_00_700000_V, POSDIV_4, 0x1a7627, false},
	 {DVFS_FREQ_00_500000_F, DVFS_VOLT_00_700000_V, POSDIV_4, 0x133b13, false},
	 {DVFS_FREQ_00_500000_F, DVFS_VOLT_00_700000_V, POSDIV_4, 0x133b13, false}
	},

	// opp 3
	{{DVFS_FREQ_00_525000_F, DVFS_VOLT_00_650000_V, POSDIV_4, 0x142762, false},
	 {DVFS_FREQ_00_525000_F, DVFS_VOLT_00_650000_V, POSDIV_4, 0x142762, false},
	 {DVFS_FREQ_00_546000_F, DVFS_VOLT_00_650000_V, POSDIV_4, 0x150000, false},
	 {DVFS_FREQ_00_546000_F, DVFS_VOLT_00_650000_V, POSDIV_4, 0x150000, false},
	 {DVFS_FREQ_00_312000_F, DVFS_VOLT_00_650000_V, POSDIV_4, 0x180000, true},
	 {DVFS_FREQ_00_312000_F, DVFS_VOLT_00_650000_V, POSDIV_4, 0x180000, true},
	},

	// opp 4
	{{DVFS_FREQ_00_358000_F, DVFS_VOLT_00_600000_V, POSDIV_4, 0x1b89d8, true},
	 {DVFS_FREQ_00_358000_F, DVFS_VOLT_00_600000_V, POSDIV_4, 0x1b89d8, true},
	 {DVFS_FREQ_00_385000_F, DVFS_VOLT_00_600000_V, POSDIV_4, 0x0ecec4, false},
	 {DVFS_FREQ_00_385000_F, DVFS_VOLT_00_600000_V, POSDIV_4, 0x0ecec4, false},
	 {DVFS_FREQ_00_238000_F, DVFS_VOLT_00_600000_V, POSDIV_4, 0x124ec4, true},
	 {DVFS_FREQ_00_238000_F, DVFS_VOLT_00_600000_V, POSDIV_4, 0x124ec4, true},
	},

	// opp 5
	{{DVFS_FREQ_00_273000_F, DVFS_VOLT_00_575000_V, POSDIV_4, 0x150000, true},
	 {DVFS_FREQ_00_273000_F, DVFS_VOLT_00_575000_V, POSDIV_4, 0x150000, true},
	 {DVFS_FREQ_00_312000_F, DVFS_VOLT_00_575000_V, POSDIV_4, 0x180000, true},
	 {DVFS_FREQ_00_312000_F, DVFS_VOLT_00_575000_V, POSDIV_4, 0x180000, true},
	 {DVFS_FREQ_00_208000_F, DVFS_VOLT_00_575000_V, POSDIV_4, 0x100000, true},
	 {DVFS_FREQ_00_208000_F, DVFS_VOLT_00_575000_V, POSDIV_4, 0x100000, true}
	},
};

#ifdef AGING_MARGIN
/* Below array define relation between different freq <--> aging voltage */
struct apusys_aging_steps aging_tbl[APUSYS_MAX_NUM_OPPS][V_APU_CONN] = {
	// opp 0
	{{DVFS_FREQ_00_832000_F, MG_VOLT_18750},
	 {DVFS_FREQ_00_832000_F, MG_VOLT_18750},
	 {DVFS_FREQ_00_1100000_F, MG_VOLT_18750} },
	// opp 1
	{{DVFS_FREQ_00_728000_F, MG_VOLT_18750},
	 {DVFS_FREQ_00_728000_F, MG_VOLT_18750},
	 {DVFS_FREQ_00_960000_F, MG_VOLT_18750} },
	// opp 2
	{{DVFS_FREQ_00_624000_F, MG_VOLT_12500},
	 {DVFS_FREQ_00_624000_F, MG_VOLT_12500},
	 {DVFS_FREQ_00_832000_F, MG_VOLT_12500} },
	// opp 3
	{{DVFS_FREQ_00_525000_F, MG_VOLT_12500},
	 {DVFS_FREQ_00_525000_F, MG_VOLT_12500},
	 {DVFS_FREQ_00_688000_F, MG_VOLT_12500} },
	// opp 4
	{{DVFS_FREQ_00_273000_F, MG_VOLT_06250},
	 {DVFS_FREQ_00_273000_F, MG_VOLT_06250},
	 {DVFS_FREQ_00_546000_F, MG_VOLT_06250} },
};
#endif /* AGING_MARGIN */

