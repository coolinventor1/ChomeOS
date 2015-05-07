/*
* Copyright (c) 2015 MediaTek Inc.
* Author: PC Chen <pc.chen@mediatek.com>
*         Tiffany Lin <tiffany.lin@mediatek.com>
*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License version 2 as
* published by the Free Software Foundation.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*/

#include "mtk_vcodec_drv.h"
#include "mtk_vcodec_util.h"

void __iomem *mtk_vcodec_get_reg_addr(void *data, unsigned int reg_idx)
{
	struct mtk_vcodec_ctx *ctx;

	if (!data || reg_idx > 13)
		return NULL;

	ctx = (struct mtk_vcodec_ctx *)data;

	return ctx->dev->reg_base[reg_idx];
}

int mtk_vcodec_mem_alloc(void *data, struct mtk_vcodec_mem *mem)
{
	unsigned long size;
	struct mtk_vcodec_ctx *ctx;
	struct device *dev;

	if (!data || !mem) {
		mtk_vcodec_err("Null pointer data =%p, mem=%p\n", data, mem);
		return -EINVAL;
	}

	ctx = (struct mtk_vcodec_ctx *)data;
	dev = &ctx->dev->plat_dev->dev;
	size = mem->size;

	mtk_vcodec_debug(2, "[%d]->\n", ctx->idx);

	mem->va = dma_alloc_coherent(dev, size, &mem->pa, GFP_KERNEL);

	if (!mem->va) {
		mtk_vcodec_err("dma_alloc size=%ld fail\n", size);
		return -ENOMEM;
	}

	mtk_vcodec_debug(2, "[%d]  - Va      = %p\n", ctx->idx, mem->va);
	mtk_vcodec_debug(2, "[%d]  - Pa      = 0x%lx\n", ctx->idx,
			 (unsigned long)mem->pa);
	mtk_vcodec_debug(2, "[%d]    Size = 0x%lx\n", ctx->idx, size);

	return 0;
}

int mtk_vcodec_mem_free(void *data, struct mtk_vcodec_mem *mem)
{
	unsigned long size;
	struct mtk_vcodec_ctx *ctx;
	struct device *dev;

	if (!data || !mem)
		return -EINVAL;

	ctx = (struct mtk_vcodec_ctx *)data;
	dev = &ctx->dev->plat_dev->dev;
	size = mem->size;

	mtk_vcodec_debug(2, "[%d]->\n", ctx->idx);

	dma_free_coherent(dev, size, mem->va, mem->pa);
	mem->va = NULL;

	mtk_vcodec_debug(2, "[%d]  - Va      = %p\n", ctx->idx, mem->va);
	mtk_vcodec_debug(2, "[%d]  - Pa      = 0x%lx\n", ctx->idx,
			 (unsigned long)mem->pa);
	mtk_vcodec_debug(2, "[%d]    Size = 0x%lx\n", ctx->idx, size);

	return 0;
}

int mtk_vcodec_get_ctx_id(void *data)
{
	struct mtk_vcodec_ctx *ctx;

	if (!data)
		return -1;

	ctx = (struct mtk_vcodec_ctx *)data;

	return ctx->idx;
}
