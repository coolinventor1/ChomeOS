/*
 * Copyright (C) 2012 Freescale Semiconductor, Inc.
 * Copyright (c) 2015 Fuzhou Rockchip Electronics Co., Ltd
 *
 * The OPP code in function cpu0_set_target() is reused from
 * drivers/cpufreq/omap-cpufreq.c
 *
 * Much of this code is cloned from drivers/cpufreq/cpufreq-cpu0.c
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#define pr_fmt(fmt)	KBUILD_MODNAME ": " fmt

#include <linux/clk.h>
#include <linux/cpu.h>
#include <linux/cpu_cooling.h>
#include <linux/cpufreq.h>
#include <linux/cpumask.h>
#include <linux/err.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/pm_opp.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>
#include <linux/thermal.h>
#include <linux/cpuquiet.h>

#define MAX_NON_BOOST_FREQ 1800000
#define MAX_BOOST_CPUS NR_BOOST_CPUS

static unsigned int transition_latency;
static unsigned int voltage_tolerance; /* in percentage */

static struct device *cpu_dev;
static struct clk *cpu_clk;
static struct regulator *cpu_reg;
static struct cpufreq_frequency_table *freq_table;
static struct thermal_cooling_device *cdev;

static int current_boost_state;
static int new_boost_state;

static DEFINE_MUTEX(boost_lock);

/**
 * change_max_frequency - Raises/lowers maximum frequency of policy
 *
 * @policy Cpufreq policy whose max frequency will be raised/lowered
 * @state Whether to raise or lower maximum frequency (true == raise,
 * false == lower)
 *
 * Returns error on fail
 */
static int change_max_frequency(struct cpufreq_policy *policy, int state)
{
	unsigned int new_max_freq;
	struct cpufreq_frequency_table *table =
				cpufreq_frequency_get_table(policy->cpu);

	new_max_freq = state ? cpufreq_frequency_table_max_freq(table) :
							MAX_NON_BOOST_FREQ;
	if (new_max_freq < 0)
		return new_max_freq;

	if (policy->max != new_max_freq)
		cpufreq_verify_within_limits(policy, 0, new_max_freq);

	return 0;
}

/**
 * update_boost_state - Enable/disable boost based on number of online CPUs
 *
 * Should be holding the boost_lock
 *
 * Returns an error on fail
 */
static int update_boost_state(struct cpufreq_policy *policy)
{
	if (new_boost_state == current_boost_state)
		return 0;
	current_boost_state = new_boost_state;

	return change_max_frequency(policy, current_boost_state);
}

/**
 * cpufreq_boost_notifier - notifier callback for cpufreq policy change.
 * @nb: struct notifier_block * with callback info.
 * @event: value showing cpufreq event for which this function invoked.
 * @data: cpufreq policy that is being updated
 *
 * Callback to highjack the notification on cpufreq policy transition.
 * Every time there is a change in policy, we will intercept and
 * update the cpufreq policy's max frequency if appropriate
 *
 * Return: 0 (success)
 */
static int cpufreq_boost_notifier(struct notifier_block *nb,
				    unsigned long event, void *data)
{
	if (event != CPUFREQ_ADJUST)
		return NOTIFY_OK;

	mutex_lock(&boost_lock);
	update_boost_state(data);
	mutex_unlock(&boost_lock);

	return NOTIFY_OK;
}

/**
 * initiate_boost_state_change - Triggers boost update if appropriate
 *
 * This function assumes that no CPUs will be hotplugged while it is executing
 */
static void initiate_boost_state_change(void)
{
	mutex_lock(&boost_lock);

	new_boost_state = (num_online_cpus() <= MAX_BOOST_CPUS);
	if (new_boost_state == current_boost_state) {
		mutex_unlock(&boost_lock);
		return;
	}

	mutex_unlock(&boost_lock);

	/* Actual boosting is triggered by cpufreq policy update.
	 *
	 * We only need to updated policy for CPU 0, because right now
	 * all CPUs just reference CPU 0's policy
	 */
	cpufreq_update_policy(0);
}

/* Notifier for cpufreq policy change */
static struct notifier_block boost_cpufreq_notifier_block = {
	.notifier_call = cpufreq_boost_notifier,
};

/**
 * cpu_hotplug_boost_notify - callback function for triggering freq boost
 */
static int cpu_hotplug_boost_notify(struct notifier_block *nb,
					unsigned long action, void *hcpu)
{
	switch (action) {
	case CPU_ONLINE:
	case CPU_ONLINE_FROZEN:
	case CPU_DEAD:
	case CPU_DEAD_FROZEN:
		initiate_boost_state_change();
		break;
	default:
		break;
	}

	return NOTIFY_OK;
}

