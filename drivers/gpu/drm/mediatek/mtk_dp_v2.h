/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#ifndef __MTK_DP_V2_H__
#define __MTK_DP_V2_H__

#include <drm/drm_atomic_helper.h>
#include "mtk_dp_common.h"

extern const struct drm_encoder_helper_funcs mtk_dp_encoder_helper_funcs;

u32 mtk_dp_read(struct mtk_dp *mtk_dp, u32 offset);
void mtk_dp_write(struct mtk_dp *mtk_dp, u32 offset, u32 val);
void mtk_dp_mask(struct mtk_dp *mtk_dp, u32 offset, u32 val, u32 mask);
void mtk_dp_write_byte(struct mtk_dp *mtk_dp, u32 addr, u8 val, u32 mask);
u32 mtk_dp_phy_read(struct mtk_dp *mtk_dp, u32 offset);
void mtk_dp_phy_write(struct mtk_dp *mtk_dp, u32 offset, u32 val);
void mtk_dp_phy_mask(struct mtk_dp *mtk_dp, u32 offset, u32 val, u32 mask);
void mtk_dp_phy_write_byte(struct mtk_dp *mtk_dp, u32 addr, u8 val, u32 mask);
void mtk_dp_fec_enable(struct mtk_dp *mtk_dp, bool enable);
void mtk_dp_video_enable(struct mtk_dp *mtk_dp, const enum dp_encoder_id encoder_id, bool enable);
void mtk_dp_audio_pg_enable(struct mtk_dp *mtk_dp, const enum dp_encoder_id encoder_id, u8 channel,
			    u8 fs, u8 enable);
void mtk_dp_audio_ch_status_set(struct mtk_dp *mtk_dp, const enum dp_encoder_id encoder_id,
				u8 channel, u8 fs, u8 word_length);
void mtk_dp_audio_set_mdiv(struct mtk_dp *mtk_dp,
			   const enum dp_encoder_id encoder_id, u8 div);
void mtk_dp_audio_sdp_setting(struct mtk_dp *mtk_dp,
			      const enum dp_encoder_id encoder_id, u8 channel);
void mtk_dp_audio_config(struct mtk_dp *mtk_dp, const enum dp_encoder_id encoder_id);
void mtk_dp_audio_mute(struct mtk_dp *mtk_dp, const enum dp_encoder_id encoder_id, bool enable);
void mtk_dp_video_mute(struct mtk_dp *mtk_dp, const enum dp_encoder_id encoder_id, bool enable);
u8 mtk_dp_color_get_bpp(u8 color_format, u8 color_depth);
void mtk_dp_encoder_reset(struct mtk_dp *mtk_dp, const enum dp_encoder_id encoder_id);
u32 mtk_dp_dsc_cal_clock(struct drm_display_mode *mode);
void mtk_dp_sdp_path_reset(struct mtk_dp *mtk_dp, const enum dp_encoder_id encoder_id);
bool mtk_dp_parse_audio_cap(struct mtk_dp *mtk_dp, struct mtk_dp_audio_cfg *cfg);
void mtk_dp_audio_info(struct mtk_dp *mtk_dp, const enum dp_encoder_id encoder_id,
		       int *ch, int *fs, int *len);
u64 mtk_dp_get_system_time(void);
u64 mtk_dp_get_time_diff(u64 pre_time);
u32 mtk_dp_read(struct mtk_dp *mtk_dp, u32 offset);
int mtk_dp_update_bits(struct mtk_dp *mtk_dp, u32 offset, u32 val, u32 mask);
void mtk_dp_hdcp_update_value(struct mtk_dp *mtk_dp, u32 value);
void mtk_dp_audio_update_plugged_status(struct mtk_dp *mtk_dp, bool video_enable);
void mtk_dp_hdcp_enable(struct mtk_dp *mtk_dp);
void mtk_dp_dsc_check_prepare(struct mtk_dp *mtk_dp, const enum dp_encoder_id encoder_id);

static inline struct mtk_dp_con *encoder_to_mtk_con(struct drm_encoder *encoder,
						    enum drm_dp_mst_mode dp_mode)
{
	struct drm_connector *connector;
	struct mtk_dp_con *mtk_con = NULL;
	struct drm_device *dev = encoder->dev;
	struct drm_connector_list_iter conn_iter;

	drm_connector_list_iter_begin(dev, &conn_iter);
	drm_for_each_connector_iter(connector, &conn_iter) {
		if (connector && connector->possible_encoders & drm_encoder_mask(encoder)) {
			mtk_con = container_of(connector, struct mtk_dp_con, connector);
			if (mtk_con->encoder == encoder && mtk_con->dp_mode == dp_mode)
				break;
		}
	}
	drm_connector_list_iter_end(&conn_iter);

	if (!mtk_con)
		dev_err(mtk_con->mtk_dp->dev, "fail to find the mtk connector by the encoder");

	return mtk_con;
}

static inline int mtk_dp_con_id(struct mtk_dp *mtk_dp, struct mtk_dp_con *mtk_con)
{
	int i = 0;
	int id = -1;

	for (i = 0; i < ARRAY_SIZE(mtk_dp->mtk_con); i++) {
		if (mtk_dp->mtk_con[i] && mtk_dp->mtk_con[i] == mtk_con) {
			id = i;
			break;
		}
	}

	if (i == ARRAY_SIZE(mtk_dp->mtk_con)) {
		dev_err(mtk_dp->dev, "fail to find connector id by connector!");
		id = -ENODEV;
	}

	return id;
}

static inline int encoder_id_to_con_id(struct mtk_dp *mtk_dp,
				       int encoder_id, enum drm_dp_mst_mode dp_mode)
{
	int i = 0;
	int id = -1;

	for (i = 0; i < ARRAY_SIZE(mtk_dp->mtk_con); i++) {
		if (mtk_dp->mtk_con[i] &&
		    mtk_dp->mtk_con[i]->encoder_id == encoder_id &&
			mtk_dp->mtk_con[i]->dp_mode == dp_mode) {
			id = i;
			break;
		}
	}

	if (i == ARRAY_SIZE(mtk_dp->mtk_con)) {
		dev_err(mtk_dp->dev, "fail to find connector by encoder id!");
		id = -ENODEV;
	}

	return id;
}

#endif
