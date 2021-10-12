// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/clk.h>
#include <linux/err.h>
#include <linux/io.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>
#include <linux/pm_runtime.h>
#include <linux/regmap.h>
#include <linux/slab.h>

#include "apu-core.h"
#include "apu-pwr.h"

static const char *mt8192_apu_clks[CLK_NUM] = {
	[CLK_TOP_DSP_SEL] = "clk_top_dsp_sel",
	[CLK_TOP_DSP1_SEL] = "clk_top_dsp1_sel",
	[CLK_TOP_DSP1_NPUPLL_SEL] = "clk_top_dsp1_npupll_sel",
	[CLK_TOP_DSP2_SEL] = "clk_top_dsp2_sel",
	[CLK_TOP_DSP2_NPUPLL_SEL] = "clk_top_dsp2_npupll_sel",
	[CLK_TOP_DSP5_SEL] = "clk_top_dsp5_sel",
	[CLK_TOP_DSP5_APUPLL_SEL] = "clk_top_dsp5_apupll_sel",
	[CLK_TOP_IPU_IF_SEL] = "clk_top_ipu_if_sel",
	[CLK_CLK26M] = "clk_top_clk26m",
	[CLK_TOP_MAINPLL_D4_D2] = "clk_top_mainpll_d4_d2",
	[CLK_TOP_UNIVPLL_D4_D2] = "clk_top_univpll_d4_d2",
	[CLK_TOP_UNIVPLL_D6_D2] = "clk_top_univpll_d6_d2",
	[CLK_TOP_MMPLL_D6] = "clk_top_mmpll_d6",
	[CLK_TOP_MMPLL_D5] = "clk_top_mmpll_d5",
	[CLK_TOP_MMPLL_D4] = "clk_top_mmpll_d4",
	[CLK_TOP_UNIVPLL_D5] = "clk_top_univpll_d5",
	[CLK_TOP_UNIVPLL_D4] = "clk_top_univpll_d4",
	[CLK_TOP_UNIVPLL_D3] = "clk_top_univpll_d3",
	[CLK_TOP_MAINPLL_D6] = "clk_top_mainpll_d6",
	[CLK_TOP_MAINPLL_D4] = "clk_top_mainpll_d4",
	[CLK_TOP_MAINPLL_D3] = "clk_top_mainpll_d3",
	[CLK_TOP_TVDPLL] = "clk_top_tvdpll_ck",
	[CLK_TOP_APUPLL] = "clk_top_apupll_ck",
	[CLK_TOP_NPUPLL] = "clk_top_npupll_ck",
	[CLK_APMIXED_APUPLL] = "clk_apmixed_apupll_rate",
	[CLK_APMIXED_NPUPLL] = "clk_apmixed_npupll_rate",
};

static const char *mt8195_apu_clks[MT8195_CLK_NUM] = {
	[MT8195_CLK_PLL_APUPLL] = "clk_apupll_apupll",
	[MT8195_CLK_PLL_NPUPLL] = "clk_apupll_npupll",
	[MT8195_CLK_PLL_APUPLL1] = "clk_apupll_apupll1",
	[MT8195_CLK_PLL_APUPLL2] = "clk_apupll_apupll2",
};

/* power reg */
static void apu_power_reg_init(struct device *dev)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	const struct apupwr_plat_reg *plat_regs;
	void __iomem *spare_base;

	spare_base = apupwr->spare_base;
	plat_regs = apupwr->plat_data->plat_regs;

	dev_info(dev, "%s spare_base = 0x%p (0x%x/0x%x/0x%x/0x%x)\n",
		 __func__,
		 spare_base,
		 plat_regs->opp_user,
		 plat_regs->opp_thermal,
		 plat_regs->opp_curr,
		 plat_regs->opp_mask);

	writel(0xffffffff, spare_base + plat_regs->opp_user);
	writel(0xffffffff, spare_base + plat_regs->opp_curr);
	writel(0xffffffff, spare_base + plat_regs->opp_thermal);
}

