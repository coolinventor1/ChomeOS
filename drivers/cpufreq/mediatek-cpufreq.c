// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2022 MediaTek Inc.
 */

#include <linux/clk.h>
#include <linux/cpu.h>
#include <linux/cpufreq.h>
#include <linux/cpumask.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_opp.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>
#include <linux/thermal.h>

#define MIN_VOLT_SHIFT		(100000)
#define MAX_VOLT_SHIFT		(200000)
#define MAX_VOLT_LIMIT		(1150000)
#define VOLT_TOL		(10000)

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
};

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

static int mtk_cpufreq_voltage_tracking(struct mtk_cpufreq_drv *drv,
					int new_voltage)
{
	struct regulator *proc_reg = drv->proc_reg;
	struct regulator *sram_reg = drv->sram_reg;
	int old_voltage, old_vsram, new_vsram, vsram, voltage, ret;

	old_voltage = regulator_get_voltage(proc_reg);
	if (old_voltage < 0) {
		pr_err("%s: invalid vproc value: %d\n", __func__, old_voltage);
		return old_voltage;
	}
	/* Vsram should not exceed the maximum allowed voltage of SoC. */
	new_vsram = min(new_voltage + MIN_VOLT_SHIFT, MAX_VOLT_LIMIT);

	if (old_voltage < new_voltage) {
		/*
		 * When scaling up voltages, Vsram and Vproc scale up step
		 * by step. At each step, set Vsram to (Vproc + 200mV) first,
		 * then set Vproc to (Vsram - 100mV).
		 * Keep doing it until Vsram and Vproc hit target voltages.
		 */
		do {
			old_vsram = regulator_get_voltage(sram_reg);
			if (old_vsram < 0) {
				pr_err("%s: invalid vsram value: %d\n",
				       __func__, old_vsram);
				return old_vsram;
			}
			old_voltage = regulator_get_voltage(proc_reg);
			if (old_voltage < 0) {
				pr_err("%s: invalid vproc value: %d\n",
				       __func__, old_voltage);
				return old_voltage;
			}

			vsram = min(new_vsram, old_voltage + MAX_VOLT_SHIFT);

			if (vsram + VOLT_TOL >= MAX_VOLT_LIMIT) {
				vsram = MAX_VOLT_LIMIT;

				/*
				 * If the target Vsram hits the maximum voltage,
				 * try to set the exact voltage value first.
				 */
				ret = regulator_set_voltage(sram_reg, vsram,
							    vsram);
				if (ret)
					ret = regulator_set_voltage(sram_reg,
							vsram - VOLT_TOL,
							vsram);

				voltage = new_voltage;
			} else {
				ret = regulator_set_voltage(sram_reg, vsram,
							    vsram + VOLT_TOL);

				voltage = vsram - MIN_VOLT_SHIFT;
			}
			if (ret)
				return ret;

			ret = regulator_set_voltage(proc_reg, voltage,
						    voltage + VOLT_TOL);
			if (ret) {
				regulator_set_voltage(sram_reg, old_vsram,
						      old_vsram);
				return ret;
			}
		} while (voltage < new_voltage || vsram < new_vsram);
	} else if (old_voltage > new_voltage) {
		/*
		 * When scaling down voltages, Vsram and Vproc scale down step
		 * by step. At each step, set Vproc to (Vsram - 200mV) first,
		 * then set Vproc to (Vproc + 100mV).
		 * Keep doing it until Vsram and Vproc hit target voltages.
		 */
		do {
			old_voltage = regulator_get_voltage(proc_reg);
			if (old_voltage < 0) {
				pr_err("%s: invalid vproc value: %d\n",
				       __func__, old_voltage);
				return old_voltage;
			}
			old_vsram = regulator_get_voltage(sram_reg);
			if (old_vsram < 0) {
				pr_err("%s: invalid vsram value: %d\n",
				       __func__, old_vsram);
				return old_vsram;
			}

			voltage = max(new_voltage, old_vsram - MAX_VOLT_SHIFT);
			ret = regulator_set_voltage(proc_reg, voltage,
						    voltage + VOLT_TOL);
			if (ret)
				return ret;

			if (voltage == new_voltage)
				vsram = new_vsram;
			else
				vsram = max(new_vsram, voltage + MIN_VOLT_SHIFT);

			if (vsram + VOLT_TOL >= MAX_VOLT_LIMIT) {
				vsram = MAX_VOLT_LIMIT;

				/*
				 * If the target Vsram hits the maximum voltage,
				 * try to set the exact voltage value first.
				 */
				ret = regulator_set_voltage(sram_reg, vsram,
							    vsram);
				if (ret)
					ret = regulator_set_voltage(sram_reg,
							vsram - VOLT_TOL,
							vsram);
			} else {
				ret = regulator_set_voltage(sram_reg, vsram,
							    vsram + VOLT_TOL);
			}

			if (ret) {
				regulator_set_voltage(proc_reg, old_voltage,
						      old_voltage);
				return ret;
			}
		} while (voltage > new_voltage + VOLT_TOL ||
			 vsram > new_vsram + VOLT_TOL);
	}

	return 0;
}

