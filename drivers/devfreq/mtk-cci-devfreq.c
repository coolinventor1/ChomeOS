// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2022 MediaTek Inc.
 */

#include <linux/clk.h>
#include <linux/devfreq.h>
#include <linux/minmax.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/pm_opp.h>
#include <linux/regulator/consumer.h>

struct mtk_ccifreq_platform_data;

struct mtk_ccifreq_drv {
	struct device *cci_dev;
	struct devfreq *devfreq;
	struct regulator *proc_reg;
	struct regulator *sram_reg;
	struct clk *cci_clk;
	struct clk *inter_clk;
	int inter_volt;
	int old_vproc;
	unsigned long old_freq;
	struct mutex lock;  /* avoid notify and policy race condition */
	struct notifier_block opp_nb;
	struct mtk_ccifreq_platform_data *soc_data;
};

struct mtk_ccifreq_platform_data {
	int min_volt_shift;
	int max_volt_shift;
	int proc_max_volt;
	int sram_min_volt;
	int sram_max_volt;
	bool need_voltage_tracking;
};

static int mtk_ccifreq_voltage_tracking(struct mtk_ccifreq_drv *drv, int new_vproc)
{
	struct regulator *proc_reg = drv->proc_reg;
	struct regulator *sram_reg = drv->sram_reg;
	struct mtk_ccifreq_platform_data *soc_data = drv->soc_data;
	int old_vproc, old_vsram, new_vsram, vsram, vproc, ret;
	unsigned int count = 0;

	old_vproc = regulator_get_voltage(proc_reg);
	if (old_vproc < 0) {
		pr_err("%s: invalid vproc value: %d\n", __func__, old_vproc);
		return old_vproc;
	}

	old_vsram = regulator_get_voltage(sram_reg);
	if (old_vsram < 0) {
		pr_err("%s: invalid vsram value: %d\n", __func__, old_vsram);
		return old_vsram;
	}

	/* Vsram should not exceed the max/min allowed voltage of SoC. */
	new_vsram = clamp(new_vproc + soc_data->min_volt_shift,
			  soc_data->sram_min_volt, soc_data->sram_max_volt);

	do {
		count++;

		if (old_vproc <= new_vproc) {
			/*
			 * When scaling up voltages, Vsram and Vproc scale up
			 * step by step. At each step, set Vsram to
			 * (Vproc + 200mV), then set Vproc to
			 * (Vsram - 100mV). Keep doing it until Vsram and Vproc
			 * hit target voltages.
			 */
			vsram = clamp(old_vproc + soc_data->max_volt_shift,
				      soc_data->sram_min_volt, new_vsram);
			ret = regulator_set_voltage(sram_reg, vsram,
						    soc_data->sram_max_volt);
			if (ret)
				return ret;

			if (vsram == soc_data->sram_max_volt ||
			    new_vsram == soc_data->sram_min_volt)
				vproc = new_vproc;
			else
				vproc = vsram - soc_data->min_volt_shift;

			ret = regulator_set_voltage(proc_reg, vproc,
						    soc_data->proc_max_volt);
			if (ret) {
				regulator_set_voltage(sram_reg, old_vsram,
						      soc_data->sram_max_volt);
				return ret;
			}
		} else if (old_vproc > new_vproc) {
			/*
			 * When scaling down voltages, Vsram and Vproc scale
			 * down step by step. At each step, set
			 * Vproc to (Vsram - 200mV) first,
			 * then set Vsram to (Vproc + 100mV).
			 * Keep doing it until Vsram and Vproc hit target
			 * voltages.
			 */
			vproc = max(new_vproc,
				    old_vsram - soc_data->max_volt_shift);
			ret = regulator_set_voltage(proc_reg, vproc,
						    soc_data->proc_max_volt);
			if (ret)
				return ret;

			if (vproc == new_vproc)
				vsram = new_vsram;
			else
				vsram = max(new_vsram,
					    vproc + soc_data->min_volt_shift);

			ret = regulator_set_voltage(sram_reg, vsram,
						    soc_data->sram_max_volt);
			if (ret) {
				regulator_set_voltage(proc_reg, old_vproc,
						      soc_data->proc_max_volt);
				return ret;
			}
		}

		/*
		 * Set the next voltage start. For the heads-up, we cannot set
		 * it from regulator vproc/vsram because CPU/CCI DVFS shares
		 * the same vproc/vsram and regulator framework only set the
		 * highest minimun voltage.
		 * E.g: devices(A/B) share the same buck (Vproc)
		 * device(A) sets Vproc = 600mV
		 * device(B) sets Vproc = 1000mV
		 * Even though A device can set Vproc 600mV via regulator
		 * framework successfully, regulator still shows Vproc with
		 * 1000mV instead of 600mV because the highest minimun voltage
		 * is 1000mV, Therefore, if you set the next voltage start from
		 * regulator, you won't meet the target voltage and cause an
		 * inifinite loop here.
		 */
		old_vproc = vproc;
		old_vsram = vsram;

	} while (vproc != new_vproc || vsram != new_vsram);

	return 0;
}

