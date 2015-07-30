/*
 * Copyright (C) 2012 Freescale Semiconductor, Inc.
 * Copyright (c) 2015, Fuzhou Rockchip Electronics Co., Ltd
 *
 * The OPP code in function cpu0_set_target() is reused from
 * drivers/cpufreq/omap-cpufreq.c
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
#include <linux/cpuquiet.h>
#include <linux/cpumask.h>
#include <linux/err.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/pm_opp.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>
#include <linux/thermal.h>

static unsigned int transition_latency;
static unsigned int voltage_tolerance; /* in percentage */

static struct device *cpu_dev;
static struct clk *cpu_clk;
static struct regulator *cpu_reg;
static struct cpufreq_frequency_table *freq_table;
static struct thermal_cooling_device *cdev;

static int current_boost_state = 0;


static inline int get_current_boost_state(void)
{
	return current_boost_state;
}



/**
 * change_boost_state - enabled/disables boost
 * TODO(frojo) description
 */
static int change_boost_state(int state) {

	if (get_current_boost_state() == state)
		return 0;

	// TODO(frojo) else, change the boost state
	
	int new_max_freq = get_max_freq(state);

	cpufreq_device->cpufreq_state = state;
	cpufreq_device->cpufreq_val = new_max_freq;

	// TODO(frojo) mask = all_cpus?

	for_each_cpu(cpuid, mask) {
		if (is_cpufreq_valid(cpu))
			cpufreq_update_policy(cpu)
	}

	return 0;	
}



/**
 * cpu_up_down_boost_notify - notifier callback for off/onlining of any CPU
 * @nb: struct notifier block * with callback info.
 * @action: value showing cpu event for which this function was invoked
 * @data: id of cpu on which action has occured
 *
 * Callback function called in the event that any CPUs go offline or online.
 * Decides to enable/disable boost based on number of online CPUs
 *
 * Return: NOTIFY_OK (success)
 *
 */
static int cpu_up_down_boost_notify(struct notifier_block *nb, unsigned long action,
                      void *hcpu)

        switch (action) {
        case CPU_ONLINE:
        case CPU_ONLINE_FROZEN:
        	if (num_online_cpus() >= NR_BOOST_CPUS)
        		change_boost_state(BOOST_ENABLE);
        	break;
        case CPU_DEAD:
        case CPU_DEAD_FROZEN:
		if (num_online_cpus() < NR_BOOST_CPUS)
			change_boost_state(BOOST_DISABLE);
		break;
        default:
                break;
        }

        return NOTIFY_OK;
}

static struct notifier_block boost_nb = {
        .notifier_call          = cpu_up_down_boost_notify,
};

// TODO(frojo): Ask Andrew: Should we also have a notifier that is proc'd on a
// cpufreq change and that makes sure that the new policy is good?

/* 
 * Initializes rockchip boost support for a cpu 
 */
static int rockchip_boost_cpu_init(unsigned int cpu)
{
	struct cpufreq_frequency_table *freq_table = 
					cpufreq_frequency_get_table(cpu);

	

}



 *
int rockchip_boost_init(void)
{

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
