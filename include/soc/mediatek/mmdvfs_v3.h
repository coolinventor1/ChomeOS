/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2025 MediaTek Inc.
 */

#ifndef _MMDVFS_V3_H_
#define _MMDVFS_V3_H_

#include <dt-bindings/clock/mmdvfs-clk.h>

#include <linux/clk-provider.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>

typedef int (*rc_enable)(const bool enable, const bool wdt);

#define MMDVFS_RST_CLK_NUM	(3)
#define MAX_OPP		(8)

#define mtk_mmdvfs_err(plat_dev, fmt, args...)                                               \
	dev_err(&(plat_dev)->dev, "[mmdvfs err]%s %d: " fmt "\n", __func__, __LINE__, ##args)

#define mtk_mmdvfs_debug(plat_dev, level, fmt, args...)                   \
do {                                                                      \
	if (level)                                                        \
		dev_dbg(&(plat_dev)->dev, "[mmdvfs dbg]%s %d: " fmt "\n", \
			 __func__, __LINE__, ##args);                     \
} while (0)

enum {
	VCP_PWR_USR_MMDVFS_INIT,
	VCP_PWR_USR_MMDVFS_GENPD,
	VCP_PWR_USR_MMDVFS_FORCE,
	VCP_PWR_USR_MMDVFS_VOTE,
	VCP_PWR_USR_MMDVFS_CCU,
	VCP_PWR_USR_MMDVFS_RST,
	VCP_PWR_USR_MMQOS,
	VCP_PWR_USR_CAM,
	VCP_PWR_USR_IMG,
	VCP_PWR_USR_PDA,
	VCP_PWR_USR_SENIF,
	VCP_PWR_USR_VDEC,
	VCP_PWR_USR_VFMT,
	VCP_PWR_USR_SMI,
	VCP_PWR_USR_DISP,
	VCP_PWR_USR_MDP,
	VCP_PWR_USR_MML,
	VCP_PWR_USR_VENC,
	VCP_PWR_USR_JPEGDEC,
	VCP_PWR_USR_JPEGENC,
	VCP_PWR_USR_NUM
};

enum {
	VMM_USR_CAM,
	VMM_USR_IMG,
	VMM_USR_VDE = 1,
	VMM_USR_NUM
};

enum {
	VMM_CEIL_USR_CAM,
	VMM_CEIL_USR_ADB,
	VMM_CEIL_USR_NUM
};

enum {
	VCORE_CEIL_USR_VCORE,
	VCORE_CEIL_USR_ADB,
	VCORE_CEIL_USR_NUM
};

/* vcp/.../mmdvfs_public.h */
enum {
	USER_DISP,
	USER_DISP_AP,
	USER_MDP,
	USER_MML,
	USER_MMINFRA,
	USER_VENC,
	USER_VENC_AP,
	USER_VDEC,
	USER_VDEC_AP,
	USER_IMG,
	USER_CAM,
	USER_AOV,
	USER_VCORE,
	USER_VMM,
	USER_NUM
};

struct mtk_mmdvfs_clk {
	const char *name;
	u8 clk_id;
	u8 pwr_id;
	u8 user_id;
	u8 ipi_type;
	u8 spec_type;
	u8 opp;
	u8 freq_num;
	u32 freqs[MAX_OPP];
	struct clk_hw clk_hw;
};

struct mtk_mmdvfs_dev {
	struct platform_device *pdev;

	struct workqueue_struct *vmm_notify_wq;
	struct mtk_vcp_device  *vcp_device;

	rc_enable dpc_fp;
	bool mmdvfs_lp_mode;
	bool mmdvfs_vcp_stop;

	bool mmdvfs_mux_version;

	u32 force_vol;
	u32 force_rc_clk;
	u32 force_single_clk;

	int vcp_pwr_usage[VCP_PWR_USR_NUM];
	struct notifier_block mmdvfs_mmup_notifier;
	struct notifier_block force_on_notifier;
	int dpsw_thr;
	int vmm_ceil_step;

	void __iomem *vcore_check_rg;
	u32 vcore_check_offset;
	u8 vcore_level_count;
	u8 *vcore_level;

	int last_vote_step[PWR_MMDVFS_NUM];
	int last_force_step[PWR_MMDVFS_NUM];
	int last_force_volt[PWR_MMDVFS_NUM];
	int last_test_set_rate[MMDVFS_USER_NUM];
	int last_test_ap_set_opp[MMDVFS_USER_NUM];
	int last_test_ap_set_rate[MMDVFS_USER_NUM];

	bool mmdvfs_free_run;
	bool mmdvfs_init_done;
	bool mmdvfs_restore_step;
	bool mmdvfs_release_step_done;

	int vcp_power;
	int vmm_power;

	u8 mmdvfs_rst_clk_num;
	bool mmdvfs_rst_clk_done;

	phys_addr_t mmdvfs_mmup_iova;
	void *mmdvfs_mmup_va;
	phys_addr_t mmdvfs_vcp_iova;
	void *mmdvfs_vcp_va;
	bool mmdvfs_mmup_sram;
	void __iomem *mmdvfs_mmup_sram_va;

	u8 mmdvfs_pwr_opp[PWR_MMDVFS_NUM];
	struct clk *mmdvfs_pwr_clk[PWR_MMDVFS_NUM];
	struct clk *mmdvfs_rst_clk[MMDVFS_RST_CLK_NUM];

	u8 mmdvfs_clk_num;
	struct mtk_mmdvfs_clk *mtk_mmdvfs_clks;
	bool mmdvfs_vcp_cb_ready;
	int mmdvfs_ipi_status;
	u64 cb_timestamp[3];
	struct device *mmdvfs_v3_dev;

	int vcp_log_level;
	int vmrc_log_level;
	u32 hqa_enable;
};

#if IS_ENABLED(CONFIG_MTK_MMDVFS) && IS_ENABLED(CONFIG_MTK_VCP_RPROC)
int mtk_mmdvfs_enable_vcp(const bool enable, const u8 idx);

int mtk_mmdvfs_force_vcore_notify(const u32 val);
int mtk_mmdvfs_genpd_notify(const u8 idx, const bool enable);
int mtk_mmdvfs_set_avs(const u8 idx, const u32 aging, const u32 fresh);
int mtk_mmdvfs_camsv_dc_enable(const u8 idx, const bool enable);

int mtk_mmdvfs_v3_set_force_step(struct mtk_mmdvfs_dev *mmdvfs_dev, const u16 pwr_idx,
				 const s16 opp, const bool cmd);
int mtk_mmdvfs_v3_set_vote_step(const u16 pwr_idx, const s16 opp, const bool cmd);
int mtk_mmdvfs_fmeter_register_notifier(struct notifier_block *nb);

void mmdvfs_set_lp_mode(bool lp_mode);
void mmdvfs_rc_enable_set_fp(rc_enable fp);

int mmdvfs_set_lp_mode_by_vcp(const bool enable);
int mmdvfs_get_version(void);

int mmdvfs_force_step_by_vcp(const u8 pwr_idx, const s8 opp);
int mmdvfs_force_voltage_by_vcp(const u8 pwr_idx, const s8 opp);
int mmdvfs_force_rc_clock_by_vcp(const u8 pwr_idx, const s8 opp);
int mmdvfs_force_single_clock_by_vcp(const u8 mux_idx, const s8 opp);
int mmdvfs_vote_step_by_vcp(const u8 pwr_idx, const s8 opp);

int mmdvfs_mux_set_opp(const char *name, unsigned long rate);
#else
static inline int mtk_mmdvfs_enable_vcp(const bool enable, const u8 idx) { return 0; }

static inline int mtk_mmdvfs_force_vcore_notify(const u32 val) { return 0; }
static inline int mtk_mmdvfs_genpd_notify(const u8 idx, const bool enable) { return 0; }
static inline int mtk_mmdvfs_set_avs(const u8 idx, const u32 aging, const u32 fresh) { return 0; }
static inline int mtk_mmdvfs_camsv_dc_enable(const u8 idx, const bool enable) { return 0; }

static inline
int mtk_mmdvfs_v3_set_force_step(struct mtk_mmdvfs_dev *mmdvfs_dev, const u16 pwr_idx,
				 const s16 opp, const bool cmd)
{
	return 0;
}

static inline
int mtk_mmdvfs_v3_set_vote_step(const u16 pwr_idx, const s16 opp, const bool cmd) { return 0; }

static inline int mtk_mmdvfs_fmeter_register_notifier(struct notifier_block *nb) { return 0; }

#if IS_ENABLED(CONFIG_MTK_MMDVFS)
void mmdvfs_set_lp_mode(bool lp_mode);
#else
static inline void mmdvfs_set_lp_mode(bool lp_mode) { return; }
#endif
static inline void mmdvfs_rc_enable_set_fp(rc_enable fp) { return; }

static inline int mmdvfs_set_lp_mode_by_vcp(const bool enable) { return 0; }
static inline int mmdvfs_get_version(void) { return 0; }
static inline int mmdvfs_force_step_by_vcp(const u8 pwr_idx, const s8 opp) { return 0; }
static inline int mmdvfs_force_voltage_by_vcp(const u8 pwr_idx, const s8 opp) { return 0; }
static inline int mmdvfs_force_rc_clock_by_vcp(const u8 pwr_idx, const s8 opp) { return 0; }
static inline int mmdvfs_force_single_clock_by_vcp(const u8 mux_idx, const s8 opp) { return 0; }
static inline int mmdvfs_vote_step_by_vcp(const u8 pwr_idx, const s8 opp) { return 0; }
static inline int mmdvfs_mux_set_opp(const char *name, unsigned long rate) { return 0; }
#endif

static inline struct mtk_mmdvfs_dev *mtk_mmdvfs_get_drv_data(void)
{
	struct device_node *np;
	struct platform_device *pdev;

	np = of_find_node_by_name(NULL, "mmdvfs-mux");
	if (!np) {
		pr_err("can't get mmdvfs mux node\n");
		return NULL;
	}

	pdev = of_find_device_by_node(np);
	of_node_put(np);
	if (!pdev) {
		pr_err("can't get mmdvfs mux device\n");
		return NULL;
	}

	return platform_get_drvdata(pdev);
}

#endif /* MTK_MMDVFS_V3_H */
