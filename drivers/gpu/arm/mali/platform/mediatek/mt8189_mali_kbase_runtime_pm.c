// SPDX-License-Identifier: GPL-2.0
// Copyright (c) 2025 Mediatek Inc.

#include "mali_kbase_config_platform.h"
#include "mali_kbase_runtime_pm.h"

#include <linux/nvmem-consumer.h>

/* list of clocks required by GPU */
static const char * const mt8189_gpu_clks[] = {
	"clk_mux",
	"clk_main_parent",
	"clk_sub_parent",
	"subsys_bg3d",
	"clk_pll_src",
};

const struct mtk_hw_config mt8189_hw_config = {
	.num_pm_domains = 2,
	.num_clks = ARRAY_SIZE(mt8189_gpu_clks),
	.clk_names = mt8189_gpu_clks,
	.mfg_compatible_name = "mediatek,mt8189-mfgcfg",
	.reg_mfg_timestamp = 0x130,
	.reg_mfg_qchannel_con = 0xb4,
	.reg_mfg_debug_sel = 0x170,
	.reg_mfg_debug_top = 0x178,
	.top_tsvalueb_en = 0x3,
	.bus_idle_bit = 0x4,
	.vgpu_min_microvolt = 575000,
	.vgpu_max_microvolt = 900000,
	.vsram_gpu_min_microvolt = 750000,
	.vsram_gpu_max_microvolt = 900000,
	.bias_min_microvolt = 0,
	.bias_max_microvolt = 250000,
	.supply_tolerance_microvolt = 125,
	.gpu_freq_min_khz = 390000,
	.gpu_freq_max_khz = 1100000,
	.auto_suspend_delay_ms = 50,
};

struct mtk_platform_context mt8189_platform_context = {
	.manual_mux_reparent = true,
	.config = &mt8189_hw_config,
};

#define MT8189_AVS_EFUSE_CNT 3

/* volt(uv*10)/freq(MHz) to amplify slope */
#define VOLT_INTERPOLATE(freq1, volt1, freq2, volt2, freq) \
			(volt1 + \
			(((volt2 - volt1) * 10) / ((freq2 - freq1) / 1000000) * \
			((freq - freq1) / 1000000) / 10))

/* volt should multiples of 6250uv */
#define VOLT_NORMALIZATION(volt) \
			((volt % 6250) ? (volt - (volt % 6250) + 6250) : volt)

/*
 * GPU opp information
 * idx:  index of current opp in framework opp table (freq high to low)
 * freq: frequency of current opp (Hz)
 * volt: voltage of current opp (uV)
 */
struct gpu_opp_info {
	int idx;
	unsigned long freq;
	unsigned long volt;
};

/* avs table for sign-off opp (freq high to low)  */
static struct gpu_opp_info avs_table[MT8189_AVS_EFUSE_CNT] = {
	{0, 1100000000, 0},
	{0, 700000000, 0},
	{0, 390000000, 0},
};

/* parse avs efuse table from NVMEM framework */
static int avs_parse_efuse(struct kbase_device *kbdev)
{
	struct mtk_platform_context *ctx = kbdev->platform_context;
	const struct mtk_hw_config *cfg = ctx->config;
	int i;
	unsigned long freq, volt;
	struct dev_pm_opp *opp;
	char avs_cell[12];
	u32 avs_val, avs_margin[MT8189_AVS_EFUSE_CNT] = {112500, 81250, 75000};

	for (i = 0; i < MT8189_AVS_EFUSE_CNT; i++) {
		snprintf(avs_cell, sizeof(avs_cell), "avs-bin-%d", i);
		if (nvmem_cell_read_variable_le_u32(kbdev->dev, avs_cell, &avs_val)) {
			dev_info(kbdev->dev, "No %s decteced, using default OPP table\n", avs_cell);
			return -1;
		}

		dev_info(kbdev->dev, "Detected %s: 0x%08X\n", avs_cell, avs_val);

		/*
		 * avs efuse format:
		 * [0:7]:  vgpu * 6250uv
		 * [8:18]: freq * 1MHz
		 */
		freq = ((avs_val >> 8) & 0x7FF) * 1000000;
		volt = (avs_val & 0xFF) * 6250 + avs_margin[i];

		if (freq != avs_table[i].freq) {
			dev_err(kbdev->dev, "%s invalid sign-off freq %ld (expected %ld)\n",
				avs_cell, freq, avs_table[i].freq);
			return -1;
		}

		opp = dev_pm_opp_find_freq_exact(kbdev->dev, freq, true);
		if (IS_ERR_OR_NULL(opp)) {
			dev_err(kbdev->dev, "%s opp not exist in opp framework\n", avs_cell);
			return -1;
		}

		if (volt > dev_pm_opp_get_voltage(opp) ||
			volt < cfg->vgpu_min_microvolt || volt > cfg->vgpu_max_microvolt) {
			dev_err(kbdev->dev, "%s volt %ld over boundary\n", avs_cell, volt);
			return -1;
		}

		dev_pm_opp_put(opp);

		if (i != 0 && volt > avs_table[i-1].volt) {
			dev_err(kbdev->dev, "%s low freq high volt\n", avs_cell);
			return -1;
		}

		avs_table[i].freq = freq;
		avs_table[i].volt = volt;
	}

	return 0;
}

