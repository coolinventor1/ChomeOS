// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2022 MediaTek Inc.
 */

#include <linux/clk.h>
#include <linux/cpu.h>
#include <linux/cpufreq.h>
#include <linux/cpumask.h>
#include <linux/minmax.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/pm_opp.h>
#include <linux/regulator/consumer.h>

struct mtk_cpufreq_platform_data;

/*
 * The struct mtk_cpufreq_drv holds necessary information for doing CPU DVFS
 * on each CPU power/clock domain of Mediatek SoCs. Each CPU cluster in
 * Mediatek SoCs has two voltage inputs, Vproc and Vsram. In some cases the two
 * voltage inputs need to be controlled under a hardware limitation:
 * 100mV < Vsram - Vproc < 200mV
 *
 * When scaling the clock frequency of a CPU clock domain, the clock source
 * needs to be switched to another stable PLL clock temporarily until
 * the original PLL becomes stable at target frequency.
 */
struct mtk_cpufreq_drv {
	struct cpumask cpus;
	struct device *cpu_dev;
	struct device *cci_dev;
	struct regulator *proc_reg;
	struct regulator *sram_reg;
	struct clk *cpu_clk;
	struct clk *inter_clk;
	struct list_head list_head;
	int inter_voltage;
	bool need_voltage_tracking;
	int old_voltage;
	struct mutex lock;  /* avoid notify and policy race condition */
	struct notifier_block opp_nb;
	int opp_cpu;
	unsigned long opp_freq;
	const struct mtk_cpufreq_platform_data *soc_data;
	bool is_ccifreq_bounded;
};

struct mtk_cpufreq_platform_data {
	int min_volt_shift;
	int max_volt_shift;
	int proc_max_volt;
	int sram_min_volt;
	int sram_max_volt;
	bool is_ccifreq_support;
	bool need_voltage_tracking;
};

static struct platform_device *cpufreq_pdev;

static LIST_HEAD(drv_list);

static struct mtk_cpufreq_drv *mtk_cpufreq_drv_lookup(int cpu)
{
	struct mtk_cpufreq_drv *drv;

	list_for_each_entry(drv, &drv_list, list_head) {
		if (cpumask_test_cpu(cpu, &drv->cpus))
			return drv;
	}

	return NULL;
}

static unsigned int mtk_cpufreq_get(unsigned int cpu)
{
	struct mtk_cpufreq_drv *drv;

	drv = mtk_cpufreq_drv_lookup(cpu);
	if (!drv)
		return 0;

	return drv->opp_freq / 1000;
}

static int mtk_cpufreq_voltage_tracking(struct mtk_cpufreq_drv *drv,
					int new_voltage)
{
	const struct mtk_cpufreq_platform_data *soc_data = drv->soc_data;
	struct regulator *proc_reg = drv->proc_reg;
	struct regulator *sram_reg = drv->sram_reg;
	int old_voltage, old_vsram, new_vsram, vsram, voltage, ret;

	old_voltage = regulator_get_voltage(proc_reg);
	if (old_voltage < 0) {
		pr_err("%s: invalid vproc value: %d\n", __func__, old_voltage);
		return old_voltage;
	}

	old_vsram = regulator_get_voltage(sram_reg);
	if (old_vsram < 0) {
		pr_err("%s: invalid vsram value: %d\n", __func__, old_vsram);
		return old_vsram;
	}

	new_vsram = clamp(new_voltage + soc_data->min_volt_shift,
			  soc_data->sram_min_volt, soc_data->sram_max_volt);

	do {
		if (old_voltage <= new_voltage) {
			vsram = clamp(old_voltage + soc_data->max_volt_shift,
				      soc_data->sram_min_volt, new_vsram);
			ret = regulator_set_voltage(sram_reg, vsram,
						    soc_data->sram_max_volt);

			if (ret)
				return ret;

			if (vsram == soc_data->sram_max_volt ||
			    new_vsram == soc_data->sram_min_volt)
				voltage = new_voltage;
			else
				voltage = vsram - soc_data->min_volt_shift;

			ret = regulator_set_voltage(proc_reg, voltage,
						    soc_data->proc_max_volt);
			if (ret) {
				regulator_set_voltage(sram_reg, old_vsram,
						      soc_data->sram_max_volt);
				return ret;
			}
		} else if (old_voltage > new_voltage) {
			voltage = max(new_voltage,
				    old_vsram - soc_data->max_volt_shift);
			ret = regulator_set_voltage(proc_reg, voltage,
						    soc_data->proc_max_volt);
			if (ret)
				return ret;

			if (voltage == new_voltage)
				vsram = new_vsram;
			else
				vsram = max(new_vsram,
					    voltage + soc_data->min_volt_shift);

			ret = regulator_set_voltage(sram_reg, vsram,
						    soc_data->sram_max_volt);
			if (ret) {
				regulator_set_voltage(proc_reg, old_voltage,
						      soc_data->proc_max_volt);
				return ret;
			}
		}

		old_voltage = voltage;
		old_vsram = vsram;
	} while (voltage != new_voltage || vsram != new_vsram);

	return 0;
}