static int apu_power_regulator_init(struct device *dev)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	int ret;

	apupwr->vvpu_reg_id = devm_regulator_get_optional(dev, "vvpu");
	if (IS_ERR(apupwr->vvpu_reg_id)) {
		ret = PTR_ERR(apupwr->vvpu_reg_id);
		if (ret != -EPROBE_DEFER)
			dev_err(dev, "Failed to get vvpu regulator");

		return ret;
	}

	apupwr->vmdla_reg_id = devm_regulator_get_optional(dev, "vmdla");
	if (IS_ERR(apupwr->vmdla_reg_id)) {
		ret = PTR_ERR(apupwr->vmdla_reg_id);
		if (ret != -EPROBE_DEFER)
			dev_err(dev, "Failed to get vmdla regulator");

		return ret;
	}

	ret = regulator_enable(apupwr->vvpu_reg_id);
	if (ret) {
		dev_err(dev, "enable vvpu failed\n");
		return ret;
	}

	ret = regulator_enable(apupwr->vmdla_reg_id);
	if (ret) {
		dev_err(dev, "Enable vmdla failed\n");
		return ret;
	}

	return ret;
}

static void apu_power_regulator_exit(struct device *dev)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);

	if (apupwr->vvpu_reg_id) {
		if (regulator_disable(apupwr->vvpu_reg_id))
			dev_err(apupwr->dev, "disable vvpu fail\n");
	}

	if (apupwr->vmdla_reg_id) {
		if (regulator_disable(apupwr->vmdla_reg_id))
			dev_err(apupwr->dev, "disable mdla fail\n");
	}
}

static int mt8192_apu_clock_init(struct device *dev)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	int i = 0;

	apupwr->clk = devm_kcalloc(dev, CLK_NUM,
				   sizeof(*apupwr->clk), GFP_KERNEL);
	if (!apupwr->clk)
		return -ENOMEM;

	for (i = 0; i < CLK_NUM; i++) {
		apupwr->clk[i] = devm_clk_get(dev, mt8192_apu_clks[i]);
		if (IS_ERR(apupwr->clk[i])) {
			dev_warn(dev, "%s devm_clk_get %s fail, ret %ld\n",
				 __func__,
				 mt8192_apu_clks[i],
				 apupwr->clk[i]);
			apupwr->clk[i] = NULL;
		}
	}

	return 0;
}

static int mt8192_apu_enable_dev_clksrc(struct device *dev, enum DVFS_USER user)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	int ret = 0;

	dev_info(dev, "%s for DVFS_USER: %d\n", __func__, user);

	switch (user) {
	case VPU0:
	case VPU1:
		ret = clk_prepare_enable(apupwr->clk[CLK_TOP_DSP1_SEL]);
		if (ret) {
			dev_err(dev, "failed to enable dsp1 (%d)\n", ret);
			return ret;
		}

		ret = clk_prepare_enable(apupwr->clk[CLK_TOP_DSP2_SEL]);
		if (ret) {
			dev_err(dev, "failed to enable dsp2 (%d)\n", ret);
			return ret;
		}

		ret = clk_prepare_enable(apupwr->clk[CLK_TOP_NPUPLL]);
		if (ret) {
			dev_err(dev, "failed to enable dsp2 (%d)\n", ret);
			return ret;
		}

		ret = clk_prepare_enable(apupwr->clk[CLK_TOP_DSP1_NPUPLL_SEL]);
		if (ret) {
			dev_err(dev, "failed to enable dsp2 (%d)\n", ret);
			return ret;
		}

		ret = clk_prepare_enable(apupwr->clk[CLK_TOP_DSP2_NPUPLL_SEL]);
		if (ret) {
			dev_err(dev, "failed to enable dsp2 (%d)\n", ret);
			return ret;
		}
		break;
	case MDLA0:
		ret = clk_prepare_enable(apupwr->clk[CLK_TOP_DSP5_SEL]);
		if (ret) {
			dev_err(dev, "failed to enable dsp2 (%d)\n", ret);
			return ret;
		}

		ret = clk_prepare_enable(apupwr->clk[CLK_TOP_APUPLL]);
		if (ret) {
			dev_err(dev, "failed to enable dsp2 (%d)\n", ret);
			return ret;
		}

		ret = clk_prepare_enable(apupwr->clk[CLK_TOP_DSP5_APUPLL_SEL]);
		if (ret) {
			dev_err(dev, "failed to enable dsp2 (%d)\n", ret);
			return ret;
		}
		break;
	default:
		dev_err(dev, "%s illegal DVFS_USER: %d\n", __func__, user);
		ret = -1;
	}

	return ret;
}

