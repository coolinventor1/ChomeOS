// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2018, The Linux Foundation. All rights reserved.
 */

#include <linux/of_platform.h>
#include <linux/pm_domain.h>
#include <linux/slab.h>

#include <soc/qcom/rpmh.h>

static struct device *cpu_pd_dev;

static int cpu_pd_power_off(struct generic_pm_domain *domain)
{
	if (rpmh_ctrlr_idle(cpu_pd_dev)) {
		/* Flush the sleep/wake sets */
		rpmh_flush(cpu_pd_dev);
	} else {
		pr_debug("rpmh controller is busy\n");
		return -EBUSY;
	}

	return 0;
}

static int cpu_pm_domain_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;
	struct generic_pm_domain *cpu_pd;
	int ret = -EINVAL, cpu;

	if (!np) {
		dev_err(dev, "device tree node not found\n");
		return -ENODEV;
	}

	if (!of_find_property(np, "#power-domain-cells", NULL)) {
		pr_err("power-domain-cells not found\n");
		return -ENODEV;
	}

	cpu_pd_dev = &pdev->dev;
	if (IS_ERR_OR_NULL(cpu_pd_dev))
		return PTR_ERR(cpu_pd_dev);

	cpu_pd = devm_kzalloc(dev, sizeof(*cpu_pd), GFP_KERNEL);
	if (!cpu_pd)
		return -ENOMEM;

	cpu_pd->name = kasprintf(GFP_KERNEL, "%s", np->name);
	if (!cpu_pd->name)
		goto free_cpu_pd;
	cpu_pd->name = kbasename(cpu_pd->name);
	cpu_pd->power_off = cpu_pd_power_off;
	cpu_pd->flags |= GENPD_FLAG_IRQ_SAFE;

	ret = pm_genpd_init(cpu_pd, NULL, false);
	if (ret)
		goto free_name;

	ret = of_genpd_add_provider_simple(np, cpu_pd);
	if (ret)
		goto remove_pd;

	pr_info("init PM domain %s\n", cpu_pd->name);

	for_each_present_cpu(cpu) {
		ret = of_genpd_attach_cpu(cpu);
		if (ret)
			goto detach_cpu;
	}
	return 0;

detach_cpu:
	of_genpd_detach_cpu(cpu);

remove_pd:
	pm_genpd_remove(cpu_pd);

free_name:
	kfree(cpu_pd->name);

free_cpu_pd:
	kfree(cpu_pd);
	cpu_pd_dev = NULL;
	pr_err("failed to init PM domain ret=%d %pOF\n", ret, np);
	return ret;
}

static const struct of_device_id cpu_pd_drv_match[] = {
	{ .compatible = "qcom,cpu-pm-domain", },
	{ }
};

static struct platform_driver cpu_pm_domain_driver = {
	.probe = cpu_pm_domain_probe,
	.driver	= {
		.name = "cpu_pm_domain",
		.of_match_table = cpu_pd_drv_match,
	},
};
builtin_platform_driver(cpu_pm_domain_driver);