static int mtk_cpufreq_set_voltage(struct mtk_cpufreq_drv *drv, int voltage)
{
	int ret;

	if (drv->soc_data->need_voltage_tracking)
		ret = mtk_cpufreq_voltage_tracking(drv, voltage);
	else
		ret = regulator_set_voltage(drv->proc_reg, voltage,
					    drv->soc_data->proc_max_volt);

	if (!ret)
		drv->old_voltage = voltage;

	return ret;
}

static bool is_ccifreq_ready(struct mtk_cpufreq_drv *drv)
{
	struct device_link *sup_link;

	if (drv->is_ccifreq_bounded)
		return true;

	sup_link = device_link_add(drv->cpu_dev, drv->cci_dev,
				   DL_FLAG_AUTOREMOVE_CONSUMER);
	if (!sup_link) {
		dev_err(drv->cpu_dev, "cpu%d: sup_link is NULL\n",
			drv->opp_cpu);
		return false;
	}

	if (sup_link->supplier->links.status != DL_DEV_DRIVER_BOUND)
		return false;

	drv->is_ccifreq_bounded = true;

	return true;
}

static int mtk_cpufreq_target_index(struct cpufreq_policy *policy,
				    unsigned int index)
{
	struct cpufreq_frequency_table *freq_table = policy->freq_table;
	struct clk *cpu_clk = policy->clk;
	struct clk *armpll = clk_get_parent(cpu_clk);
	struct mtk_cpufreq_drv *drv = policy->driver_data;
	struct device *cpu_dev = drv->cpu_dev;
	struct dev_pm_opp *opp;
	unsigned long freq;
	int voltage, old_voltage, inter_voltage, target_voltage, ret;

	if (drv->soc_data->is_ccifreq_support && !is_ccifreq_ready(drv))
		return 0;

	inter_voltage = drv->inter_voltage;

	freq = freq_table[index].frequency * 1000;
	opp = dev_pm_opp_find_freq_ceil(cpu_dev, &freq);
	if (IS_ERR(opp)) {
		pr_err("cpu%d: failed to find opp for freq:%ld\n",
		       policy->cpu, freq);
		return PTR_ERR(opp);
	}
	voltage = dev_pm_opp_get_voltage(opp);
	dev_pm_opp_put(opp);

	old_voltage = drv->old_voltage;
	if (old_voltage == 0)
		old_voltage = regulator_get_voltage(drv->proc_reg);
	if (old_voltage < 0) {
		pr_err("cpu%d: invalid vproc value: %d\n",
		       policy->cpu, old_voltage);
		return old_voltage;
	}

	mutex_lock(&drv->lock);

	/* scale up: set voltage first then freq. */
	target_voltage = max(inter_voltage, voltage);
	if (old_voltage <= target_voltage) {
		ret = mtk_cpufreq_set_voltage(drv, target_voltage);
		if (ret) {
			pr_err("cpu%d: failed to scale up voltage\n",
			       policy->cpu);
			mtk_cpufreq_set_voltage(drv, old_voltage);
			mutex_unlock(&drv->lock);
			return ret;
		}
	}

	/* switch the cpu clock to intermediate clock source. */
	ret = clk_set_parent(cpu_clk, drv->inter_clk);
	if (ret) {
		pr_err("cpu%d: failed to re-parent cpu clock\n", policy->cpu);
		mtk_cpufreq_set_voltage(drv, old_voltage);
		WARN_ON(1);
		mutex_unlock(&drv->lock);
		return ret;
	}

	/* set the original clock to target rate. */
	ret = clk_set_rate(armpll, freq);
	if (ret) {
		pr_err("cpu%d: failed to scale cpu clock rate\n", policy->cpu);
		clk_set_parent(cpu_clk, armpll);
		mtk_cpufreq_set_voltage(drv, old_voltage);
		mutex_unlock(&drv->lock);
		return ret;
	}

	/* switch the cpu clock back to the original clock source. */
	ret = clk_set_parent(cpu_clk, armpll);
	if (ret) {
		pr_err("cpu%d: failed to re-parent cpu clock\n", policy->cpu);
		mtk_cpufreq_set_voltage(drv, inter_voltage);
		WARN_ON(1);
		mutex_unlock(&drv->lock);
		return ret;
	}

	/*
	 * If the new voltage is lower than the intermediate voltage or the
	 * original voltage, scale down to the new voltage.
	 */
	if (voltage < inter_voltage || voltage < old_voltage) {
		ret = mtk_cpufreq_set_voltage(drv, voltage);
		if (ret) {
			pr_err("cpu%d: failed to scale down voltage\n",
			       policy->cpu);
			WARN_ON(1);
			mutex_unlock(&drv->lock);
			return ret;
		}
	}

	drv->opp_freq = freq;
	mutex_unlock(&drv->lock);

	return 0;
}