static struct notifier_block hotplug_boost_nb = {
	.notifier_call = cpu_hotplug_boost_notify,
};

/**
 * boost_freq_init - Initialize frequency boosting functionality
 */
static int boost_freq_init(void)
{
	int err;

	pr_err("Boost freq init!\n");

	new_boost_state = false;
	current_boost_state = true;

	err = cpufreq_register_notifier(&boost_cpufreq_notifier_block,
					  CPUFREQ_POLICY_NOTIFIER);
	if (err)
		goto out;

	err = register_cpu_notifier(&hotplug_boost_nb);
	if (err)
		goto unreg_cpufreq_notify;

	get_online_cpus();
	initiate_boost_state_change();
	put_online_cpus();

	return 0;

unreg_cpufreq_notify:
	cpufreq_unregister_notifier(&boost_cpufreq_notifier_block,
						CPUFREQ_POLICY_NOTIFIER);
out:
	return err;
}

static int boost_freq_exit(void)
{
	unregister_cpu_notifier(&hotplug_boost_nb);
	cpufreq_unregister_notifier(&boost_cpufreq_notifier_block,
					    CPUFREQ_POLICY_NOTIFIER);

	return 0;
}

static int cpu0_set_target(struct cpufreq_policy *policy, unsigned int index)
{
	struct dev_pm_opp *opp;
	unsigned long volt = 0, volt_old = 0, tol = 0;
	unsigned int old_freq, new_freq;
	long freq_Hz, freq_exact;
	int ret;

	freq_Hz = clk_round_rate(cpu_clk, freq_table[index].frequency * 1000);
	if (freq_Hz <= 0)
		freq_Hz = freq_table[index].frequency * 1000;

	freq_exact = freq_Hz;
	new_freq = freq_Hz / 1000;
	old_freq = clk_get_rate(cpu_clk) / 1000;

	if (!IS_ERR(cpu_reg)) {
		rcu_read_lock();
		opp = dev_pm_opp_find_freq_ceil(cpu_dev, &freq_Hz);
		if (IS_ERR(opp)) {
			rcu_read_unlock();
			pr_err("failed to find OPP for %ld\n", freq_Hz);
			return PTR_ERR(opp);
		}
		volt = dev_pm_opp_get_voltage(opp);
		rcu_read_unlock();
		tol = volt * voltage_tolerance / 100;
		volt_old = regulator_get_voltage(cpu_reg);
	}

	pr_debug("%u MHz, %ld mV --> %u MHz, %ld mV\n",
		 old_freq / 1000, volt_old ? volt_old / 1000 : -1,
		 new_freq / 1000, volt ? volt / 1000 : -1);

	/* scaling up?  scale voltage before frequency */
	if (!IS_ERR(cpu_reg) && new_freq > old_freq) {
		ret = regulator_set_voltage_tol(cpu_reg, volt, tol);
		if (ret) {
			pr_err("failed to scale voltage up: %d\n", ret);
			return ret;
		}
	}

	ret = clk_set_rate(cpu_clk, freq_exact);
	if (ret) {
		pr_err("failed to set clock rate: %d\n", ret);
		if (!IS_ERR(cpu_reg))
			regulator_set_voltage_tol(cpu_reg, volt_old, tol);
		return ret;
	}

	/* scaling down?  scale voltage after frequency */
	if (!IS_ERR(cpu_reg) && new_freq < old_freq) {
		ret = regulator_set_voltage_tol(cpu_reg, volt, tol);
		if (ret) {
			pr_err("failed to scale voltage down: %d\n", ret);
			clk_set_rate(cpu_clk, old_freq * 1000);
		}
	}

	return ret;
}

static int cpu0_cpufreq_init(struct cpufreq_policy *policy)
{
	policy->clk = cpu_clk;
	return cpufreq_generic_init(policy, freq_table, transition_latency);
}

static struct cpufreq_driver cpu0_cpufreq_driver = {
	.flags = CPUFREQ_STICKY | CPUFREQ_NEED_INITIAL_FREQ_CHECK,
	.verify = cpufreq_generic_frequency_table_verify,
	.target_index = cpu0_set_target,
	.get = cpufreq_generic_get,
	.init = cpu0_cpufreq_init,
	.exit = cpufreq_generic_exit,
	.name = "cpufreq-rockchip",
	.attr = cpufreq_generic_attr,
};

