/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#ifndef __MTK_DP_MST_H__
#define __MTK_DP_MST_H__

#include "mtk_dp_common.h"

#if !DP_DRM_COMMON
u8 *mtk_dp_mst_drv_send_remote_i2c_read(struct mtk_drm_dp_mst_branch *mstb,
					struct mtk_drm_dp_mst_port *port);
#endif
void mtk_dp_mst_drv_reset(struct mtk_dp *mtk_dp, struct mtk_drm_dp_mst_topology_mgr *mgr,
			  u8 is_plug);
void mtk_dp_mst_drv_sideband_msg_irq_clear(struct mtk_dp *mtk_dp);
void mtk_dp_mst_drv_sideband_msg_rdy_clear(struct mtk_dp *mtk_dp);
u8 mtk_dp_mst_drv_handle(struct mtk_dp *mtk_dp);
void mtk_dp_mst_main_handle(struct work_struct *data);
void mtk_dp_mst_drv_video_mute_all(struct mtk_dp *mtk_dp);
void mtk_dp_mst_drv_audio_mute_all(struct mtk_dp *mtk_dp);
void mtk_dp_mst_video_disable(struct mtk_dp *mtk_dp);
int mtk_dp_mst_drv_calculate_pbn(struct mtk_dp *mtk_dp,
				 struct drm_display_mode *mode,
	u8 bpp, bool dsc_enable);
u8 mtk_dp_mst_drv_find_vcpi_slots(struct mtk_dp *mtk_dp,
				  int pbn_div, const int pbn_allocating);
void mtk_dp_mst_drv_stop(struct mtk_dp *mtk_dp, struct mtk_drm_dp_mst_topology_mgr *mgr);
void mtk_dp_mst_drv_reset(struct mtk_dp *mtk_dp,
			  struct mtk_drm_dp_mst_topology_mgr *mgr, u8 is_plug);
#endif