#define DYNAMIC_POWER "dynamic-power-coefficient"

static int mtk_cpufreq_opp_notifier(struct notifier_block *nb,
				    unsigned long event, void *data)
{
	struct dev_pm_opp *opp = data;
	struct dev_pm_opp *new_opp;
	struct mtk_cpufreq_drv *drv;
	unsigned long freq, volt;
	struct cpufreq_policy *policy;
	int ret = 0;

	drv = container_of(nb, struct mtk_cpufreq_drv, opp_nb);

	if (event == OPP_EVENT_ADJUST_VOLTAGE) {
		freq = dev_pm_opp_get_freq(opp);

		mutex_lock(&drv->lock);
		if (drv->opp_freq == freq) {
			volt = dev_pm_opp_get_voltage(opp);
			ret = mtk_cpufreq_set_voltage(drv, volt);
			if (ret)
				dev_err(drv->cpu_dev, "failed to scale voltage: %d\n",
					ret);
		}
		mutex_unlock(&drv->lock);
	} else if (event == OPP_EVENT_DISABLE) {
		freq = dev_pm_opp_get_freq(opp);
		/* case of current opp item is disabled */
		if (drv->opp_freq == freq) {
			freq = 1;
			new_opp = dev_pm_opp_find_freq_ceil(drv->cpu_dev,
							    &freq);
			if (!IS_ERR(new_opp)) {
				dev_pm_opp_put(new_opp);
				policy = cpufreq_cpu_get(drv->opp_cpu);
				if (policy) {
					cpufreq_driver_target(policy,
							      freq / 1000,
							      CPUFREQ_RELATION_L);
					cpufreq_cpu_put(policy);
				}
			} else {
				pr_err("%s: all opp items are disabled\n",
				       __func__);
			}
		}
	}

	return notifier_from_errno(ret);
}

static struct device *of_get_cci(struct device *cpu_dev)
{
	struct device_node *np;
	struct platform_device *pdev;

	np = of_parse_phandle(cpu_dev->of_node, "cci", 0);
	if (IS_ERR(np))
		return NULL;

	pdev = of_find_device_by_node(np);
	of_node_put(np);
	if (IS_ERR(pdev))
		return NULL;

	return &pdev->dev;
}

