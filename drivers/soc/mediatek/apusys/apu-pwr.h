/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2023 MediaTek Inc.
 */

#ifndef APU_PWR_H
#define APU_PWR_H

#include <linux/rpmsg.h>

enum apupw_reg {
	sys_spm,
	bcrm_fmem_pdn,
	apu_rcx,
	apu_vcore,
	apu_md32_mbox,
	apu_rpc,
	apu_pcu,
	apu_ao_ctl,
	apu_pll,
	apu_acc,
	apu_are0,
	apu_are1,
	apu_are2,
	apu_acx0,
	apu_acx0_rpc_lite,
	APUPW_MAX_REGS,
};

enum t_acx_id {
	ACX0 = 0,
	CLUSTER_NUM,
	RCX,
};

enum t_dev_id {
	VPU0 = 0,
	DLA0,
	DLA1,
	DEVICE_NUM,
};

enum apu_buck_id {
	BUCK_VAPU = 0,
	BUCK_VSRAM,
	BUCK_VCORE,
	BUCK_NUM,
};

enum apu_clksrc_id {
	PLL_CONN = 0, /* MNOC */
	PLL_UP,
	PLL_VPU,
	PLL_DLA,
	PLL_NUM,
};

/*
 * due to this struct will be used to do data exchange through rpmsg
 * so the struct size can't over than 256 bytes
 * 4 bytes * 14 struct members = 56 bytes
 */
struct apu_power_curr_info {
	int buck_volt[BUCK_NUM];
	int buck_opp[BUCK_NUM];
	int pll_freq[PLL_NUM];
	int pll_opp[PLL_NUM];
};

struct device_opp_limit {
	int32_t vpu_max: 6,
		vpu_min: 6,
		dla_max: 6,
		dla_min: 6,
		lmt_type: 8; /* limit reason */
};

struct apu_power_opp_lmt_info {
	uint32_t opp_lmt_reg;
	struct device_opp_limit dev_opp_lmt;
};

enum apu_power_func_id {
	APUPWR_FUNC_PWR_OFF = 0,
	APUPWR_FUNC_PWR_ON,
	APUPWR_FUNC_OPP_LIMIT_HAL,
	APUPWR_FUNC_OPP_LIMIT_DBG,
	APUPWR_FUNC_DUMP_REG,
	APUPWR_FUNC_DRV_CFG, /* 5 */
	APUPWR_FUNC_IPI_TEST,	// test for wakeup apu through ipi flow
	APUPWR_FUNC_ARE_DUMP1, /* 7 */
	APUPWR_FUNC_ARE_DUMP2,
	APUPWR_FUNC_BOOT_HOST,	// to support multi-user
	APUPWR_FUNC_MAX_ID,
};

struct aputop_func_param {
	enum apu_power_func_id func_id;
	int param1;
	int param2;
	int param3;
	int param4;
};

struct apupwr_plat_data {
	const char *plat_name;
	int (*plat_aputop_on)(struct device *dev);
	int (*plat_aputop_off)(struct device *dev);
	int (*plat_aputop_pb)(struct platform_device *pdev);
	int (*plat_aputop_rm)(struct platform_device *pdev);
	int (*plat_aputop_func)(struct platform_device *pdev,
				enum apu_power_func_id func_id,
				struct aputop_func_param *aputop);
	int (*plat_rpmsg_callback)(struct rpmsg_device *rpdev,
				   int cmd, void *data, int len,
				   void *priv, u32 src);

	void (*plat_apu_thermal_timer_func)(struct timer_list *t);
};

extern const struct apupwr_plat_data *pwr_data; // john todo: remove it
extern const struct apupwr_plat_data mt8188_plat_data; // john todo: remove it

/* john: save all need member in this struct */
struct apu_power {
	struct device *dev;

	const struct apupwr_plat_data *plat_data;

	/* reg */
	void __iomem *regs[APUPW_MAX_REGS];
	unsigned int phy_addr[APUPW_MAX_REGS];

	/* power ipi */
	struct rpmsg_driver tx_rpmsg_driver;
	struct rpmsg_device *tx_rpmsg_device;

	/* thermal */
	const char *tz_name;
	struct work_struct thermal_work;
	struct timer_list thermal_timer;

	/* debug */
	struct dentry *dbg_root;
	struct apu_power_curr_info curr_info;
	struct apu_power_opp_lmt_info opp_lmt_tbl[CLUSTER_NUM];
};

/* request send from AP to uP */
enum apupwr_rpmsg_cmd {
	APUPWR_DEV_CTL,
	APUPWR_DEV_SET_OPP,
	APUPWR_DUMP_OPP_TBL,
	APUPWR_DUMP_OPP_TBL2,
	APUPWR_CURR_STATUS,
	APUPWR_PWR_PROFILING,
	APUPWR_CLK_SET_RATE,
	APUPWR_BUK_SET_VOLT,
	APUPWR_ARE_DBG,
	APUPWR_DPIDLE_SKIP,
	APUPWR_RPMSG_CMD_MAX,
};

/* power cmd format (from AP to uP) */
struct apupwr_rpmsg_data {
	enum apupwr_rpmsg_cmd cmd;
	int data0;
	int data1;
	int data2;
	int data3;
};

/* send a apu_power_rpmsg message to remote side */
int apu_power_tx_send(struct apu_power *apupwr,
		      struct apupwr_rpmsg_data *rpmsg_data,
		      int timeout);

void test_ipi_wakeup_apu(struct apu_power *apupwr);
enum apupwr_rpmsg_cmd get_curr_rpmsg_cmd(struct apu_power *apupwr);
int apu_power_ipi_init(struct apu_power *apupwr);
void apu_power_ipi_exit(struct apu_power *apupwr);


#if IS_ENABLED(CONFIG_MTK_APUSYS_DEBUG)
void apu_power_debugfs_init(struct apu_power *apupwr);
void apu_power_debugfs_exit(void);
#else
static inline void apu_power_debugfs_init(struct apu_power *apupwr) { }
static inline void apu_power_debugfs_exit(void) { }
#endif
#endif
