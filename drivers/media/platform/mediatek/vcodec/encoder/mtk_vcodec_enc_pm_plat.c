// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2024 MediaTek Inc.
 */
#include <linux/delay.h>
#include <linux/clk.h>
#include <linux/of.h>
#include <linux/pm_opp.h>
#include <linux/regulator/consumer.h>
#include <soc/mediatek/mmdvfs_v3.h>

#include "mtk-interconnect.h"
#include "mtk_vcodec_enc_drv.h"
#include "mtk_vcodec_enc_dvfs.h"

#define VENC_BW_DEBUG			0

#define BW_FACTOR_DENOMINATOR		1000000
#define MTK_VENC_LARB_NUM		10
#define VENC_BW_MON_CTRL		0x2c
#define VENC_BW_SET_DONE		0x74
#define VENC_HFRP_HW_BW_0		0xa74
#define VENC_HFRP_HW_BW_SRT		0xad8
#define VENC_HFRP_HW_BW_NUM		8

#define MIN_BW(a, b)  ({ \
	typeof(a) _a = (a); \
	typeof(b) _b = (b); \
	 _a < _b ? _a : _b; })

static void mtk_venc_set_opp(struct mtk_vcodec_enc_dev *dev, unsigned long freq)
{
	int ret = 0;
	struct dev_pm_opp *opp;
	int volt = 0;
	unsigned long freq_64 = freq;
	struct mtk_vcodec_enc_dvfs *venc_dvfs = &dev->venc_dvfs;

	opp = dev_pm_opp_find_freq_ceil(&dev->plat_dev->dev, &freq_64);
	volt = dev_pm_opp_get_voltage(opp);
	dev_pm_opp_put(opp);

	if (venc_dvfs->venc_mmdvfs_clk) {
		ret = clk_set_rate(venc_dvfs->venc_mmdvfs_clk, freq_64);
		if (ret)
			dev_err(&dev->plat_dev->dev, "%s: failed to set rate %lu\n",
				__func__, freq_64);
		dev_dbg(&dev->plat_dev->dev, "%s: freq %lu, find_freq %lu\n",
			__func__, freq, freq_64);
	} else if (venc_dvfs->venc_reg) {
		ret = regulator_set_voltage(venc_dvfs->venc_reg, volt, INT_MAX);
		if (ret)
			dev_err(&dev->plat_dev->dev, "failed to set voltage %d\n", volt);
		dev_dbg(&dev->plat_dev->dev, "%s: freq %lu, find_freq %lu\n",
			__func__, freq, freq_64);
	}
}

void mtk_venc_prepare_dvfs(struct mtk_vcodec_enc_dev *dev)
{
	int ret;
	unsigned long freq = 0;
	int i = 0;
	struct dev_pm_opp *opp;
	struct mtk_vcodec_enc_dvfs *venc_dvfs = &dev->venc_dvfs;

	INIT_LIST_HEAD(&venc_dvfs->venc_dvfs_inst_list);

	ret = dev_pm_opp_of_add_table(&dev->plat_dev->dev);
	if (ret < 0) {
		venc_dvfs->venc_reg = NULL;
		dev_err(&dev->plat_dev->dev, "%s: no venc opp table found\n", __func__);
		return;
	}

	venc_dvfs->venc_reg = devm_regulator_get_optional(&dev->plat_dev->dev,
							  "mmdvfs-dvfsrc-vcore");
	if (IS_ERR_OR_NULL(venc_dvfs->venc_reg)) {
		dev_info(&dev->plat_dev->dev, "%s: no venc regulator found\n", __func__);
		venc_dvfs->venc_reg = NULL;
		venc_dvfs->venc_mmdvfs_clk = devm_clk_get(&dev->plat_dev->dev, "mmdvfs_clk");
		if (IS_ERR_OR_NULL(venc_dvfs->venc_mmdvfs_clk)) {
			dev_err(&dev->plat_dev->dev, "%s: no venc mmdvfs_clk found\n", __func__);
			venc_dvfs->venc_mmdvfs_clk = NULL;
			return;
		}
		dev_info(&dev->plat_dev->dev, "%s: get venc mmdvfs_clk successfully\n", __func__);
	} else {
		dev_info(&dev->plat_dev->dev, "%s: get venc regulator successfully\n", __func__);
	}


	venc_dvfs->venc_freq_cnt = dev_pm_opp_get_opp_count(&dev->plat_dev->dev);
	while (!IS_ERR(opp = dev_pm_opp_find_freq_ceil(&dev->plat_dev->dev, &freq))) {
		venc_dvfs->venc_freqs[i] = freq;
		dev_info(&dev->plat_dev->dev, "%s: get venc_freqs: %lu MHz\n",
			 __func__, venc_dvfs->venc_freqs[i]);
		freq++;
		i++;
		dev_pm_opp_put(opp);
	}

	mtk_venc_dvfs_tbl_init(dev);
}

