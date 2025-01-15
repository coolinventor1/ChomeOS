/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2025 MediaTek Inc.
 * Author: Yunfei Dong <yunfei.dong@mediatek.com>
 */

#ifndef _MTK_VMM_SUBSYS_H_
#define _MTK_VMM_SUBSYS_H_

#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/kthread.h>
#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/of_platform.h>
#include <linux/pm_domain.h>
#include <linux/pm_runtime.h>
#include <linux/regmap.h>

#include "vcp_status.h"

enum mtk_vmm_pd_id {
	MTK_VMM_PD_VDE0,
	MTK_VMM_PD_VDE1,
	MTK_VMM_PD_VDE_VCORE0,
	MTK_VMM_PD_MAX
};

enum mtk_vmm_user_id {
	MTK_VMM_USER_VDEC,
	MTK_VMM_USER_MAX
};

#define mtk_vmm_dbg(fmt, args...) \
	pr_err("[vmm] %s(%d): " fmt "\n", __func__, __LINE__, ##args)

#define mtk_vmm_err(fmt, args...) \
	pr_err("[vmm] err %s(%d): " fmt "\n", __func__, __LINE__, ##args)

#define HW_CCF_AP_VOTER_BIT         (1)
#define HW_CCF_BACKUP2_DONE         (0x144c)
#define HW_CCF_XPU0_BACKUP2_SET     (0x238)
#define HW_CCF_BACKUP2_SET_STATUS   (0x148c)
#define HW_CCF_XPU0_BACKUP2_CLR     (0x23c)
#define HW_CCF_BACKUP2_CLR_STATUS   (0x1490)
#define HW_CCF_BACKUP2_ENABLE       (0x1440)
#define HW_CCF_BACKUP2_STATUS       (0x1444)
#define HW_CCF_BACKUP2_STATUS_DBG   (0x1448)

struct mtk_vmm_user_dev {
	struct mtk_vmm_main_dev *main_dev;

	struct notifier_block pd_nb;

	u32                   pd_id;
	u32                   user_id;
	u32                   num_domains;
	struct regmap         *hwccf_regmap;
	struct device         **virt_dev;
	struct device         *dev;
};

struct mtk_vmm_main_dev {
	void *subsys_dev[MTK_VMM_PD_MAX];

	struct platform_device *plat_dev;

	struct mutex            ctrl_mutex;
	int                     vmm_user_counter;

	bool                    vcp_is_alive;
	atomic_t		mtcmos_status;
	bool			need_update;

	struct regmap          *hwccf_regmap;
	struct notifier_block  vcp_nb;
};

void vmm_locked_hwccf_ctrl(struct mtk_vmm_main_dev *main_dev, bool enable,
				  unsigned int vote_bit);

#endif /* _MTK_VMM_SUBSYS_H_ */
