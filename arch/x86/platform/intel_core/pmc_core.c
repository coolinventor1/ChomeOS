/*
 * Intel Core SOC Power Management Controller Driver
 * Copyright (c) 2014, Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 */
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/init.h>
#include <linux/pci.h>
#include <linux/device.h>
#include <linux/debugfs.h>
#include <linux/seq_file.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include "pmc_core.h"

static u64 resume_s0ix_couter_value;
static u64 suspend_s0ix_couter_value;
static struct pmc_dev pmc_device, *ptr_pmc;

#define DRIVER_NAME "intel_pmc_core_driver"

#ifdef CONFIG_PM_SLEEP
static int pmc_suspend(struct device *dev)
{
	suspend_s0ix_couter_value =  readl(ptr_pmc->regmap + PMC_SLP_S0_RESIDENCY_COUNTER );
	return 0;
}

static int pmc_resume(struct device *dev)
{
	resume_s0ix_couter_value =  readl(ptr_pmc->regmap + PMC_SLP_S0_RESIDENCY_COUNTER );
	return 0;
}
#endif

const struct dev_pm_ops pmc_pm_ops = {
	SET_LATE_SYSTEM_SLEEP_PM_OPS(pmc_suspend, pmc_resume)
};

static struct platform_driver pmc_driver = {
	.driver = {
		.name = DRIVER_NAME,
		.owner = THIS_MODULE,
		.pm	= &pmc_pm_ops,
	},
};

static void do_nothing(struct device *dev)
{
	/* not a physical device */
}

u64 s0ix_counter_read(void)
{
	return (readl(ptr_pmc->regmap + PMC_SLP_S0_RESIDENCY_COUNTER ));
}

EXPORT_SYMBOL_GPL(s0ix_counter_read);

static struct platform_device pmc_device_info = {
	.name = DRIVER_NAME,
	.dev = {
		.release = do_nothing,
	},
};
#ifdef CONFIG_DEBUG_FS

static int pmc_core_dev_state_show_s0ix(struct seq_file *s, void *unused)
{
	if ( resume_s0ix_couter_value != suspend_s0ix_couter_value)
		seq_printf(s, "success\n");
	else
		seq_printf(s, "fail\n");
	return 0;
}

static int pmc_core_dev_state_open_s0ix(struct inode *inode, struct file *file)
{
	return single_open(file, pmc_core_dev_state_show_s0ix, inode->i_private);
}

static const struct file_operations pmc_core_dev_state_ops_s0ix = {
	.open           = pmc_core_dev_state_open_s0ix,
	.read           = seq_read,
	.llseek         = seq_lseek,
	.release        = single_release,
};

static int pmc_core_dev_state_show(struct seq_file *s, void *unused)
{
	seq_printf(s, "0x%08llx\n", resume_s0ix_couter_value);
	return 0;
}

static int pmc_core_dev_state_open(struct inode *inode, struct file *file)
{
	return single_open(file, pmc_core_dev_state_show, inode->i_private);
}

static const struct file_operations pmc_core_dev_state_ops = {
	.open           = pmc_core_dev_state_open,
	.read           = seq_read,
	.llseek         = seq_lseek,
	.release        = single_release,
};

static void pmc_core_dbgfs_unregister(struct pmc_dev *pmc)
{
	debugfs_remove_recursive(pmc->dbgfs_dir);
}

static int pmc_core_dbgfs_register(struct pmc_dev *pmc)
{
	struct dentry *dir, *f;
	dir = debugfs_create_dir("pmc_core", NULL);
	if (!dir)
		return -ENOMEM;
	pmc->dbgfs_dir = dir;
	f = debugfs_create_file("s0ix_residency", S_IFREG | S_IRUGO,
				dir, pmc, &pmc_core_dev_state_ops);
	if (!f)
		goto err;
	f = debugfs_create_file("last_s0ix_status", S_IFREG | S_IRUGO,
				dir, pmc, &pmc_core_dev_state_ops_s0ix);
	if (!f)
		goto err;

	return 0;
err:
	pmc_core_dbgfs_unregister(pmc);
	return -ENODEV;
}

#else
static int pmc_dbgfs_register(struct pmc_dev *pmc)
{
	return 0;
}
#endif /* CONFIG_DEBUG_FS */
static int pmc_core_setup_dev(struct pci_dev *pdev, const struct pci_device_id *ent)
{
	int ret;
	struct pmc_dev *pmc = &pmc_device;
	ret = pmc_core_dbgfs_register(pmc);
	if (ret)
		pr_err("PMC Core: debugfs register failed\n");
	pci_read_config_dword(pdev, PMC_BASE_ADDR_OFFSET, &pmc->base_addr);
	pr_info("PMC Core: PMC Base is 0x%x\n", pmc->base_addr);
	pmc->regmap = ioremap_nocache(pmc->base_addr, PMC_MMIO_REG_LEN);
	if (!pmc->regmap) {
		dev_err(&pdev->dev, "error: ioremap failed\n");
		return -ENOMEM;
	}
        suspend_s0ix_couter_value = 0x0;
        resume_s0ix_couter_value = 0x0;
	ptr_pmc = pmc;
	return 0;
}

static const struct pci_device_id pmc_pci_ids[] = {
	{ PCI_VDEVICE(INTEL, PCI_DEVICE_ID_SKL_PMC), (kernel_ulong_t)NULL },
	{ 0, },
};

static int __init pmc_core_init(void)
{
	int ret;
	struct pci_dev *pdev = NULL;
	const struct pci_device_id *ent;

	/* Register the driver */
	ret = platform_driver_register(&pmc_driver);
	if (ret < 0) {
		pr_err("PMC Core: can't register pmc driver: %d\n", ret);
		return ret;
	}

	/* Register the device, and it'll get hooked up automaticaly */
	ret = platform_device_register(&pmc_device_info);
	if (ret < 0) {
		pr_err("PMC Core: can't register pmc device: %d\n", ret);
		platform_driver_unregister(&pmc_driver);
		return ret;
	}

	 for_each_pci_dev(pdev) {
                ent = pci_match_id(pmc_pci_ids, pdev);
                if (ent)
                        return pmc_core_setup_dev(pdev, ent);
        }

        /* Device not found. */
	platform_driver_unregister(&pmc_driver);
        return -ENODEV;
}
device_initcall(pmc_core_init);

/*
MODULE_AUTHOR("Rajneesh Bhardwaj   <rajneesh.bhardwaj@intel.com");
MODULE_AUTHOR("Vishwanath Somayaji <vishwanath.somayaji@intel.com>");
MODULE_DESCRIPTION("Intel CORE SOC Power Management Controller Interface");
MODULE_LICENSE("GPL v2");
*/