static void mt8192_apu_disable_dev_clksrc(struct device *dev,
					  enum DVFS_USER user)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);

	switch (user) {
	case VPU0:
	case VPU1:
		clk_disable_unprepare(apupwr->clk[CLK_TOP_DSP2_NPUPLL_SEL]);
		clk_disable_unprepare(apupwr->clk[CLK_TOP_DSP1_NPUPLL_SEL]);
		clk_disable_unprepare(apupwr->clk[CLK_TOP_NPUPLL]);
		clk_disable_unprepare(apupwr->clk[CLK_TOP_DSP2_SEL]);
		clk_disable_unprepare(apupwr->clk[CLK_TOP_DSP1_SEL]);
	case MDLA0:
		clk_disable_unprepare(apupwr->clk[CLK_TOP_DSP5_APUPLL_SEL]);
		clk_disable_unprepare(apupwr->clk[CLK_TOP_APUPLL]);
		clk_disable_unprepare(apupwr->clk[CLK_TOP_DSP5_SEL]);
		break;
	default:
		dev_err(dev, "%s illegal DVFS_USER: %d\n", __func__, user);
	}
	dev_info(dev, "%s for DVFS_USER: %d\n", __func__, user);
}

static struct clk *find_clk_by_domain(struct device *dev,
				      enum DVFS_VOLTAGE_DOMAIN domain)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);

	switch (domain) {
	case V_APU_CONN:
		return apupwr->clk[CLK_TOP_DSP_SEL];

	case V_VPU0:
		return apupwr->clk[CLK_TOP_DSP1_SEL];

	case V_VPU1:
		return apupwr->clk[CLK_TOP_DSP2_SEL];

	case V_MDLA0:
		return apupwr->clk[CLK_TOP_DSP5_SEL];

	case V_VCORE:
		return apupwr->clk[CLK_TOP_IPU_IF_SEL];

	default:
		dev_err(dev, "%s fail to find clk !\n", __func__);
		return NULL;
	}
}

static int mt8192_apu_set_clk_freq(struct device *dev,
				   enum DVFS_FREQ freq,
				   enum DVFS_VOLTAGE_DOMAIN domain)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	int ret = 0;
	struct clk *clk_src = NULL;
	struct clk *clk_target = NULL;

	switch (freq) {
	case DVFS_FREQ_00_026000_F:
		clk_src = apupwr->clk[CLK_CLK26M];
		break;

	case DVFS_FREQ_00_208000_F:
		clk_src = apupwr->clk[CLK_TOP_UNIVPLL_D6_D2];
		break;

	case DVFS_FREQ_00_273000_F:
		clk_src = apupwr->clk[CLK_TOP_MAINPLL_D4_D2];
		break;

	case DVFS_FREQ_00_312000_F:
		clk_src = apupwr->clk[CLK_TOP_UNIVPLL_D4_D2];
		break;

	case DVFS_FREQ_00_499200_F:
		clk_src = apupwr->clk[CLK_TOP_UNIVPLL_D5];
		break;

	case DVFS_FREQ_00_546000_F:
		clk_src = apupwr->clk[CLK_TOP_MAINPLL_D4];
		break;

	case DVFS_FREQ_00_624000_F:
		clk_src = apupwr->clk[CLK_TOP_UNIVPLL_D4];
		break;

	case DVFS_FREQ_00_687500_F:
		clk_src = apupwr->clk[CLK_TOP_MMPLL_D4];

	case DVFS_FREQ_00_728000_F:
		clk_src = apupwr->clk[CLK_TOP_MAINPLL_D3];
		break;

	case DVFS_FREQ_00_832000_F:
		clk_src = apupwr->clk[CLK_TOP_UNIVPLL_D3];
		break;

	case DVFS_FREQ_NOT_SUPPORT:
	default:
		clk_src = apupwr->clk[CLK_CLK26M];
		dev_warn(dev, "%s wrong freq : %d, force assign 26M\n",
			 __func__, freq);
	}

	clk_target = find_clk_by_domain(dev, domain);
	if (clk_target) {
		ret = clk_set_parent(clk_target, clk_src);
		if (ret) {
			dev_err(dev, "%s clk_set_parent %s-%s fail %d\n",
				__func__, clk_target, clk_src);
			return ret;
		}

		switch (domain) {
		case V_VPU0:
			clk_target = apupwr->clk[CLK_TOP_DSP1_NPUPLL_SEL];
			clk_src = apupwr->clk[CLK_TOP_DSP1_SEL];
			break;

		case V_VPU1:
			clk_target = apupwr->clk[CLK_TOP_DSP2_NPUPLL_SEL];
			clk_src = apupwr->clk[CLK_TOP_DSP2_SEL];
			break;

		case V_MDLA0:
			clk_target = apupwr->clk[CLK_TOP_DSP5_APUPLL_SEL];
			clk_src = apupwr->clk[CLK_TOP_DSP5_SEL];
			break;

		default:
			break;
		}
		ret = clk_set_parent(clk_target, clk_src);
		if (ret) {
			dev_err(dev, "%s clk_set_parent %s-%s fail %d\n",
				__func__, clk_target, clk_src);
			return ret;
		}
	}

	return ret;
	dev_err(dev, "%s config domain %d to freq %d failed\n",
		__func__,
		domain, freq);

	return -1;
}

