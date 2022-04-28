/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2015 MediaTek Inc.
 */

#ifndef MTK_MUTEX_H
#define MTK_MUTEX_H

struct regmap;
struct device;
struct mtk_mutex;

enum mtk_mutex_table_index {
	MUTEX_TABLE_IDX_NONE = 0,	/* Invalid engine */

	/* MDP table index */
	MUTEX_TABLE_IDX_MDP_RDMA0,
	MUTEX_TABLE_IDX_MDP_RSZ0,
	MUTEX_TABLE_IDX_MDP_RSZ1,
	MUTEX_TABLE_IDX_MDP_TDSHP0,
	MUTEX_TABLE_IDX_MDP_WROT0,
	MUTEX_TABLE_IDX_MDP_WDMA,
	MUTEX_TABLE_IDX_MDP_AAL0,
	MUTEX_TABLE_IDX_MDP_CCORR0,

	/* DDP table index */
	MUTEX_TABLE_IDX_DDP_DSI0,
	MUTEX_TABLE_IDX_DDP_DSI1,
	MUTEX_TABLE_IDX_DDP_DSI2,
	MUTEX_TABLE_IDX_DDP_DSI3,
	MUTEX_TABLE_IDX_DDP_DPI0,
	MUTEX_TABLE_IDX_DDP_DPI1,
	MUTEX_TABLE_IDX_DDP_DP_INTF0,
	MUTEX_TABLE_IDX_DDP_DP_INTF1,	

	MUTEX_TABLE_IDX_MAX	/* ALWAYS keep at the end */
};

struct mtk_mutex *mtk_mutex_get(struct device *dev);
int mtk_mutex_prepare(struct mtk_mutex *mutex);
void mtk_mutex_add_comp(struct mtk_mutex *mutex,
			enum mtk_ddp_comp_id id);
void mtk_mutex_set_mod(struct mtk_mutex *mutex,
			enum mtk_mutex_table_index idx);
void mtk_mutex_set_sof(struct mtk_mutex *mutex,
			enum mtk_mutex_table_index idx);
void mtk_mutex_enable(struct mtk_mutex *mutex);
void mtk_mutex_enable_by_cmdq(struct mtk_mutex *mutex,
				struct cmdq_pkt *pkt);
void mtk_mutex_disable(struct mtk_mutex *mutex);
void mtk_mutex_remove_comp(struct mtk_mutex *mutex,
			   enum mtk_ddp_comp_id id);
void mtk_mutex_clear_mod(struct mtk_mutex *mutex,
			   enum mtk_mutex_table_index idx);
void mtk_mutex_clear_sof(struct mtk_mutex *mutex);
void mtk_mutex_unprepare(struct mtk_mutex *mutex);
void mtk_mutex_put(struct mtk_mutex *mutex);
void mtk_mutex_acquire(struct mtk_mutex *mutex);
void mtk_mutex_release(struct mtk_mutex *mutex);

#endif /* MTK_MUTEX_H */