void mtk_venc_unprepare_dvfs(struct mtk_vcodec_enc_dev *dev)
{
	mtk_venc_dvfs_tbl_deinit(dev);
}

void mtk_venc_prepare_emi_bw(struct mtk_vcodec_enc_dev *dev)
{
	int i, ret;
	struct mtk_vcodec_enc_dvfs *venc_dvfs = &dev->venc_dvfs;
	const char *path_strs[MTK_VENC_LARB_NUM];

	if (!venc_dvfs->venc_larb_cnt)
		return;

	for (i = 0; i < MTK_VENC_LARB_NUM; i++)
		venc_dvfs->venc_qos_req[i] = NULL;

	ret = of_property_read_string_array(dev->plat_dev->dev.of_node,
					    "interconnect-names",
					    path_strs, venc_dvfs->venc_larb_cnt);
	if (ret < 0) {
		dev_info(&dev->plat_dev->dev, "%s: cannot get interconnect, skip\n", __func__);
		return;
	} else if (ret != venc_dvfs->venc_larb_cnt) {
		dev_info(&dev->plat_dev->dev, "%s: interconnect count not match %u %d\n",
			 __func__, venc_dvfs->venc_larb_cnt, ret);
	}

	for (i = 0; i < venc_dvfs->venc_larb_cnt; i++) {
		venc_dvfs->venc_qos_req[i] = of_mtk_icc_get(&dev->plat_dev->dev, path_strs[i]);
		dev_info(&dev->plat_dev->dev, "%s: venc_qos_req %p\n",
			 __func__, venc_dvfs->venc_qos_req[i]);
	}
}

void mtk_venc_dvfs_begin_inst(struct mtk_vcodec_enc_ctx *ctx)
{
	struct mtk_vcodec_enc_dev *dev = ctx->dev;
	struct mtk_vcodec_enc_dvfs *venc_dvfs = &dev->venc_dvfs;

	if (!venc_dvfs->venc_reg && !venc_dvfs->venc_mmdvfs_clk)
		return;

	if (mtk_venc_need_update(ctx)) {
		mtk_venc_update_freq(dev);
		dev_dbg(&dev->plat_dev->dev, "%s: freq %u\n",
			__func__, venc_dvfs->venc_dvfs_params.target_freq);
		mtk_venc_set_opp(dev, venc_dvfs->venc_dvfs_params.target_freq);
	}
}

void mtk_venc_dvfs_end_inst(struct mtk_vcodec_enc_ctx *ctx)
{
	struct mtk_vcodec_enc_dev *dev = ctx->dev;
	struct mtk_vcodec_enc_dvfs *venc_dvfs = &dev->venc_dvfs;

	if (!venc_dvfs->venc_reg && !venc_dvfs->venc_mmdvfs_clk)
		return;

	if (mtk_venc_remove_update(ctx)) {
		mtk_venc_update_freq(dev);
		dev_dbg(&dev->plat_dev->dev, "%s: freq %u\n",
			__func__, venc_dvfs->venc_dvfs_params.target_freq);
		mtk_venc_set_opp(dev, venc_dvfs->venc_dvfs_params.target_freq);
	}
}

