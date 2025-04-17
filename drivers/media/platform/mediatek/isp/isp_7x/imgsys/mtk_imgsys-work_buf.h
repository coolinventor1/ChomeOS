/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 *
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *         Holmes Chiou <holmes.chiou@mediatek.com>
 *
 */

#ifndef _MTK_IMGSYS_HW_H_
#define _MTK_IMGSYS_HW_H_

#include "linux/dma-buf.h"
#include "linux/scatterlist.h"
#include "mtk_header_desc.h"
#include <linux/clk.h>

#define IMGSYS_WORKING_BUF_NUM		32

/**
 * struct mtk_imgsys_hw_working_buf - Represents a hardware working buffer
 * @sd_norm: Pointer to the single node descriptor normalized structure
 * @dbuf: Pointer to the DMA buffer
 * @attach: Pointer to the DMA buffer attachment
 * @sgt: Pointer to the scatter-gather table
 * @scp_daddr: Physical address for SCP (System Control Processor)
 * @isp_daddr: Virtual address for ISP (Image Signal Processor)
 * @list: List head for linking multiple buffers
 *
 * This structure represents a hardware working buffer used in the MediaTek
 * Image System. It includes pointers to various buffer-related structures
 * and addresses, as well as a list head for linking multiple buffers.
 */
struct mtk_imgsys_hw_working_buf {
	struct singlenode_desc_norm *sd_norm;
	struct dma_buf *dbuf;
	struct dma_buf_attachment *attach;
	struct sg_table *sgt;
	dma_addr_t scp_daddr;
	dma_addr_t isp_daddr;
	struct list_head list;
};

/**
 * struct mtk_imgsys_hw_working_buf_list - Represents a list of hardware
 * working buffers
 * 
 * @list: List head for linking multiple buffer lists
 * @lock: Spinlock to protect the list
 *
 * This structure represents a list of hardware working buffers used in the
 * MediaTek Image System. It includes a list head for linking multiple buffer
 * lists and a spinlock to protect the list from concurrent access.
 */
struct mtk_imgsys_hw_working_buf_list {
	struct list_head list;
	spinlock_t lock;
};

#endif /* _MTK_IMGSYS_HW_H_ */