static int mtk_ccifreq_set_voltage(struct mtk_ccifreq_drv *drv, int vproc)
{
	int ret;

	if (drv->soc_data->need_voltage_tracking)
		ret = mtk_ccifreq_voltage_tracking(drv, vproc);
	else
		ret = regulator_set_voltage(drv->proc_reg, vproc,
					    drv->soc_data->proc_max_volt);

	if (!ret)
		drv->old_vproc = vproc;

	return ret;
}

static int mtk_ccifreq_target(struct device *dev, unsigned long *freq,
			      u32 flags)
{
	struct mtk_ccifreq_drv *drv = dev_get_drvdata(dev);
	struct clk *cci_pll = clk_get_parent(drv->cci_clk);
	struct dev_pm_opp *opp;
	unsigned long opp_rate;
	int vproc, old_vproc, inter_vproc, target_vproc, ret;

	if (!drv)
		return -EINVAL;

	if (drv->old_freq == *freq)
		return 0;

	inter_vproc = drv->inter_volt;

	opp_rate = *freq;
	opp = devfreq_recommended_opp(dev, &opp_rate, 1);
	if (IS_ERR(opp)) {
		pr_err("cci: failed to find opp for freq: %ld\n", opp_rate);
		return PTR_ERR(opp);
	}
	vproc = dev_pm_opp_get_voltage(opp);
	dev_pm_opp_put(opp);

	old_vproc = drv->old_vproc;
	if (old_vproc == 0)
		old_vproc = regulator_get_voltage(drv->proc_reg);
	if (old_vproc < 0) {
		pr_err("cci: invalid vproc value: %d\n", old_vproc);
	}

	mutex_lock(&drv->lock);

	/* scale up: set voltage first then freq. */
	target_vproc = (inter_vproc > vproc) ? inter_vproc : vproc;
	if (old_vproc <= target_vproc) {
		ret = mtk_ccifreq_set_voltage(drv, target_vproc);
		if (ret) {
			pr_err("cci: failed to scale up voltage\n");
			mtk_ccifreq_set_voltage(drv, old_vproc);
			mutex_unlock(&drv->lock);
			return ret;
		}
	}

	/* switch the cci clock to intermediate clock source. */
	ret = clk_set_parent(drv->cci_clk, drv->inter_clk);
	if (ret) {
		pr_err("cci: failed to re-parent cci clock\n");
		mtk_ccifreq_set_voltage(drv, old_vproc);
		WARN_ON(1);
		mutex_unlock(&drv->lock);
		return ret;
	}

	/* set the original clock to target rate. */
	ret = clk_set_rate(cci_pll, *freq);
	if (ret) {
		pr_err("cci: failed to set cci pll rate: %d\n", ret);
		clk_set_parent(drv->cci_clk, cci_pll);
		mtk_ccifreq_set_voltage(drv, old_vproc);
		mutex_unlock(&drv->lock);
		return ret;
	}

	/* switch the cci clock back to the original clock source. */
	ret = clk_set_parent(drv->cci_clk, cci_pll);
	if (ret) {
		pr_err("cci: failed to re-parent cci clock\n");
		mtk_ccifreq_set_voltage(drv, inter_vproc);
		WARN_ON(1);
		mutex_unlock(&drv->lock);
		return ret;
	}

	/*
	 * If the new voltage is lower than the intermediate voltage or the
	 * original voltage, scale down to the new voltage.
	 */
	if (vproc < inter_vproc || vproc < old_vproc) {
		ret = mtk_ccifreq_set_voltage(drv, vproc);
		if (ret) {
			pr_err("cci: failed to scale down voltage\n");
			WARN_ON(1);
			mutex_unlock(&drv->lock);
			return ret;
		}
	}

	drv->old_freq = *freq;
	mutex_unlock(&drv->lock);

	return 0;
}

