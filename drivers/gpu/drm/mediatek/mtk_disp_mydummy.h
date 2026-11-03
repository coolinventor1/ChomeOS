/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * 練習用：mydummy DDP component 的宣告
 */

#ifndef __MTK_DISP_MYDUMMY_H__
#define __MTK_DISP_MYDUMMY_H__

#include <linux/platform_device.h>

struct cmdq_pkt;

extern struct platform_driver mtk_disp_mydummy_driver;

int mydummy_clk_enable(struct device *dev);
void mydummy_clk_disable(struct device *dev);
void mydummy_config(struct device *dev, unsigned int w, unsigned int h,
		    unsigned int vrefresh, unsigned int bpc,
		    struct cmdq_pkt *cmdq_pkt);
void mydummy_start(struct device *dev);
void mydummy_stop(struct device *dev);

#endif /* __MTK_DISP_MYDUMMY_H__ */