static int mtk_cpufreq_drv_init(struct mtk_cpufreq_drv *drv, int cpu)
{
	struct device *cpu_dev = get_cpu_device(cpu);
	struct dev_pm_opp *opp;
	unsigned long rate, opp_volt;
	int ret;

	if (!cpu_dev) {
		dev_err(cpu_dev, "cpu%d: failed to get cpu device\n", cpu);
		return -ENODEV;
	}

	drv->opp_cpu = cpu;
	drv->cpu_dev = cpu_dev;
	drv->is_ccifreq_bounded = false;
	mutex_init(&drv->lock);

	if (drv->soc_data->is_ccifreq_support) {
		drv->cci_dev = of_get_cci(drv->cpu_dev);
		if (IS_ERR_OR_NULL(drv->cci_dev)) {
			ret = PTR_ERR(drv->cci_dev);
			dev_err(cpu_dev, "cpu%d: failed to get cci device\n",
				cpu);
			goto out_free_resources;
		}
	}

	drv->cpu_clk = clk_get(cpu_dev, "cpu");
	if (IS_ERR(drv->cpu_clk)) {
		ret = PTR_ERR(drv->cpu_clk);
		dev_err_probe(cpu_dev, ret, "cpu%d: failed to get cpu clk\n",
			      cpu);
		goto out_free_resources;
	}

	drv->inter_clk = clk_get(cpu_dev, "intermediate");
	if (IS_ERR(drv->inter_clk)) {
		ret = PTR_ERR(drv->inter_clk);
		dev_err_probe(cpu_dev, ret,
			      "cpu%d: failed to get intermediate clk\n", cpu);
		goto out_free_resources;
	}

	if (drv->soc_data->need_voltage_tracking) {
		drv->sram_reg = regulator_get_optional(cpu_dev, "sram");
		if (IS_ERR_OR_NULL(drv->sram_reg)) {
			ret = PTR_ERR(drv->sram_reg);
			dev_err_probe(cpu_dev, ret,
				      "cpu%d: failed to get sram regulator\n",
				      cpu);
			goto out_free_resources;
		}

		ret = regulator_enable(drv->sram_reg);
		if (ret) {
			dev_warn(cpu_dev, "cpu%d: failed to enable sram regulator\n", cpu);
			goto out_free_resources;
		}
	}

	drv->proc_reg = regulator_get_optional(cpu_dev, "proc");
	if (IS_ERR(drv->proc_reg)) {
		ret = PTR_ERR(drv->proc_reg);
		dev_err_probe(cpu_dev, ret,
			      "cpu%d: failed to get proc regulator\n", cpu);
		goto out_free_resources;
	}

	ret = regulator_enable(drv->proc_reg);
	if (ret) {
		dev_warn(cpu_dev, "cpu%d: failed to enable proc regulator\n", cpu);
		goto out_free_resources;
	}

	ret = clk_prepare_enable(drv->cpu_clk);
	if (ret)
		goto out_free_opp_table;

	ret = clk_prepare_enable(drv->inter_clk);
	if (ret)
		goto out_free_opp_table;

	ret = dev_pm_opp_of_get_sharing_cpus(cpu_dev, &drv->cpus);
	if (ret) {
		dev_err(cpu_dev, "cpu%d: failed to get opp-sharing information\n",
			cpu);
		goto out_free_resources;
	}

	ret = dev_pm_opp_of_cpumask_add_table(&drv->cpus);
	if (ret) {
		dev_warn(cpu_dev, "cpu%d: failed to add opp table\n", cpu);
		goto out_free_resources;
	}

	drv->opp_freq = clk_get_rate(drv->cpu_clk);

	rate = clk_get_rate(drv->inter_clk);
	opp = dev_pm_opp_find_freq_ceil(cpu_dev, &rate);
	if (IS_ERR(opp)) {
		ret = PTR_ERR(opp);
		dev_err(cpu_dev, "cpu%d: failed to get intermediate opp\n",
			cpu);
		goto out_free_opp_table;
	}
	drv->inter_voltage = dev_pm_opp_get_voltage(opp);
	dev_pm_opp_put(opp);

	rate = U32_MAX;
	opp = dev_pm_opp_find_freq_floor(drv->cpu_dev, &rate);
	if (IS_ERR(opp)) {
		ret = PTR_ERR(opp);
		dev_err(cpu_dev, "cpu%d: failed to get opp\n", drv->opp_cpu);
		goto out_free_opp_table;
	}

	opp_volt = dev_pm_opp_get_voltage(opp);
	dev_pm_opp_put(opp);
	ret = mtk_cpufreq_set_voltage(drv, opp_volt);
	if (ret) {
		dev_err(cpu_dev, "cpu%d: failed to scale to highest voltage %lu in proc_reg\n",
			drv->opp_cpu, opp_volt);
		goto out_free_opp_table;
	}

	drv->opp_nb.notifier_call = mtk_cpufreq_opp_notifier;
	ret = dev_pm_opp_register_notifier(cpu_dev, &drv->opp_nb);
	if (ret) {
		dev_warn(cpu_dev, "cpu%d: failed to register opp notifier\n",
			 cpu);
		goto out_free_opp_table;
	}

	return 0;

out_free_opp_table:
	dev_pm_opp_of_cpumask_remove_table(&drv->cpus);

out_free_resources:
	if (!IS_ERR(drv->proc_reg)) {
		regulator_disable(drv->proc_reg);
		regulator_put(drv->proc_reg);
	}
	if (!IS_ERR(drv->sram_reg)) {
		regulator_disable(drv->sram_reg);
		regulator_put(drv->sram_reg);
	}
	if (!IS_ERR(drv->cpu_clk)) {
		clk_disable_unprepare(drv->cpu_clk);
		clk_put(drv->cpu_clk);
	}
	if (!IS_ERR(drv->inter_clk)) {
		clk_disable_unprepare(drv->inter_clk);
		clk_put(drv->inter_clk);
	}

	return ret;
}

