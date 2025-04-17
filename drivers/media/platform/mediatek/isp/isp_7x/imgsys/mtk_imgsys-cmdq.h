/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 *
 * Author: Daniel Huang <daniel.huang@mediatek.com>
 *
 */
#ifndef _MTK_IMGSYS_CMDQ_H_
#define _MTK_IMGSYS_CMDQ_H_

#include <linux/platform_device.h>
#include <linux/soc/mediatek/mtk-cmdq.h>
#include "mtk_imgsys-dev.h"

/* Structure to hold command queue callback data */
struct imgsys_cmdq_cb_data {
	struct cmdq_cb_data cmdq_data; /* Command queue data */
	void *data;                    /* Additional data */
};

void imgsys_cmdq_init(struct mtk_imgsys_dev *imgsys_dev);
void imgsys_cmdq_release(struct mtk_imgsys_dev *imgsys_dev);
void imgsys_cmdq_streamon(struct mtk_imgsys_dev *imgsys_dev);
void imgsys_cmdq_streamoff(struct mtk_imgsys_dev *imgsys_dev);
int imgsys_cmdq_sendtask(struct mtk_imgsys_dev *imgsys_dev,
			 struct swfrm_info *frm_info,
			 void (*cmdq_cb)(struct imgsys_cmdq_cb_data data),
			 void (*cmdq_err_cb)(struct imgsys_cmdq_cb_data data,
					     u32 fail_uinfo_idx, bool hw_hang));

#endif /* _MTK_IMGSYS_CMDQ_H_ */
