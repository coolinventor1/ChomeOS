/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef _APUSYS_POWER_INTERNAL_H_
#define _APUSYS_POWER_INTERNAL_H_

#include <linux/spinlock.h>
#include "apusys_power_user.h"

// for next-generation
#define AUTO_BUCK_CTL			(0)
#define APUSYS_PLL_INSIDE		(0)

#define APUSYS_ENABLE_POWER_LOG		(1)

// DVFS info
#define APUSYS_MAX_NUM_OPPS             (6)
#define APUSYS_VCORE_OPP_NUM		(4)
#define APUSYS_PATH_USER_NUM            (4) // num of DVFS_XXX_PATH

// for power table (devfreq-cooling solution)
#define APUSYS_DEVFREQ_COOLING          (0)  /*  MT8192 TODO */
#define VPU_DEV_ENABLE_COOLING		(1)
#define MDLA_DEV_ENABLE_COOLING		(1)
#define DEVFREQ_POOLING_INTERVAL        (0) // ms, 0 means event trigger

enum EFUSE_INOF {
	EF_SEGMENT = 0,	// 30
	EF_POD19 = 1,	// 69
	EF_POD26 = 2,	// 209
	APUSYS_EFUSE_NUM,
};

enum SEGMENT_INFO {
	SEGMENT_0 = 0,	// 5G_A++
	SEGMENT_1 = 1,	// 5G_A
	SEGMENT_2 = 2,	// 5G_A+(defalut)
};

struct power_base_data {
	struct device *dev;
	void __iomem *ao_ctl_base_addr;
	void __iomem *rpc_base_addr;
	void __iomem *pcu_base_addr;
	void __iomem *vcore_base_addr;
	void __iomem *conn_base_addr;
	void __iomem *spm_base_addr;
	void __iomem *vpu0_base_addr;
	void __iomem *vpu1_base_addr;
	void __iomem *mdla0_base_addr;
};

struct apusys_power_device {
	struct device *dev;
	struct workqueue_struct *apusys_power_wq;
	struct task_struct *power_task_handle;
	struct power_base_data power_base;	
	spinlock_t pwr_info_lock;
	struct regulator *vvpu_reg_id;
	struct regulator *vmdla_reg_id;
	struct regulator *vcore_reg_id;
	struct regulator *vsram_reg_id;
	u32 efuse[APUSYS_EFUSE_NUM];
};

// for callback func of iommu driver usage
enum subsys_id {
	SYS_VPU = 25,
};

enum DVFS_VOLTAGE_DOMAIN {
	V_VPU0 = 0,
	V_VPU1,
	V_MDLA0,
	V_APU_CONN,
	V_VCORE,
	APUSYS_BUCK_DOMAIN_NUM,
};

enum DVFS_BUCK {
	SRAM_BUCK = -1,	// sepcial case for VSRAM constraint
	VPU_BUCK = 0,
	MDLA_BUCK = 1,
	VCORE_BUCK = 2,
	APUSYS_BUCK_NUM,
};

#endif // _APUSYS_POWER_INTERNAL_H_
