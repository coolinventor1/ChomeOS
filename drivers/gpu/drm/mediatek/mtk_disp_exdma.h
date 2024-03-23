/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef __MTK_DISP_EXDMA_H__
#define __MTK_DISP_EXDMA_H__

struct mtk_disp_exdma_cfg {
	unsigned int	pitch;
	unsigned int	addr0;
	unsigned int	width;
	unsigned int	height;
	unsigned int	x;
	unsigned int	y;
	int		fmt;
	int		color_encoding;
};

#endif // __MTK_DISP_EXDMA_H__
