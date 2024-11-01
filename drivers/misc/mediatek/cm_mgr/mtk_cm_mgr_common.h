/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2023 MediaTek Inc.
 */

#ifndef __MTK_CM_MGR_H__
#define __MTK_CM_MGR_H__

#include <linux/kernel.h>

enum {
	CM_MGR_ARCH_V1,
	CM_MGR_ARCH_V1P,
};

struct mtk_cm_mgr {
	struct device *dev;
	int num_perf;
	int idx;
	void __iomem *base;
	int *buf;
};

struct tracepoints_table {
	const char *name;
	void *func;
	struct tracepoint *tp;
	bool registered;
};

#if !IS_ENABLED(CONFIG_MTK_CM_IPI)
struct cm_mgr_data {
	unsigned int cmd;
	unsigned int arg;
};
#endif /* CONFIG_MTK_CM_IPI */

struct cm_mgr_hook {
	u32 (*cm_mgr_get_perfs)(int enable);
	void (*cm_mgr_perf_set_force_status)(int enable);
	void (*check_cm_mgr_status)(unsigned int cluster, unsigned int freq,
				    unsigned int idx);
	void (*cm_mgr_perf_platform_set_status)(int enable);
	void (*cm_mgr_perf_set_status)(int enable);
	int (*cm_mgr_to_sspm_command) (unsigned int, unsigned int);
};

struct cm_mgr_common_data {
	struct device *dev;
	void __iomem *cm_mgr_base;
	unsigned int cm_work_flag;
	int cm_mgr_blank_status;
	int *cm_mgr_buf;
	int cm_mgr_cpu_to_dram_opp;
	int *cm_mgr_cpu_opp_to_dram;
	int cm_mgr_cpu_opp_size;
	int cm_mgr_emi_demand_check;
	int cm_mgr_disable_fb;
	int cm_mgr_dram_opp_base;
	int cm_mgr_dram_opp_ceiling;
	int cm_mgr_dram_opp_floor;
	int cm_mgr_loading_enable;
	int cm_mgr_loading_level;
	int cm_mgr_num_array;
	int cm_mgr_num_perf;
	int debounce_times_perf_down;
	int debounce_times_perf_force_down;
	int debounce_times_perf_down_local;
	int debounce_times_perf_down_force_local;
	int debounce_times_reset_adb;
	unsigned int cm_hint;
	unsigned int cm_mgr_sspm_version;
	unsigned int cm_perf_mode_enable;
	unsigned int cm_perf_mode_ceiling_opp;
	unsigned int cm_perf_mode_thd;
	unsigned int *cpu_power_ratio_down;
	unsigned int *cpu_power_ratio_up;
	unsigned int *vcore_power_ratio_down;
	unsigned int *vcore_power_ratio_up;
	unsigned int *debounce_times_down_adb;
	unsigned int *debounce_times_up_adb;
	struct cm_mgr_hook hk;
	struct delayed_work cm_mgr_work;
	struct icc_path *cm_mgr_bw_path;
	struct kobject *cm_mgr_kobj;
	struct platform_device *cm_mgr_pdev;
};

struct cm_mgr_cp_data {
	int cm_mgr_arch;
	int cm_mgr_cpu_map_dram_enable;
	int cm_mgr_enable;
	int cm_mgr_use_bcpu_weight;
	int cm_mgr_use_cpu_to_dram_map;
	int cm_mgr_use_cpu_to_dram_map_new;
	int cpu_power_bcpu_weight_max;
	int cpu_power_bcpu_weight_min;
	int cpu_power_bbcpu_weight_max;
	int cpu_power_bbcpu_weight_min;
};

#if !IS_ENABLED(CONFIG_MTK_CM_IPI)
#define CM_MGR_D_LEN (2)
#define IPI_CM_MGR_INIT 0
#define IPI_CM_MGR_ENABLE 1
#define IPI_CM_MGR_OPP_ENABLE 2
#define IPI_CM_MGR_SSPM_ENABLE 3
#define IPI_CM_MGR_BLANK 4
#define IPI_CM_MGR_DISABLE_FB 5
#define IPI_CM_MGR_DRAM_TYPE 6
#define IPI_CM_MGR_CPU_POWER_RATIO_UP 7
#define IPI_CM_MGR_CPU_POWER_RATIO_DOWN 8
#define IPI_CM_MGR_VCORE_POWER_RATIO_UP 9
#define IPI_CM_MGR_VCORE_POWER_RATIO_DOWN 10
#define IPI_CM_MGR_DEBOUNCE_UP 11
#define IPI_CM_MGR_DEBOUNCE_DOWN 12
#define IPI_CM_MGR_DEBOUNCE_TIMES_RESET_ADB 16
#define IPI_CM_MGR_DRAM_LEVEL 17
#define IPI_CM_MGR_LIGHT_LOAD_CPS 18
#define IPI_CM_MGR_LOADING_ENABLE 19
#define IPI_CM_MGR_LOADING_LEVEL 20
#define IPI_CM_MGR_EMI_DEMAND_CHECK 21
#define IPI_CM_MGR_OPP_FREQ_SET 22
#define IPI_CM_MGR_OPP_VOLT_SET 23
#define IPI_CM_MGR_BCPU_WEIGHT_MAX_SET 24
#define IPI_CM_MGR_BCPU_WEIGHT_MIN_SET 25
#define IPI_CM_MGR_BBCPU_WEIGHT_MAX_SET 26
#define IPI_CM_MGR_BBCPU_WEIGHT_MIN_SET 27
#endif /* CONFIG_MTK_CM_IPI */

/* common api */
#if !IS_ENABLED(CONFIG_MTK_CM_IPI)
int cm_mgr_to_sspm_command_common(u32 cmd, int val);
#endif /* CONFIG_MTK_CM_IPI */
int get_cm_step_num(void);
void cm_mgr_update_dram_by_cpu_opp(int cpu_opp);
int cm_mgr_check_dts_setting(struct platform_device *pdev);
int cm_mgr_common_init(struct platform_device *pdev);
int cm_mgr_get_enable(void);
void cm_mgr_set_pdev(struct platform_device *pdev);
int cm_mgr_get_num_array(void);
void cm_mgr_set_num_array(int num);
int cm_mgr_get_dram_opp_base(void);
void cm_mgr_set_dram_opp_base(int num);
void cm_mgr_get_sspm_version(void);
int cm_mgr_get_num_perf(void);
void cm_mgr_set_num_perf(int num);
int debounce_times_perf_down_get(void);
int debounce_times_perf_force_down_get(void);
int debounce_times_perf_down_local_get(void);
void debounce_times_perf_down_local_set(int num);
int debounce_times_perf_down_force_local_get(void);
void debounce_times_perf_down_force_local_set(int num);
int cm_mgr_get_blank_status(void);
int cm_mgr_get_disable_fb(void);
void cm_mgr_set_disable_fb(int disable_fb);
struct icc_path *cm_mgr_get_bw_path(void);
struct icc_path *cm_mgr_set_bw_path(struct icc_path *bw_path);
void cm_mgr_perf_set_status(int enable);
void cm_mgr_register_hook(struct cm_mgr_hook *hook);
void cm_mgr_unregister_hook(struct cm_mgr_hook *hook);
void cm_mgr_set_perf_mode_enable(int enable);
int cm_mgr_get_perf_mode_enable(void);
void cm_mgr_set_perf_mode_ceiling_opp(int opp);
int cm_mgr_get_perf_mode_ceiling_opp(void);
void cm_mgr_set_perf_mode_thd(int thd);
int cm_mgr_get_perf_mode_thd(void);

#endif /* __MTK_CM_MGR_H__ */