static void mtk_cpufreq_drv_release(struct mtk_cpufreq_drv *drv)
{
	if (!IS_ERR(drv->proc_reg)) {
		regulator_disable(drv->proc_reg);
		regulator_put(drv->proc_reg);
	}
	if (!IS_ERR(drv->sram_reg)) {
		regulator_disable(drv->sram_reg);
		regulator_put(drv->sram_reg);
	}
	if (!IS_ERR(drv->cpu_clk)) {
		clk_disable_unprepare(drv->cpu_clk);
		clk_put(drv->cpu_clk);
	}
	if (!IS_ERR(drv->inter_clk)) {
		clk_disable_unprepare(drv->inter_clk);
		clk_put(drv->inter_clk);
	}

	dev_pm_opp_of_cpumask_remove_table(&drv->cpus);
}

static int mtk_cpufreq_init(struct cpufreq_policy *policy)
{
	struct mtk_cpufreq_drv *drv;
	struct cpufreq_frequency_table *freq_table;
	int ret;

	drv = mtk_cpufreq_drv_lookup(policy->cpu);
	if (!drv) {
		pr_err("cpu%d: failed to initialize cpufreq drv\n",
		       policy->cpu);
		return -EINVAL;
	}

	ret = dev_pm_opp_init_cpufreq_table(drv->cpu_dev, &freq_table);
	if (ret) {
		pr_err("cpu%d: failed to initialize cpufreq table: %d\n",
		       policy->cpu, ret);
		return ret;
	}

	cpumask_copy(policy->cpus, &drv->cpus);
	policy->freq_table = freq_table;
	policy->driver_data = drv;
	policy->clk = drv->cpu_clk;

	return 0;
}

static int mtk_cpufreq_exit(struct cpufreq_policy *policy)
{
	struct mtk_cpufreq_drv *drv = policy->driver_data;

	dev_pm_opp_free_cpufreq_table(drv->cpu_dev, &policy->freq_table);

	return 0;
}

static struct cpufreq_driver cpufreq_mtk_driver = {
	.flags = CPUFREQ_NEED_INITIAL_FREQ_CHECK |
		 CPUFREQ_HAVE_GOVERNOR_PER_POLICY |
		 CPUFREQ_IS_COOLING_DEV,
	.verify = cpufreq_generic_frequency_table_verify,
	.target_index = mtk_cpufreq_target_index,
	.get = mtk_cpufreq_get,
	.init = mtk_cpufreq_init,
	.exit = mtk_cpufreq_exit,
	.register_em = cpufreq_register_em_with_opp,
	.name = "mtk-cpufreq",
	.attr = cpufreq_generic_attr,
};

static int mtk_cpufreq_probe(struct platform_device *pdev)
{
	const struct of_device_id *match;
	struct mtk_cpufreq_drv *drv, *tmp;
	int cpu, ret;

	match = dev_get_platdata(&pdev->dev);
	if (!match || !match->data) {
		dev_err(&pdev->dev, "no mtk cpufreq platform data?\n");
		return -ENODEV;
	}

	for_each_possible_cpu(cpu) {
		drv = mtk_cpufreq_drv_lookup(cpu);
		if (drv)
			continue;

		drv = devm_kzalloc(&pdev->dev, sizeof(*drv), GFP_KERNEL);
		if (!drv) {
			ret = -ENOMEM;
			goto out_release_drv_list;
		}

		drv->soc_data = (const struct mtk_cpufreq_platform_data *)match->data;
		ret = mtk_cpufreq_drv_init(drv, cpu);
		if (ret) {
			dev_err(&pdev->dev,
				"cpu%d: failed to initialize cpufreq drv\n",
				cpu);
			goto out_release_drv_list;
		}

		list_add(&drv->list_head, &drv_list);
	}

	ret = cpufreq_register_driver(&cpufreq_mtk_driver);
	if (ret) {
		dev_err(&pdev->dev, "failed to register mtk cpufreq driver\n");
		goto out_release_drv_list;
	}

	return 0;

out_release_drv_list:
	list_for_each_entry_safe(drv, tmp, &drv_list, list_head) {
		mtk_cpufreq_drv_release(drv);
		list_del(&drv->list_head);
	}

	return ret;
}

