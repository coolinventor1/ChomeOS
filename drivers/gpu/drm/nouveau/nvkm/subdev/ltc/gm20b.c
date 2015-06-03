/*
 * Copyright (c) 2015, NVIDIA CORPORATION. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#ifdef __KERNEL__
#include <linux/iommu.h>
#include <nouveau_platform.h>
#endif

#include "priv.h"

/* Algorithm from NVIDIA nvgpu driver */
static int
gm20b_ltc_calc_tags_size(struct gk20a_ltc_priv *priv,
		u32 *compbit_backing_size, u32 *max_comptag_lines)
{
	struct nvkm_ltc_priv *ltc_priv = &priv->priv;
	u64 max_size;
	u32 hw_max_comptag_lines = 0x1ffff;
	u32 cbc_param = nv_rd32(priv, 0x17e280);
	u32 comptags_per_cacheline = cbc_param & 0xffff;
	u32 slices_per_fbp = (cbc_param >> 28) & 0xf;
	u32 cacheline_size = 512 << ((cbc_param >> 24) & 0xf);

	max_size = totalram_pages << PAGE_SHIFT;
	/* one tag line covers 128KB */
	*max_comptag_lines = max_size >> 17;

	if (*max_comptag_lines == 0)
		return -EINVAL;

	if (*max_comptag_lines > hw_max_comptag_lines)
		*max_comptag_lines = hw_max_comptag_lines;

	/* no hyrid fb */
	*compbit_backing_size =
		DIV_ROUND_UP(*max_comptag_lines, comptags_per_cacheline) *
		cacheline_size * slices_per_fbp * ltc_priv->ltc_nr;

	/* aligned to 2KB * ltc_nr */
	*compbit_backing_size += ltc_priv->ltc_nr << 11;

	/* must be a multiple of 64KB */
	*compbit_backing_size = roundup(*compbit_backing_size, 64 * 1024);

	*max_comptag_lines =
		(*compbit_backing_size * comptags_per_cacheline) /
		(cacheline_size * slices_per_fbp * ltc_priv->ltc_nr);

	if (*max_comptag_lines > hw_max_comptag_lines)
		*max_comptag_lines = hw_max_comptag_lines;

	return 0;
}

static int
gm20b_ltc_ctor(struct nvkm_object *parent, struct nvkm_object *engine,
	       struct nvkm_oclass *oclass, void *data, u32 size,
	       struct nvkm_object **pobject)
{
	struct gk20a_ltc_priv *priv;
	struct nvkm_ltc_priv *ltc_priv;
	int ret;

	ret = nvkm_ltc_create(parent, engine, oclass, &priv);
	*pobject = nv_object(priv);
	if (ret)
		return ret;

	priv->calc_tags_size = gm20b_ltc_calc_tags_size;

	ltc_priv = &priv->priv;
	ltc_priv->ltc_nr = nv_rd32(priv, 0x12006c) & 0x1f;
	ltc_priv->lts_nr = nv_rd32(priv, 0x17e280) >> 28;

	ret = gk20a_ltc_init_tag_mem(priv);
	if (ret)
		return ret;

	return 0;
}

struct nvkm_oclass *
gm20b_ltc_oclass = &(struct nvkm_ltc_impl) {
	.base.handle = NV_SUBDEV(LTC, 0x2b),
	.base.ofuncs = &(struct nvkm_ofuncs) {
		.ctor = gm20b_ltc_ctor,
		.dtor = gk20a_ltc_dtor,
		.init = gm107_ltc_init,
		.fini = _nvkm_ltc_fini,
	},
	.intr = gm107_ltc_intr,
	.cbc_clear = gm107_ltc_cbc_clear,
	.cbc_wait = gm107_ltc_cbc_wait,
	.zbc = 16,
	.zbc_clear_color = gm107_ltc_zbc_clear_color,
	.zbc_clear_depth = gm107_ltc_zbc_clear_depth,
}.base;
