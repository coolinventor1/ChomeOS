/*
 * Driver for non-thermal throttling
 *
 * Copyright (C) 2018 Google, Inc.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include <linux/cpufreq.h>
#include <linux/devfreq.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>

/*
 * Non-thermal throttling is triggered by external events (e.g. high battery
 * discharge current) which are not directly handled by this driver. Another
 * (possibly platform specific) driver monitors for the event(s) in question
 * and calls throttler_set_level() to ask the throttler to enable a certain
 * throttling level.
 *
 * The throttler currently supports throttling through cpufreq and devfreq.
 * Multiple levels of throttling can be configured. At level 0 no throttling
 * is active on behalf of the throttler, for values > 0 throttling is
 * typically configured to be increasingly aggressive with each level.
 * The number of throttling levels is not limited by the throttler (though
 * it is likely limited by the throttling devices). It is not necessary to
 * configure the same number of levels for all throttling devices. The
 * throttler will select the maximum throttling level for a device if the
 * requested level is higher than its maximum.
 *
 * It is possible for a system to have more than one throttler and the
 * throttlers may make use of the same throttling devices, in case of
 * conflicting settings for a device the more aggressive values will be
 * chosen.
 *
 * It is currently not supported to trigger the same throttler from multiple
 * monitors, since this could lead to conflicting requests. Support can
 * be implemented if needed.
 *
 */

struct thrcfg {
	uint32_t *freqs;
	int num_levels;
};

struct cpufreq_thrdev {
	uint32_t cpu;
	struct thrcfg cfg;
};

struct devfreq_thrdev {
	struct devfreq *devfreq;
	struct thrcfg cfg;
	struct throttler *thr;
	struct notifier_block nb;
};

struct __thr_cpufreq {
	struct cpufreq_thrdev *devs;
	int ndevs;
	struct notifier_block nb;
};

struct __thr_devfreq {
	struct devfreq_thrdev *devs;
	int ndevs;
};

struct throttler {
	struct device *dev;
	int level;
	struct __thr_cpufreq cpufreq;
	struct __thr_devfreq devfreq;
};

static unsigned long thr_get_throttling_freq(struct thrcfg *cfg, int level)
{
	if (level == 0 ) {
		WARN(true, "level == 0");
		return 0;
	}

	if (level <= cfg->num_levels)
		return cfg->freqs[level - 1];
	else
		return cfg->freqs[cfg->num_levels - 1];
}

static int thr_cpufreq_event(struct notifier_block *nb,
				    unsigned long event, void *data)
{
	struct throttler *thr =
                container_of(nb, struct throttler, cpufreq.nb);
        struct cpufreq_policy *policy = data;
	struct cpufreq_thrdev *ctd;
	int i;

	if ((event != CPUFREQ_ADJUST) || (thr->level == 0))
                return NOTIFY_DONE;

	for (i = 0; i < thr->cpufreq.ndevs; i++) {
		ctd = &thr->cpufreq.devs[i];

		if (ctd->cpu == policy->cpu) {
			unsigned long clamp_freq =
				thr_get_throttling_freq(&ctd->cfg, thr->level);
			if (clamp_freq < policy->max) {
				cpufreq_verify_within_limits(policy, 0, clamp_freq);
			}
		}
	}

	return NOTIFY_DONE;
}

static int thr_devfreq_event(struct notifier_block *nb,
				    unsigned long event, void *data)
{
	struct devfreq_thrdev *dtd =
		container_of(nb, struct devfreq_thrdev, nb);
	struct throttler *thr = dtd->thr;
	struct devfreq_policy *policy = data;
	unsigned long clamp_freq;

	if ((event != DEVFREQ_ADJUST) || (thr->level == 0))
                return NOTIFY_DONE;

	clamp_freq = thr_get_throttling_freq(&dtd->cfg, thr->level);
	if (clamp_freq < policy->max)
		devfreq_verify_within_limits(policy, 0, clamp_freq);

	return NOTIFY_DONE;
}

static void thr_cpufreq_update_policy(struct throttler *thr)
{
	int i;

	for (i = 0; i < thr->cpufreq.ndevs; i++) {
		struct cpufreq_thrdev *ctd = &thr->cpufreq.devs[i];
		struct cpufreq_policy *policy = cpufreq_cpu_get(ctd->cpu);

		if (!policy) {
			dev_warn(thr->dev, "CPU%d does have no cpufreq policy!\n", ctd->cpu);
			continue;
		}

		cpufreq_update_policy(ctd->cpu);
		cpufreq_cpu_put(policy);
	}
}

struct throttler *dev_to_throttler(struct device *dev)
{
	return (struct throttler *)dev_get_drvdata(dev);
}

void throttler_set_level(struct throttler *thr, int level)
{
	if (level == thr->level)
		return;

	dev_dbg(thr->dev, "throttling level: %d\n", level);
	thr->level = level;

	thr_cpufreq_update_policy(thr);

	/* devfreq uses polling, no need to update */
}
EXPORT_SYMBOL_GPL(throttler_set_level);

static int thr_parse_thrcfg(struct throttler *thr,
		struct device_node *np, struct thrcfg *cfg) {
	int err;

	cfg->num_levels =
		of_property_count_u32_elems(np, "throttling-frequencies");
	if (cfg->num_levels < 0) {
		pr_err("%s: failed to determine number of throttling frequencies\n",
		       np->full_name);
		return cfg->num_levels;
	}

	cfg->freqs = devm_kzalloc(thr->dev,
		cfg->num_levels * sizeof(u32), GFP_KERNEL);
	if (!cfg->freqs)
		return -ENOMEM;

	err = of_property_read_u32_array(np, "throttling-frequencies",
		 cfg->freqs, cfg->num_levels);
	if (err) {
		pr_err("%s: failed to read throttling frequencies\n", np->full_name);
		return err;
	}

	return 0;
}