static int mt8195_apu_clock_init(struct device *dev)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	int i = 0;
	int ret;

	apupwr->clk = devm_kcalloc(dev, MT8195_CLK_NUM,
				   sizeof(*apupwr->clk), GFP_KERNEL);
	if (!apupwr->clk)
		return -ENOMEM;

	for (i = 0; i < MT8195_CLK_NUM; i++) {
		apupwr->clk[i] = devm_clk_get(dev, mt8195_apu_clks[i]);
		if (IS_ERR(apupwr->clk[i])) {
			apupwr->clk[i] = NULL;
			ret = PTR_ERR(apupwr->clk[i]);
			dev_warn(dev, "%s devm_clk_get %s fail, ret %ld\n",
				 __func__,
				 mt8195_apu_clks[i],
				 ret);
			return ret;
		}
	}

	clk_prepare_enable(apupwr->clk[MT8195_CLK_PLL_APUPLL1]);
	clk_prepare_enable(apupwr->clk[MT8195_CLK_PLL_APUPLL2]);
	clk_prepare_enable(apupwr->clk[MT8195_CLK_PLL_NPUPLL]);
	clk_prepare_enable(apupwr->clk[MT8195_CLK_PLL_APUPLL]);

	/* Deault ACC will raise APU_ DIV_2 */
	clk_set_rate(apupwr->clk[MT8195_CLK_PLL_APUPLL1],
		     (MT8195_VCONN_DOMAIN_DEFAULT_FREQ * 2) * 1000);
	clk_set_rate(apupwr->clk[MT8195_CLK_PLL_APUPLL2],
		     (MT8195_VCONN_DOMAIN_DEFAULT_FREQ * 2) * 1000);
	clk_set_rate(apupwr->clk[MT8195_CLK_PLL_NPUPLL],
		     (MT8195_VVPU_DOMAIN_DEFAULT_FREQ  * 2) * 1000);
	clk_set_rate(apupwr->clk[MT8195_CLK_PLL_APUPLL],
		     (MT8195_VMDLA_DOMAIN_DEFAULT_FREQ * 2) * 1000);

	clk_disable_unprepare(apupwr->clk[MT8195_CLK_PLL_APUPLL]);
	clk_disable_unprepare(apupwr->clk[MT8195_CLK_PLL_NPUPLL]);
	clk_disable_unprepare(apupwr->clk[MT8195_CLK_PLL_APUPLL2]);
	clk_disable_unprepare(apupwr->clk[MT8195_CLK_PLL_APUPLL1]);

	return 0;
}

static int apu_clock_init(struct device *dev)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	int ret = 0;

	if (apupwr->plat_data->ops->clock_init)
		ret = apupwr->plat_data->ops->clock_init(dev);

	return ret;
}

int apu_enable_dev_clksrc(struct device *dev, enum DVFS_USER user)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	int ret = 0;

	if (apupwr->plat_data->ops->enable_dev_clksrc)
		ret = apupwr->plat_data->ops->enable_dev_clksrc(dev, user);

	return ret;
}
EXPORT_SYMBOL(apu_enable_dev_clksrc);

void apu_disable_dev_clksrc(struct device *dev, enum DVFS_USER user)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);

	if (apupwr->plat_data->ops->disable_dev_clksrc)
		apupwr->plat_data->ops->disable_dev_clksrc(dev, user);
}
EXPORT_SYMBOL(apu_disable_dev_clksrc);