static int mtk_ccifreq_opp_notifier(struct notifier_block *nb,
				    unsigned long event, void *data)
{
	struct dev_pm_opp *opp = data;
	struct mtk_ccifreq_drv *drv;
	unsigned long freq, volt;

	drv = container_of(nb, struct mtk_ccifreq_drv, opp_nb);

	if (event == OPP_EVENT_ADJUST_VOLTAGE) {
		freq = dev_pm_opp_get_freq(opp);

		mutex_lock(&drv->lock);
		/* current opp item is changed */
		if (freq == drv->old_freq) {
			volt = dev_pm_opp_get_voltage(opp);
			mtk_ccifreq_set_voltage(drv, volt);
		}
		mutex_unlock(&drv->lock);
	}

	return 0;
}

static struct devfreq_dev_profile mtk_ccifreq_profile = {
	.target = mtk_ccifreq_target,
};

static int mtk_ccifreq_probe(struct platform_device *pdev)
{
	struct device *cci_dev = &pdev->dev;
	struct mtk_ccifreq_drv *drv;
	struct devfreq_passive_data *passive_data;
	struct dev_pm_opp *opp;
	unsigned long rate, opp_volt;
	int ret;

	drv = devm_kzalloc(cci_dev, sizeof(*drv), GFP_KERNEL);
	if (!drv)
		return -ENOMEM;

	drv->cci_dev = cci_dev;
	drv->soc_data = (struct mtk_ccifreq_platform_data *)of_device_get_match_data(&pdev->dev);
	mutex_init(&drv->lock);
	platform_set_drvdata(pdev, drv);

	drv->cci_clk = devm_clk_get(cci_dev, "cci");
	if (IS_ERR(drv->cci_clk)) {
		ret = PTR_ERR(drv->cci_clk);
		if (ret != -EPROBE_DEFER)
			dev_err(cci_dev, "cci: failed to get cci clk: %d\n",
				ret);
		return ret;
	}

	drv->inter_clk = devm_clk_get(cci_dev, "intermediate");
	if (IS_ERR(drv->inter_clk)) {
		ret = PTR_ERR(drv->inter_clk);
		if (ret != -EPROBE_DEFER)
			dev_err(cci_dev, "cci: failed to get intermediate clk: %d\n",
				ret);
		return ret;
	}

	if (drv->soc_data->need_voltage_tracking) {
		drv->sram_reg = regulator_get_optional(cci_dev, "sram");
		if (IS_ERR(drv->sram_reg)) {
			ret = PTR_ERR(drv->sram_reg);
			if (ret != -EPROBE_DEFER)
				dev_err(cci_dev, "cci: failed to get sram regulator: %d\n",
					ret);
			return ret;
		}

		ret = regulator_enable(drv->sram_reg);
		if (ret) {
			dev_warn(cci_dev, "cci: failed to enable sram regulator\n");
			return ret;
		}
	}

	drv->proc_reg = devm_regulator_get_optional(cci_dev, "proc");
	if (IS_ERR(drv->proc_reg)) {
		ret = PTR_ERR(drv->proc_reg);
		if (ret != -EPROBE_DEFER)
			dev_err(cci_dev, "cci: failed to get proc regulator: %d\n",
				ret);
		goto out_disable_sram_reg;
	}

	ret = regulator_enable(drv->proc_reg);
	if (ret) {
		dev_warn(cci_dev, "cci: failed to enable proc regulator\n");
		goto out_disable_sram_reg;
	}

	ret = clk_prepare_enable(drv->cci_clk);
	if (ret)
		goto out_disable_proc_reg;

	ret = clk_prepare_enable(drv->inter_clk);
	if (ret)
		goto out_disable_cci_clk;

	ret = dev_pm_opp_of_add_table(cci_dev);
	if (ret) {
		dev_warn(cci_dev, "cci: failed to add opp table: %d\n", ret);
		goto out_disable_inter_clk;
	}

	/* Search a safe voltage for intermediate frequency. */
	rate = clk_get_rate(drv->inter_clk);
	opp = dev_pm_opp_find_freq_ceil(cci_dev, &rate);
	if (IS_ERR(opp)) {
		ret = PTR_ERR(opp);
		dev_err(cci_dev, "cci: failed to get intermediate opp: %d\n", ret);
		goto out_remove_opp_table;
	}
	drv->inter_volt = dev_pm_opp_get_voltage(opp);
	dev_pm_opp_put(opp);

	/*
	 * To prevent this scenario:
	 * 1. ccifreq sets armpll/vproc with (500Mhz/600mV)
	 * 2. DEVFREQ_GOV_PASSIVE hasn't been ready to help notify cci devfreq
	 * to set its coresponding cci_pll/vproc. This will cause high freq
	 * low voltage issue on cci side (system random hung).
	 */
	rate = U32_MAX;
	opp = dev_pm_opp_find_freq_floor(drv->cci_dev, &rate);
	if (IS_ERR(opp)) {
		pr_err("failed to get opp\n");
		ret = PTR_ERR(opp);
		goto out_remove_opp_table;
	}

	opp_volt = dev_pm_opp_get_voltage(opp);
	dev_pm_opp_put(opp);
	ret = mtk_ccifreq_set_voltage(drv, opp_volt);
	if (ret) {
		pr_err("failed to scale to highest voltage %lu in proc_reg\n",
		       opp_volt);
		goto out_remove_opp_table;
	}

	passive_data = devm_kzalloc(cci_dev, sizeof(struct devfreq_passive_data), GFP_KERNEL);
	if (!passive_data) {
		ret = -ENOMEM;
		goto out_remove_opp_table;
	}

	passive_data->parent_type = CPUFREQ_PARENT_DEV;
	drv->devfreq = devm_devfreq_add_device(cci_dev,
					       &mtk_ccifreq_profile,
					       DEVFREQ_GOV_PASSIVE,
					       passive_data);
	if (IS_ERR(drv->devfreq)) {
		ret = -EPROBE_DEFER;
		dev_err(cci_dev, "cci: failed to add devfreq device: %d\n",
			PTR_ERR(drv->devfreq));
		goto out_remove_opp_table;
	}

	drv->opp_nb.notifier_call = mtk_ccifreq_opp_notifier;
	ret = dev_pm_opp_register_notifier(cci_dev, &drv->opp_nb);
	if (ret) {
		dev_warn(cci_dev, "cci: failed to register opp notifier: %d\n",
			 ret);
		goto out_remove_devfreq_device;
	}

	return 0;

out_remove_devfreq_device:
	devm_devfreq_remove_device(cci_dev, drv->devfreq);

out_remove_opp_table:
	dev_pm_opp_of_remove_table(cci_dev);

out_disable_inter_clk:
	clk_disable_unprepare(drv->inter_clk);

out_disable_cci_clk:
	clk_disable_unprepare(drv->cci_clk);

out_disable_proc_reg:
	regulator_disable(drv->proc_reg);

out_disable_sram_reg:
	if (drv->soc_data->need_voltage_tracking)
		regulator_disable(drv->sram_reg);

	return ret;
}