void mtk_venc_pmqos_begin_inst(struct mtk_vcodec_enc_ctx *ctx)
{
	int i;
	struct mtk_vcodec_enc_dvfs *venc_dvfs = &ctx->dev->venc_dvfs;
	unsigned int bw_factor = venc_dvfs->venc_dvfs_params.target_bw_factor;
	unsigned int r_bw = 0, w_bw = 0, total_r = 0, total_w = 0;
	unsigned int larb_bw_r, larb_bw_w;

	if (!venc_dvfs->venc_reg && !venc_dvfs->venc_mmdvfs_clk)
		return;

	for (i = 0; i < venc_dvfs->venc_larb_cnt; i++) {
		larb_bw_r = venc_dvfs->venc_larb_bw[i].larb_base_bw_r;
		larb_bw_w = venc_dvfs->venc_larb_bw[i].larb_base_bw_w;
		r_bw = larb_bw_r * bw_factor / BW_FACTOR_DENOMINATOR;
		w_bw = larb_bw_w * bw_factor / BW_FACTOR_DENOMINATOR;

		venc_dvfs->venc_larb_bw[i].target_bw = r_bw + w_bw;

		venc_dvfs->venc_pc_bw[i].target_bw_r = MIN_BW((r_bw * 10 / 7) >> 4, 1023);
		venc_dvfs->venc_pc_bw[i].target_bw_w = MIN_BW((w_bw * 10 / 7) >> 4, 1023);
		total_r += r_bw;
		total_w += w_bw;
	}
	venc_dvfs->venc_pc_bw[i].target_bw_r = MIN_BW((total_r * 137 / 100) >> 6, 1023);
	venc_dvfs->venc_pc_bw[i].target_bw_w = MIN_BW((total_w * 137 / 100) >> 6, 1023);
}

void mtk_venc_pmqos_end_inst(struct mtk_vcodec_enc_ctx *ctx)
{
	int i;
	struct mtk_vcodec_enc_dvfs *venc_dvfs = &ctx->dev->venc_dvfs;
	unsigned int bw_factor = venc_dvfs->venc_dvfs_params.target_bw_factor;
	unsigned int target_bw = 0;
	unsigned int r_bw = 0, w_bw = 0;
	unsigned int larb_bw_r, larb_bw_w;

	if (!venc_dvfs->venc_reg && !venc_dvfs->venc_mmdvfs_clk)
		return;

	for (i = 0; i < venc_dvfs->venc_larb_cnt; i++) {
		larb_bw_r = venc_dvfs->venc_larb_bw[i].larb_base_bw_r;
		larb_bw_w = venc_dvfs->venc_larb_bw[i].larb_base_bw_w;
		r_bw = larb_bw_r * bw_factor / BW_FACTOR_DENOMINATOR;
		w_bw = larb_bw_w * bw_factor / BW_FACTOR_DENOMINATOR;

		venc_dvfs->venc_larb_bw[i].target_bw = r_bw + w_bw;

		/* check no more instances */
		if (list_empty(&venc_dvfs->venc_dvfs_inst_list))
			venc_dvfs->venc_larb_bw[i].target_bw = 0;

		target_bw = venc_dvfs->venc_larb_bw[i].target_bw;
		mtk_icc_set_bw(venc_dvfs->venc_qos_req[i], MBps_to_icc(target_bw), 0);
	}
}

