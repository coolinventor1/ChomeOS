/* SPDX-License-Identifier: GPL-2.0 */
/*
* Copyright (c) 2016 MediaTek Inc.
* Author: Tiffany Lin <tiffany.lin@mediatek.com>
*/

#ifndef _MTK_VCODEC_ENC_PM_H_
#define _MTK_VCODEC_ENC_PM_H_

#include "mtk_vcodec_enc_drv.h"

int mtk_vcodec_init_enc_clk(struct mtk_vcodec_enc_dev *dev);
<<<<<<< HEAD   (c188e4 BACKPORT: mseal: wire up mseal syscall)
void mtk_vcodec_enc_pw_on(struct mtk_vcodec_pm *pm);
=======
int mtk_vcodec_enc_pw_on(struct mtk_vcodec_pm *pm);
>>>>>>> BRANCH (39dd7d Linux 6.6.33-rc1)
void mtk_vcodec_enc_pw_off(struct mtk_vcodec_pm *pm);
void mtk_vcodec_enc_clock_on(struct mtk_vcodec_pm *pm);
void mtk_vcodec_enc_clock_off(struct mtk_vcodec_pm *pm);

#endif /* _MTK_VCODEC_ENC_PM_H_ */