static int mtk_cpufreq_set_voltage(struct mtk_cpufreq_drv *drv, int voltage)
{
	int ret;

	if (drv->need_voltage_tracking)
		ret = mtk_cpufreq_voltage_tracking(drv, voltage);
	else
		ret = regulator_set_voltage(drv->proc_reg, voltage,
					    MAX_VOLT_LIMIT);
	if (!ret)
		drv->old_voltage = voltage;

	return ret;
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
	unsigned long freq, old_freq;
	int voltage, old_voltage, inter_voltage, target_voltage, ret;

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

	old_freq = clk_get_rate(cpu_clk);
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
	target_voltage = (inter_voltage > voltage) ? inter_voltage : voltage;
	if (old_voltage < target_voltage) {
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
			clk_set_parent(cpu_clk, drv->inter_clk);
			clk_set_rate(armpll, old_freq);
			clk_set_parent(cpu_clk, armpll);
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

static int mtk_cpufreq_drv_init(struct mtk_cpufreq_drv *drv, int cpu)
{
	struct device *cpu_dev;
	struct dev_pm_opp *opp;
	unsigned long rate;
	int ret;

	cpu_dev = get_cpu_device(cpu);
	if (!cpu_dev) {
		dev_err(cpu_dev, "cpu%d: failed to get cpu device\n", cpu);
		return -ENODEV;
	}

	drv->opp_cpu = cpu;
	drv->cpu_dev = cpu_dev;
	mutex_init(&drv->lock);

	drv->cpu_clk = clk_get(cpu_dev, "cpu");
	if (IS_ERR(drv->cpu_clk)) {
		ret = PTR_ERR(drv->cpu_clk);
		return dev_err_probe(cpu_dev, ret,
				     "cpu%d: failed to get cpu clk\n", cpu);
	}

	drv->inter_clk = clk_get(cpu_dev, "intermediate");
	if (IS_ERR(drv->inter_clk)) {
		ret = PTR_ERR(drv->inter_clk);
		dev_err_probe(cpu_dev, ret,
			      "cpu%d: failed to get intermediate clk\n", cpu);
		goto out_free_resources;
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

	/* Both presence and absence of sram regulator are valid cases. */
	drv->sram_reg = regulator_get_exclusive(cpu_dev, "sram");

	/* Get OPP-sharing information from "operating-points-v2" bindings */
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

	ret = clk_prepare_enable(drv->cpu_clk);
	if (ret)
		goto out_free_opp_table;

	ret = clk_prepare_enable(drv->inter_clk);
	if (ret)
		goto out_disable_mux_clock;

	/* Search a safe voltage for intermediate frequency. */
	rate = clk_get_rate(drv->inter_clk);
	opp = dev_pm_opp_find_freq_ceil(cpu_dev, &rate);
	if (IS_ERR(opp)) {
		dev_err(cpu_dev, "cpu%d: failed to get intermediate opp\n",
			cpu);
		ret = PTR_ERR(opp);
		goto out_disable_inter_clock;
	}
	drv->inter_voltage = dev_pm_opp_get_voltage(opp);
	dev_pm_opp_put(opp);

	drv->opp_nb.notifier_call = mtk_cpufreq_opp_notifier;
	ret = dev_pm_opp_register_notifier(cpu_dev, &drv->opp_nb);
	if (ret) {
		dev_warn(cpu_dev, "cpu%d: failed to register opp notifier\n",
			 cpu);
		goto out_disable_inter_clock;
	}

	drv->opp_freq = clk_get_rate(drv->cpu_clk);

	/*
	 * If SRAM regulator is present, software "voltage tracking" is needed
	 * for this CPU power domain.
	 */
	drv->need_voltage_tracking = !IS_ERR(drv->sram_reg);

	return 0;

out_disable_inter_clock:
	clk_disable_unprepare(drv->inter_clk);

out_disable_mux_clock:
	clk_disable_unprepare(drv->cpu_clk);

out_free_opp_table:
	dev_pm_opp_of_cpumask_remove_table(&drv->cpus);

out_free_resources:
	if (!IS_ERR(drv->proc_reg))
		regulator_put(drv->proc_reg);
	if (!IS_ERR(drv->sram_reg))
		regulator_put(drv->sram_reg);
	if (!IS_ERR(drv->cpu_clk))
		clk_put(drv->cpu_clk);
	if (!IS_ERR(drv->inter_clk))
		clk_put(drv->inter_clk);

	return ret;
}

static void mtk_cpufreq_drv_release(struct mtk_cpufreq_drv *drv)
{
	if (!IS_ERR(drv->proc_reg)) {
		regulator_disable(drv->proc_reg);
		regulator_put(drv->proc_reg);
	}
	if (!IS_ERR(drv->sram_reg))
		regulator_put(drv->sram_reg);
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
	.get = cpufreq_generic_get,
	.init = mtk_cpufreq_init,
	.exit = mtk_cpufreq_exit,
	.register_em = cpufreq_register_em_with_opp,
	.name = "mtk-cpufreq",
	.attr = cpufreq_generic_attr,
};

static int mtk_cpufreq_probe(struct platform_device *pdev)
{
	struct mtk_cpufreq_drv *drv, *tmp;
	int cpu, ret;

	for_each_possible_cpu(cpu) {
		drv = mtk_cpufreq_drv_lookup(cpu);
		if (drv)
			continue;

		drv = devm_kzalloc(&pdev->dev, sizeof(*drv), GFP_KERNEL);
		if (!drv) {
			ret = -ENOMEM;
			goto out_release_drv_list;
		}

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

/* List of machines supported by this driver */
static const struct of_device_id mtk_cpufreq_machines[] __initconst = {
	{ .compatible = "mediatek,mt2701", },
	{ .compatible = "mediatek,mt2712", },
	{ .compatible = "mediatek,mt7622", },
	{ .compatible = "mediatek,mt7623", },
	{ .compatible = "mediatek,mt8167", },
	{ .compatible = "mediatek,mt817x", },
	{ .compatible = "mediatek,mt8173", },
	{ .compatible = "mediatek,mt8176", },
	{ .compatible = "mediatek,mt8183", },
	{ .compatible = "mediatek,mt8365", },
	{ .compatible = "mediatek,mt8516", },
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
	struct platform_device *pdev;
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

	/*
	 * Since there's no place to hold device registration code and no
	 * device tree based way to match cpufreq driver yet, both the driver
	 * and the device registration codes are put here to handle defer
	 * probing.
	 */
	pdev = platform_device_register_simple("mtk-cpufreq", -1, NULL, 0);
	if (IS_ERR(pdev)) {
		pr_err("failed to register mtk-cpufreq platform device\n");
		platform_driver_unregister(&mtk_cpufreq_platdrv);
		return PTR_ERR(pdev);
	}

	return 0;
}
module_init(mtk_cpufreq_platdrv_init)

static void __exit mtk_cpufreq_platdrv_exit(void)
{
	platform_driver_unregister(&mtk_cpufreq_platdrv);
}
module_exit(mtk_cpufreq_platdrv_exit)

MODULE_DESCRIPTION("MediaTek CPUFreq driver");
MODULE_AUTHOR("Jia-Wei Chang <jia-wei.chang@mediatek.com>");
MODULE_LICENSE("GPL v2");