static int mtk_ccifreq_remove(struct platform_device *pdev)
{
	struct device *cci_dev = &pdev->dev;
	struct mtk_ccifreq_drv *drv;

	drv = platform_get_drvdata(pdev);

	dev_pm_opp_unregister_notifier(cci_dev, &drv->opp_nb);
	dev_pm_opp_of_remove_table(cci_dev);
	regulator_disable(drv->proc_reg);
	if (!IS_ERR(drv->sram_reg))
		regulator_disable(drv->sram_reg);

	return 0;
}

static const struct mtk_ccifreq_platform_data mtk_platform_data = {
	.min_volt_shift = 0,
	.max_volt_shift = 0,
	.proc_max_volt = 1150000,
	.sram_min_volt = 0,
	.sram_max_volt = 0,
	.need_voltage_tracking = false,
};

static const struct mtk_ccifreq_platform_data mt8186_platform_data = {
	.min_volt_shift = 100000,
	.max_volt_shift = 250000,
	.proc_max_volt = 1118750,
	.sram_min_volt = 850000,
	.sram_max_volt = 1118750,
	.need_voltage_tracking = true,
};

static const struct of_device_id mtk_ccifreq_machines[] = {
	{ .compatible = "mediatek,mt8169-cci", .data = &mt8186_platform_data },
	{ .compatible = "mediatek,mt8183-cci", .data = &mtk_platform_data },
	{ .compatible = "mediatek,mt8186-cci", .data = &mt8186_platform_data },
	{ },
};
MODULE_DEVICE_TABLE(of, mtk_ccifreq_machines);

static struct platform_driver mtk_ccifreq_platdrv = {
	.probe	= mtk_ccifreq_probe,
	.remove	= mtk_ccifreq_remove,
	.driver = {
		.name = "mtk-ccifreq",
		.of_match_table = of_match_ptr(mtk_ccifreq_machines),
	},
};

static int __init mtk_ccifreq_platdrv_init(void)
{
	return platform_driver_register(&mtk_ccifreq_platdrv);
}
module_init(mtk_ccifreq_platdrv_init)

static void __exit mtk_ccifreq_platdrv_exit(void)
{
	platform_driver_unregister(&mtk_ccifreq_platdrv);
}
module_exit(mtk_ccifreq_platdrv_exit)

MODULE_DESCRIPTION("Mediatek CCI devfreq driver");
MODULE_AUTHOR("Jia-Wei Chang <jia-wei.chang@mediatek.com>");
MODULE_LICENSE("GPL v2");
