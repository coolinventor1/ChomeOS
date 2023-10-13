/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2022 MediaTek Inc.
 */

#ifndef __MTK_CAM_VB2_DMA_CONTIG_H
#define __MTK_CAM_VB2_DMA_CONTIG_H

#include <linux/dma-buf.h>

void mtk_cam_vb2_sync_for_device(void *buf_priv);
void mtk_cam_vb2_sync_for_cpu(void *buf_priv);

#endif /*__MTK_CAM_VB2_DMA_CONTIG_H*/