static int cpu0_cpufreq_probe(struct platform_device *pdev)
{
	struct device_node *np;
	int ret;

	cpu_dev = get_cpu_device(0);
	if (!cpu_dev) {
		pr_err("failed to get cpu0 device\n");
		return -ENODEV;
	}

	np = of_node_get(cpu_dev->of_node);
	if (!np) {
		pr_err("failed to find cpu0 node\n");
		return -ENOENT;
	}

	cpu_reg = regulator_get_optional(cpu_dev, "cpu0");
	if (IS_ERR(cpu_reg)) {
		/*
		 * If cpu0 regulator supply node is present, but regulator is
		 * not yet registered, we should try defering probe.
		 */
		if (PTR_ERR(cpu_reg) == -EPROBE_DEFER) {
			dev_dbg(cpu_dev, "cpu0 regulator not ready, retry\n");
			ret = -EPROBE_DEFER;
			goto out_put_node;
		}
		pr_warn("failed to get cpu0 regulator: %ld\n",
			PTR_ERR(cpu_reg));
	}

	cpu_clk = clk_get(cpu_dev, NULL);
	if (IS_ERR(cpu_clk)) {
		ret = PTR_ERR(cpu_clk);
		pr_err("failed to get cpu0 clock: %d\n", ret);
		goto out_put_reg;
	}

	/* OPPs might be populated at runtime, don't check for error here */
	of_init_opp_table(cpu_dev);

	rcu_read_lock();
	ret = dev_pm_opp_get_opp_count(cpu_dev);
	rcu_read_unlock();
	if (ret <= 0) {
		pr_debug("OPP table is not ready, deferring probe\n");
		ret = -EPROBE_DEFER;
		goto out_put_clk;
	}

	ret = dev_pm_opp_init_cpufreq_table(cpu_dev, &freq_table);
	if (ret) {
		pr_err("failed to init cpufreq table: %d\n", ret);
		goto out_put_clk;
	}

	of_property_read_u32(np, "voltage-tolerance", &voltage_tolerance);

	if (of_property_read_u32(np, "clock-latency", &transition_latency))
		transition_latency = CPUFREQ_ETERNAL;

	if (!IS_ERR(cpu_reg)) {
		struct dev_pm_opp *opp;
		unsigned long min_uV, max_uV;
		int i;

		/*
		 * OPP is maintained in order of increasing frequency, and
		 * freq_table initialised from OPP is therefore sorted in the
		 * same order.
		 */
		for (i = 0; freq_table[i].frequency != CPUFREQ_TABLE_END; i++)
			;
		rcu_read_lock();
		opp = dev_pm_opp_find_freq_exact(cpu_dev,
				freq_table[0].frequency * 1000, true);
		min_uV = dev_pm_opp_get_voltage(opp);
		opp = dev_pm_opp_find_freq_exact(cpu_dev,
				freq_table[i-1].frequency * 1000, true);
		max_uV = dev_pm_opp_get_voltage(opp);
		rcu_read_unlock();
		ret = regulator_set_voltage_time(cpu_reg, min_uV, max_uV);
		if (ret > 0)
			transition_latency += ret * 1000;
	}

	ret = cpufreq_register_driver(&cpu0_cpufreq_driver);
	if (ret) {
		pr_err("failed register driver: %d\n", ret);
		goto out_free_table;
	}

	/*
	 * For now, just loading the cooling device;
	 * thermal DT code takes care of matching them.
	 */
	if (of_find_property(np, "#cooling-cells", NULL)) {
		cdev = of_cpufreq_cooling_register(np, cpu_present_mask);
		if (IS_ERR(cdev))
			pr_err("running cpufreq without cooling device: %ld\n",
			       PTR_ERR(cdev));
	}

	boost_freq_init();

	of_node_put(np);
	return 0;

out_free_table:
	dev_pm_opp_free_cpufreq_table(cpu_dev, &freq_table);
out_put_clk:
	if (!IS_ERR(cpu_clk))
		clk_put(cpu_clk);
out_put_reg:
	if (!IS_ERR(cpu_reg))
		regulator_put(cpu_reg);
out_put_node:
	of_node_put(np);
	return ret;
}

static int cpu0_cpufreq_remove(struct platform_device *pdev)
{
	boost_freq_exit();
	cpufreq_cooling_unregister(cdev);
	cpufreq_unregister_driver(&cpu0_cpufreq_driver);
	dev_pm_opp_free_cpufreq_table(cpu_dev, &freq_table);

	return 0;
}

static struct platform_driver cpu0_cpufreq_platdrv = {
	.driver = {
		.name	= "cpufreq-cpu0",
		.owner	= THIS_MODULE,
	},
	.probe		= cpu0_cpufreq_probe,
	.remove		= cpu0_cpufreq_remove,
};
module_platform_driver(cpu0_cpufreq_platdrv);

MODULE_AUTHOR("Shawn Guo <shawn.guo@linaro.org>");
MODULE_DESCRIPTION("Generic CPU0 cpufreq driver");
MODULE_LICENSE("GPL");