/* do linear interpolate for volt of inner opp */
static int avs_interpolate(struct kbase_device *kbdev)
{
	int i, j, count, err = 0;
	struct dev_pm_opp *opp;
	struct gpu_opp_info *opp_table;
	unsigned long freq, volt;

	count = dev_pm_opp_get_opp_count(kbdev->dev);
	if (count <= 0)
		return -1;

	opp_table = kmalloc_array(count, sizeof(opp_table[0]), GFP_KERNEL);
	if (!opp_table)
		return -ENOMEM;

	/* initialize temp opp table */
	for (i = 0, freq = ULONG_MAX; i < count; i++, freq--) {
		opp = dev_pm_opp_find_freq_floor(kbdev->dev, &freq);
		if (IS_ERR(opp)) {
			err = -1;
			goto skip_avs_bin;
		}

		volt = dev_pm_opp_get_voltage(opp);
		dev_pm_opp_put(opp);

		opp_table[i].idx = i;
		opp_table[i].freq = freq;
		opp_table[i].volt = volt;

		for (j = 0; j < MT8189_AVS_EFUSE_CNT; j++) {
			if (avs_table[j].freq == freq) {
				/* update avs opp index */
				avs_table[j].idx = i;

				/* update sign-off opp volt via avs volt */
				opp_table[i].volt = avs_table[j].volt;

				break;
			}
		}
	}

	/* do interpolation in temp opp table */
	for (i = 1; i < MT8189_AVS_EFUSE_CNT; i++) {
		/* interpolate from small freq opp */
		for (j = avs_table[i].idx-1; j > avs_table[i-1].idx; j--) {
			volt = VOLT_INTERPOLATE(
				avs_table[i].freq, avs_table[i].volt,
				avs_table[i-1].freq, avs_table[i-1].volt,
				opp_table[j].freq);
			volt = VOLT_NORMALIZATION(volt);

			/* avoid high freq low volt */
			if (volt < opp_table[j+1].volt) {
				err = -1;
				goto skip_avs_bin;
			}

			/* update volt of non sign-off opp */
			opp_table[j].volt = volt;
		}
	}

	/* update opp framework with avs interpolated result */
	for (i = 0; i < count; i++)
		dev_pm_opp_adjust_voltage(kbdev->dev, opp_table[i].freq,
			opp_table[i].volt, opp_table[i].volt, opp_table[i].volt);

skip_avs_bin:
	kfree(opp_table);
	return err;
}

static void avs_adjust(struct kbase_device *kbdev)
{
	if (!avs_parse_efuse(kbdev))
		avs_interpolate(kbdev);
}

static void mt8189_voltage_range_check(struct kbase_device *kbdev, unsigned long *volts)
{
	struct mtk_platform_context *ctx = kbdev->platform_context;
	const struct mtk_hw_config *cfg = ctx->config;

	volts[0] = clamp_t(unsigned long, volts[0],
			   cfg->vgpu_min_microvolt,
			   cfg->vgpu_max_microvolt);

	if (kbdev->nr_regulators == 1)
		return;

	if (volts[0] > cfg->vsram_gpu_min_microvolt)
		volts[1] = volts[0];
	else
		volts[1] = cfg->vsram_gpu_min_microvolt;

	volts[1] = clamp_t(unsigned long, volts[1],
			   cfg->vsram_gpu_min_microvolt,
			   cfg->vsram_gpu_max_microvolt);
}

static int platform_init(struct kbase_device *kbdev)
{
	struct mtk_platform_context *ctx = &mt8189_platform_context;
	int err;

	kbdev->platform_context = ctx;

	err = mtk_platform_init(kbdev);
	if (err)
		return err;

#if IS_ENABLED(CONFIG_MALI_DEVFREQ)
	kbdev->devfreq_ops.set_frequency = mtk_set_frequency;
	kbdev->devfreq_ops.voltage_range_check = mt8189_voltage_range_check;
#endif

	avs_adjust(kbdev);

	return 0;
}

struct kbase_platform_funcs_conf mt8189_platform_funcs = {
	.platform_init_func = platform_init,
	.platform_term_func = platform_term
};