int apu_set_clk_freq(struct device *dev,
		     enum DVFS_FREQ freq,
		     enum DVFS_VOLTAGE_DOMAIN domain)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	int ret = 0;

	if (apupwr->plat_data->ops->set_clk_freq)
		ret = apupwr->plat_data->ops->set_clk_freq(dev,
							      freq, domain);

	return ret;
}
EXPORT_SYMBOL(apu_set_clk_freq);

void apu_update_fixed_opp_by_reg(struct device *dev,
				 u32 opp_limit_stat)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	const struct apupwr_plat_reg *plat_regs;
	void __iomem *spare_base;
	int usr;
	int user_num;
	u32 usr_opp_stat;

	spare_base = apupwr->spare_base;
	plat_regs = apupwr->plat_data->plat_regs;
	user_num = apupwr->plat_data->dvfs_user + 1;

	for (usr = 0 ; usr < user_num ; usr++) {
		usr_opp_stat = (opp_limit_stat >> (4 * usr)) & 0xf;
		dev_info(dev, "%s user:%d fixed opp:%d\n",
			 __func__, usr, usr_opp_stat);
	}

	writel(opp_limit_stat, spare_base + plat_regs->opp_user);
}
EXPORT_SYMBOL(apu_update_fixed_opp_by_reg);

void apu_check_curr_opp_by_reg(struct device *dev,
			       enum DVFS_USER specify_usr)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	const struct apupwr_plat_reg *plat_regs;
	void __iomem *spare_base;
	u32 curr_opp_stat;

	spare_base = apupwr->spare_base;
	plat_regs = apupwr->plat_data->plat_regs;

	curr_opp_stat = readl(spare_base + plat_regs->opp_curr);
	dev_info(dev, "%s user:%d curr opp:%d\n",
		 __func__, specify_usr, curr_opp_stat);
}
EXPORT_SYMBOL(apu_check_curr_opp_by_reg);

void apu_update_thermal_opp_by_reg(struct device *dev,
				   enum DVFS_USER user, int therm_opp)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	const struct apupwr_plat_reg *plat_regs;
	void __iomem *spare_base;
	u32 curr_therm_stat;

	spare_base = apupwr->spare_base;
	plat_regs = apupwr->plat_data->plat_regs;

	curr_therm_stat = readl(spare_base + plat_regs->opp_thermal);
	curr_therm_stat &= ~(0xf << user);
	curr_therm_stat |= ((therm_opp & 0xf) << user);

	writel(curr_therm_stat, spare_base + plat_regs->opp_thermal);
}
EXPORT_SYMBOL(apu_update_thermal_opp_by_reg);

int apu_config_vcore_volt(struct device *dev, enum DVFS_VOLTAGE volt)
{
	struct apu_power *apupwr = dev_get_drvdata(dev);
	int ret = 0;

	if (apupwr->plat_data->ops->set_vcore)
		ret = apupwr->plat_data->ops->set_vcore(dev, volt);

	return ret;
}
EXPORT_SYMBOL(apu_config_vcore_volt);

int apu_power_device_register(enum DVFS_USER user,
			      struct platform_device *pdev)
{
	return 0;
}
EXPORT_SYMBOL(apu_power_device_register);

void apu_power_device_unregister(enum DVFS_USER user)
{
}
EXPORT_SYMBOL(apu_power_device_unregister);

static int apu_power_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct apu_power *apupwr;
	struct resource *res;
	int ret = 0;

	apupwr = devm_kzalloc(dev, sizeof(struct apu_power), GFP_KERNEL);
	if (!apupwr)
		return -ENOMEM;

	platform_set_drvdata(pdev, apupwr);

	apupwr->dev = &pdev->dev;
	apupwr->plat_data = device_get_match_data(dev);
	res = platform_get_resource_byname(pdev,
					   IORESOURCE_MEM, "apu_spare");
	apupwr->spare_base = devm_ioremap_resource(dev, res);
	if (IS_ERR(apupwr->spare_base)) {
		dev_err(dev, "Unable to ioremap spare_base\n");
		apupwr->spare_base = NULL;
		return PTR_ERR(apupwr->spare_base);
	}

	/* prepare registers */
	apu_power_reg_init(dev);

	/* prepare regulators */
	ret = apu_power_regulator_init(dev);
	if (ret)
		goto err_regulator;

	/* prepare clocks */
	ret = apu_clock_init(dev);
	if (ret)
		goto err_regulator;

	/* debugfs */
	apu_power_debugfs_init(apupwr);

	/* init remote ipi channel */
	ret = apu_power_ipi_init(apupwr);
	if (ret) {
		dev_err(dev, "%s failed to rpmsg channel\n");
		goto err_exit;
	}

	ret = devm_of_platform_populate(&pdev->dev);
	if (ret  < 0)
		dev_err(&pdev->dev, "Fail to populate child nodes: %d\n", ret);

	pm_runtime_enable(dev);

	return 0;