static const struct mtk_cpufreq_platform_data mtk_platform_data = {
	.min_volt_shift = 0,
	.max_volt_shift = 0,
	.proc_max_volt = 1150000,
	.sram_min_volt = 0,
	.sram_max_volt = 0,
	.is_ccifreq_support = false,
	.need_voltage_tracking = false,
};

static const struct mtk_cpufreq_platform_data mt8183_platform_data = {
	.min_volt_shift = 0,
	.max_volt_shift = 0,
	.proc_max_volt = 1150000,
	.sram_min_volt = 0,
	.sram_max_volt = 0,
	.is_ccifreq_support = true,
	.need_voltage_tracking = false,
};

static const struct mtk_cpufreq_platform_data mt8186_platform_data = {
	.min_volt_shift = 100000,
	.max_volt_shift = 250000,
	.proc_max_volt = 1118750,
	.sram_min_volt = 850000,
	.sram_max_volt = 1118750,
	.is_ccifreq_support = true,
	.need_voltage_tracking = true,
};

/* List of machines supported by this driver */
static const struct of_device_id mtk_cpufreq_machines[] __initconst = {
	{ .compatible = "mediatek,mt2701", .data = &mtk_platform_data },
	{ .compatible = "mediatek,mt2712", .data = &mtk_platform_data },
	{ .compatible = "mediatek,mt7622", .data = &mtk_platform_data },
	{ .compatible = "mediatek,mt7623", .data = &mtk_platform_data },
	{ .compatible = "mediatek,mt8167", .data = &mtk_platform_data },
	{ .compatible = "mediatek,mt8169", .data = &mt8186_platform_data },
	{ .compatible = "mediatek,mt817x", .data = &mtk_platform_data },
	{ .compatible = "mediatek,mt8173", .data = &mtk_platform_data },
	{ .compatible = "mediatek,mt8176", .data = &mtk_platform_data },
	{ .compatible = "mediatek,mt8183", .data = &mt8183_platform_data },
	{ .compatible = "mediatek,mt8186", .data = &mt8186_platform_data },
	{ .compatible = "mediatek,mt8365", .data = &mtk_platform_data },
	{ .compatible = "mediatek,mt8516", .data = &mtk_platform_data },
	{ }
};
MODULE_DEVICE_TABLE(of, mtk_cpufreq_machines);

static struct platform_driver mtk_cpufreq_platdrv = {
	.probe = mtk_cpufreq_probe,
	.driver = {
		.name = "mtk-cpufreq",
	},
};

static int __init mtk_cpufreq_platdrv_init(void)
{
	struct device_node *np;
	const struct of_device_id *match;
	int ret;

	np = of_find_node_by_path("/");
	if (!np)
		return -ENODEV;

	match = of_match_node(mtk_cpufreq_machines, np);
	of_node_put(np);
	if (!match) {
		pr_debug("Machine is not compatible with mtk-cpufreq\n");
		return -ENODEV;
	}

	ret = platform_driver_register(&mtk_cpufreq_platdrv);
	if (ret)
		return ret;

	cpufreq_pdev = platform_device_register_data(NULL, "mtk-cpufreq", -1,
						     match, sizeof(*match));
	if (IS_ERR(cpufreq_pdev)) {
		pr_err("failed to register mtk-cpufreq platform device\n");
		platform_driver_unregister(&mtk_cpufreq_platdrv);
		return PTR_ERR(cpufreq_pdev);
	}

	return 0;
}
module_init(mtk_cpufreq_platdrv_init)

static void __exit mtk_cpufreq_platdrv_exit(void)
{
	platform_device_unregister(cpufreq_pdev);
	platform_driver_unregister(&mtk_cpufreq_platdrv);
}
module_exit(mtk_cpufreq_platdrv_exit)

MODULE_DESCRIPTION("MediaTek CPUFreq driver");
MODULE_AUTHOR("Jia-Wei Chang <jia-wei.chang@mediatek.com>");
MODULE_LICENSE("GPL v2");
