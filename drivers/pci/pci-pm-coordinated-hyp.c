// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2022 - Semihalf
 * Author: Tomasz Nowicki <tn@semihalf.com>
 */

#include <linux/manatee.h>
#include <linux/pci.h>
#include <linux/pm_domain.h>
#include <linux/slab.h>
#include <linux/types.h>

struct pci_pm_coord_allow_drv {
	struct list_head	list;
	struct pci_driver	*pci_drv;
};

static LIST_HEAD(pci_pm_coord_allow_drv_list);
static DEFINE_SPINLOCK(pci_pm_coord_allow_drv_lock);

static DEFINE_IDR(pci_pm_coord_dev_idr);
static DEFINE_MUTEX(pci_pm_coord_dev_mutex);

static int pci_pm_coord_alloc_uid(struct pci_dev *pdev, int uid)
{
	int ret_uid;

	mutex_lock(&pci_pm_coord_dev_mutex);
	ret_uid = idr_alloc(&pci_pm_coord_dev_idr, pdev, uid, uid + 1, GFP_KERNEL);
	mutex_unlock(&pci_pm_coord_dev_mutex);
	return ret_uid;
}

static int pci_pm_coord_release_uid(int uid)
{
	struct device *dev;

	mutex_lock(&pci_pm_coord_dev_mutex);
	dev = idr_remove(&pci_pm_coord_dev_idr, uid);
	mutex_unlock(&pci_pm_coord_dev_mutex);

	return dev == NULL ? -ENOENT : 0;
}

int pci_pm_coord_register_allowed_drv(struct pci_driver *pci_drv)
{
	struct pci_pm_coord_allow_drv *drv;

	drv = kzalloc(sizeof(*drv), GFP_ATOMIC);
	if (WARN_ON(!drv))
		return -ENOMEM;

	drv->pci_drv = pci_drv;

	spin_lock(&pci_pm_coord_allow_drv_lock);
	list_add_tail(&drv->list, &pci_pm_coord_allow_drv_list);
	spin_unlock(&pci_pm_coord_allow_drv_lock);

	return 0;
}

void pci_pm_coord_unregister_allowed_drv(struct pci_driver *pci_drv)
{
	struct pci_pm_coord_allow_drv *drv, *tmp;

	spin_lock(&pci_pm_coord_allow_drv_lock);
	list_for_each_entry_safe(drv, tmp, &pci_pm_coord_allow_drv_list, list) {
		if (drv->pci_drv == pci_drv) {
			list_del(&drv->list);
			kfree(drv);
			break;
		}
	}
	spin_unlock(&pci_pm_coord_allow_drv_lock);
}

static struct pci_pm_coord_allow_drv *pci_pm_coord_check_allowed_drv(struct pci_driver *pci_drv)
{
	struct pci_pm_coord_allow_drv *drv;

	spin_lock(&pci_pm_coord_allow_drv_lock);
	list_for_each_entry(drv, &pci_pm_coord_allow_drv_list, list) {
		if (drv->pci_drv == pci_drv) {
			spin_unlock(&pci_pm_coord_allow_drv_lock);
			return drv;
		}
	}
	spin_unlock(&pci_pm_coord_allow_drv_lock);

	return NULL;
}

int pci_pm_coord_enable(struct pci_dev *pdev)
{
	__be32 dev_id = pci_pm_coord_alloc_uid(pdev, pci_dev_id(pdev));

	if (dev_id < 0) {
		WARN(1, "%s: couldn't get idr\n", __func__);
		return dev_id == -ENOSPC ? -EBUSY : dev_id;
	}

	return 0;
}

void pci_pm_coord_disable(struct pci_dev *pdev)
{
	pci_pm_coord_release_uid(pci_dev_id(pdev));
}

static inline int pci_pm_domain_dummy_func(struct device *dev) { return 0; }
static inline void pci_pm_domain_dummy_void_func(struct device *dev) {}
static struct dev_pm_domain manatee_hyp_pci_dev_pm_ops = {
	.ops = {
		.prepare = pci_pm_domain_dummy_func,
		.complete = pci_pm_domain_dummy_void_func,
		.suspend = pci_pm_domain_dummy_func,
		.suspend_late = pci_pm_domain_dummy_func,
		.resume = pci_pm_domain_dummy_func,
		.resume_early = pci_pm_domain_dummy_func,
		.suspend_noirq = pci_pm_domain_dummy_func,
		.resume_noirq = pci_pm_domain_dummy_func,
		.runtime_suspend = pci_pm_domain_dummy_func,
		.runtime_resume = pci_pm_domain_dummy_func,
		.runtime_idle = pci_pm_domain_dummy_func,
	},
};

static void pci_pm_coord_pm_detach(struct device *dev, bool power_off)
{
	dev_pm_domain_set(dev, NULL);
}

int pci_pm_coord_probe_hyp(struct device *dev, struct pci_driver *drv)
{
	if (!manatee_hyp_domain() || pci_pm_coord_check_allowed_drv(drv) == NULL)
		return -ENXIO;

	dev_pm_domain_set(dev, &manatee_hyp_pci_dev_pm_ops);
	dev->pm_domain->detach = pci_pm_coord_pm_detach;
	return 0;
}