void mtk_venc_pmqos_begin_frame(struct mtk_vcodec_enc_ctx *ctx)
{
	int i, ret, timeout = 0;
	struct mtk_vcodec_enc_dev *dev = ctx->dev;
	struct mtk_vcodec_enc_dvfs *venc_dvfs = &dev->venc_dvfs;
	void __iomem *venc_pc_ctrl = dev->venc_gcon + VENC_BW_MON_CTRL;
	void __iomem *venc_pc_state = dev->venc_gcon + VENC_BW_SET_DONE;
	void __iomem *venc_pc_init;
	unsigned int tartget_bw;

#if VENC_BW_DEBUG
	unsigned int mmpc_value;
	unsigned int mmpc_reg_begin = VENC_HFRP_HW_BW_0;
#endif

	if (!venc_dvfs->venc_reg && !venc_dvfs->venc_mmdvfs_clk)
		return;

	for (i = 0; i < venc_dvfs->venc_larb_cnt; i++) {
		tartget_bw = venc_dvfs->venc_larb_bw[i].target_bw;
		mtk_icc_set_bw(venc_dvfs->venc_qos_req[i], MBps_to_icc(tartget_bw), 0);

		venc_pc_init = dev->venc_gcon + venc_dvfs->venc_pc_bw[i].reg_offset;
		dev_dbg(&dev->plat_dev->dev, "%s: pc target bw: w: %d, r: %d, state: %x\n",
			__func__,
			venc_dvfs->venc_pc_bw[i].target_bw_w,
			venc_dvfs->venc_pc_bw[i].target_bw_r,
			readl(venc_pc_state));
		writel(((venc_dvfs->venc_pc_bw[i].target_bw_w << 16) +
			venc_dvfs->venc_pc_bw[i].target_bw_r),
			venc_pc_init);
	}

	venc_pc_init = dev->venc_gcon + venc_dvfs->venc_pc_bw[i].reg_offset;
	dev_dbg(&dev->plat_dev->dev, "%s: pc total bw: w: %d, r: %d\n",
		__func__,
		venc_dvfs->venc_pc_bw[i].target_bw_w,
		venc_dvfs->venc_pc_bw[i].target_bw_r);
	writel(venc_dvfs->venc_pc_bw[i].target_bw_w +
	       venc_dvfs->venc_pc_bw[i].target_bw_r, venc_pc_init);
	writel(0x1, venc_pc_ctrl);
	writel(0xB, venc_pc_ctrl);
	udelay(5);
	ret = readl(venc_pc_state);
	while ((ret & 0xf) <= 1) {
		udelay(5);
		timeout++;
		if (timeout > 10) {
			dev_err(&dev->plat_dev->dev, "%s: polling HW BW timeout\n", __func__);
			dev_err(&dev->plat_dev->dev, "%s: state: %d, ctrl: %d, init: %x\n",
				__func__,
				ret & 0xf,
				readl(venc_pc_ctrl),
				readl(venc_pc_init));
			break;
		}
		ret = readl(venc_pc_state);
	}
	if (timeout > 10)
		dev_err(&dev->plat_dev->dev, "%s: mmpc state failed\n", __func__);
	else
		dev_dbg(&dev->plat_dev->dev, "%s: state: %d, ctrl: %d, init: %d\n",
			__func__, ret & 0xf, readl(venc_pc_ctrl), readl(venc_pc_init));

#if VENC_BW_DEBUG
	dev_err(&dev->plat_dev->dev, "%s: dump venc mmpc state\n", __func__);
	for (i = 0; i < VENC_HFRP_HW_BW_NUM; i++) {
		mmpc_value = readl(dev->venc_mmpc + (mmpc_reg_begin + 4 * i));
		dev_err(&dev->plat_dev->dev, "%s: [VENC]: BW%d: %d BW%d: %d BW%d: %d\n",
			__func__,
			i * 3 + 2, ((mmpc_value & 0x3ff00000) >> 20),
			i * 3 + 1, ((mmpc_value & 0xffc00) >> 10),
			i * 3, (mmpc_value & 0x3ff));
	}
	mmpc_value = readl(dev->venc_mmpc + VENC_HFRP_HW_BW_SRT);
	dev_err(&dev->plat_dev->dev, "%s: [VENC]: VENC_SRT_TOTAL: %d\n", __func__, mmpc_value);
#endif
}