static struct devfreq *thr_find_devfreq_dev(struct throttler *thr,
		struct device_node *np_df) {
	struct device_node *node;
	struct platform_device *pdev;

	node = of_parse_phandle(np_df, "device", 0);
	if (!node) {
		pr_err("%s: failed to get devfreq parent device\n",
		       np_df->full_name);
		return ERR_PTR(-EINVAL);
	}

	pdev = of_find_device_by_node(node);
	if (!pdev) {
		pr_err("%s: could not find devfreq parent device\n",
		       node->full_name);
		return ERR_PTR(-EINVAL);
	}

	return dev_to_devfreq(&pdev->dev);
}

static int thr_parse_dt(struct throttler *thr, struct device_node *np)
{
	struct device_node *node, *child;
	int err, i;

	node = of_get_child_by_name(np, "cpufreq");
	if (node) {
		thr->cpufreq.ndevs = of_get_child_count(node);
		thr->cpufreq.devs = devm_kzalloc(thr->dev,
			sizeof(*thr->cpufreq.devs) * thr->cpufreq.ndevs,
			GFP_KERNEL);

		i = 0;
		for_each_child_of_node(node, child) {
			struct cpufreq_thrdev *ctd = &thr->cpufreq.devs[i];

			err = of_property_read_u32(child, "cpu", &ctd->cpu);
			if (err) {
				pr_err("%s: failed to read CPU id\n", child->full_name);
				return err;
			}

			err = thr_parse_thrcfg(thr, child, &ctd->cfg);
			if (err)
				return err;

			i++;
		}
	}

	node = of_get_child_by_name(np, "devfreq");
	if (node) {
		thr->devfreq.ndevs = of_get_child_count(node);
		thr->devfreq.devs = devm_kzalloc(thr->dev,
			sizeof(*thr->devfreq.devs) * thr->devfreq.ndevs,
			GFP_KERNEL);

		i = 0;
		for_each_child_of_node(node, child) {
			struct devfreq_thrdev *dtd = &thr->devfreq.devs[i];

			dtd->thr = thr;

			dtd->devfreq = thr_find_devfreq_dev(thr, child);
			if (IS_ERR(dtd->devfreq))
				return PTR_ERR(dtd->devfreq);

			err = thr_parse_thrcfg(thr, child, &dtd->cfg);
			if (err)
				return err;

			i++;
		}
	}

	return 0;
}

static int thr_probe(struct platform_device *pdev)
{
	struct throttler *thr;
	struct device *dev = &pdev->dev;
	struct device_node *np = pdev->dev.of_node;
	int err, i;

	if (!np) {
		/* should never happen */
		return -EINVAL;
	}

	thr = devm_kzalloc(dev, sizeof(*thr), GFP_KERNEL);
	if (!thr)
		return -ENOMEM;

	thr->dev = dev;
	platform_set_drvdata(pdev, thr);

	err = thr_parse_dt(thr, np);
	if (err)
		return err;

	if (thr->cpufreq.ndevs > 0) {
		thr->cpufreq.nb.notifier_call = thr_cpufreq_event;
		err = cpufreq_register_notifier(&thr->cpufreq.nb,
						CPUFREQ_POLICY_NOTIFIER);
		if (err < 0) {
			dev_err(dev, "failed to cpufreq register notifier\n");
			return err;
		}
	}

	for (i = 0; i < thr->devfreq.ndevs; i++) {
		struct devfreq_thrdev *dtd = &thr->devfreq.devs[i];

		dtd->nb.notifier_call = thr_devfreq_event;
		err = devm_devfreq_register_notifier(dev, dtd->devfreq,
						     &dtd->nb, DEVFREQ_POLICY_NOTIFIER);
		if (err < 0) {
			dev_err(dev, "failed to devfreq register notifier\n");
			goto err_cpufreq_unregister;
		}
	}

	return 0;

err_cpufreq_unregister:
	if (thr->cpufreq.ndevs > 0)
		cpufreq_unregister_notifier(&thr->cpufreq.nb,
					    CPUFREQ_POLICY_NOTIFIER);

	return err;
}

static int thr_remove(struct platform_device *pdev)
{
	struct throttler *thr = platform_get_drvdata(pdev);

	if (thr->cpufreq.ndevs > 0)
		cpufreq_unregister_notifier(&thr->cpufreq.nb,
					    CPUFREQ_POLICY_NOTIFIER);

	thr_cpufreq_update_policy(thr);

	/* devfreq uses polling, no need to update */

	return 0;
}

#ifdef CONFIG_OF
static const struct of_device_id thr_of_match[] = {
        { .compatible = "throttler" },
        { /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, thr_of_match);
#endif /* CONFIG_OF */

static struct platform_driver thr_driver = {
	.driver = {
		.name = "throttler",
		.of_match_table = of_match_ptr(thr_of_match),
	},
	.probe		= thr_probe,
	.remove		= thr_remove,
};

module_platform_driver(thr_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Matthias Kaehlcke <mka@chromium.org>");
MODULE_DESCRIPTION("Throttler driver");