err_exit:
	apu_power_ipi_exit(apupwr);
	apu_power_debugfs_exit();

err_regulator:
	apu_power_regulator_exit(dev);

	return ret;
}

static int apu_power_remove(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct apu_power *apupwr = platform_get_drvdata(pdev);

	if (!apupwr)
		return -ENODEV;

	pm_runtime_disable(dev);
	apu_power_ipi_exit(apupwr);
	apu_power_debugfs_exit();
	apu_power_regulator_exit(dev);
	return 0;
}

static const struct apupwr_plat_reg mt8192_pwr_reg = {
	.opp_user = 0x40,
	.opp_thermal = 0x44,
	.opp_curr = 0x48,
	.opp_mask = 0xF,
};

static struct apupwr_plat_ops mt8192_pwr_ops = {
	.clock_init = mt8192_apu_clock_init,
	.enable_dev_clksrc = mt8192_apu_enable_dev_clksrc,
	.disable_dev_clksrc = mt8192_apu_disable_dev_clksrc,
	.set_clk_freq = mt8192_apu_set_clk_freq,
	.set_vcore = NULL,
};

static struct apupwr_plat_data mt8192_apu_power_data = {
	.dvfs_user = MDLA0,
	.plat_regs = &mt8192_pwr_reg,
	.ops = &mt8192_pwr_ops,
};

static const struct apupwr_plat_reg mt8195_pwr_reg = {
	.opp_user = 0x40,
	.opp_thermal = 0x44,
	.opp_curr = 0x48,
	.opp_mask = 0xF,
};

static struct apupwr_plat_ops mt8195_pwr_ops = {
	.clock_init = mt8195_apu_clock_init,
	.enable_dev_clksrc = NULL,
	.disable_dev_clksrc = NULL,
	.set_clk_freq = NULL,
	.set_vcore = NULL,
};

static struct apupwr_plat_data mt8195_apu_power_data = {
	.dvfs_user = MDLA1,
	.plat_regs = &mt8195_pwr_reg,
	.ops = &mt8195_pwr_ops,
};

static const struct of_device_id apu_power_of_match[] = {
	{
		.compatible = "mediatek,mt8192-apu-power",
		.data = &mt8192_apu_power_data
	}, {
		.compatible = "mediatek,mt8195-apu-power",
		.data = &mt8195_apu_power_data
	}, {
		/* Terminator */
	},
};
MODULE_DEVICE_TABLE(of, apu_power_of_match);

static struct platform_driver apu_power_driver = {
	.probe	= apu_power_probe,
	.remove	= apu_power_remove,
	.driver = {
		.name = "apusys_power",
		.of_match_table = of_match_ptr(apu_power_of_match),
	},
};

static const struct of_device_id apu_combo_iommu[] = {
	{ .compatible = "mediatek,apu_combo_iommu0"},
	{ .compatible = "mediatek,apu_combo_iommu1"},
	{},
};

MODULE_DEVICE_TABLE(of, apu_combo_iommu);

static struct platform_driver apu_combo_iommu_driver = {
	.probe = NULL,
	.remove = NULL,
	.driver = {
		.name = "apu_combo_iommu",
		.of_match_table = of_match_ptr(apu_combo_iommu),
	},
};

int apu_power_drv_init(struct apusys_core_info *info)
{
	platform_driver_register(&apu_power_driver);
	platform_driver_register(&apu_combo_iommu_driver);
	return 0;
}

void apu_power_drv_exit(void)
{
	platform_driver_unregister(&apu_power_driver);
	platform_driver_unregister(&apu_combo_iommu_driver);
}

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("apu power driver");
