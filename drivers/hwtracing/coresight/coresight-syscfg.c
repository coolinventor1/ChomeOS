// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 Linaro Limited, All rights reserved.
 * Author: Mike Leach <mike.leach@linaro.org>
 */

#include <linux/platform_device.h>

#include "coresight-config.h"
#include "coresight-etm-perf.h"
#include "coresight-syscfg.h"
#include "coresight-syscfg-configfs.h"

/*
 * cscfg_ API manages configurations and features for the entire coresight
 * infrastructure.
 *
 * It allows the loading of configurations and features, and loads these into
 * coresight devices as appropriate.
 */

/* protect the cscsg_data and device */
static DEFINE_MUTEX(cscfg_mutex);

/* only one of these */
static struct cscfg_manager *cscfg_mgr;

/* load features and configuations into the lists */

/* protect the cfg lists in the csdev instances */
static DEFINE_MUTEX(cscfg_csdev_mutex);

/* get name feature instance from a coresight device list of features */
static struct cscfg_feature_csdev *
cscfg_get_feat_csdev(struct coresight_device *csdev, const char *name)
{
	struct cscfg_feature_csdev *feat = NULL;

	list_for_each_entry(feat, &csdev->feature_csdev_list, node) {
		if (strcmp(feat->desc->name, name) == 0)
			return feat;
	}
	return NULL;
}

/* allocate the device config instance - with max number of used features */
static struct cscfg_config_csdev *
cscfg_alloc_csdev_cfg(struct coresight_device *csdev, int nr_feats)
{
	struct cscfg_config_csdev *dev_cfg = NULL;
	struct device *dev = csdev->dev.parent;

	/* this is being allocated using the devm for the coresight device */
	dev_cfg = devm_kzalloc(dev, sizeof(struct cscfg_config_csdev), GFP_KERNEL);
	if (!dev_cfg)
		return NULL;

	dev_cfg->csdev = csdev;
	dev_cfg->feats = devm_kcalloc(dev, nr_feats,
				      sizeof(struct cscfg_feature_csdev *),
				      GFP_KERNEL);
	if (!dev_cfg->feats)
		dev_cfg = NULL;
	return dev_cfg;
}

/* check match info between used feature from the config and a regisered device */
static bool cscfg_match_feat_info(struct cscfg_match_desc *used_cmp,
				  struct cscfg_match_desc *reg_dev)
{
	/* if flags don't match then fail early */
	if (!(used_cmp->match_flags & reg_dev->match_flags))
		return false;

	return true;
}

/* Load a config into a device if there are feature matches between config and device  */
static int cscfg_add_csdev_cfg(struct coresight_device *csdev,
			       struct cscfg_match_desc *match_info,
			       struct cscfg_config_desc *cfg_desc)
{
	struct cscfg_config_csdev *dev_cfg = NULL;
	struct cscfg_config_feat_ref *feat_ref;
	struct cscfg_feature_csdev *feat;
	int checked;

	/* look at each required feature and see if it matches any feature on the device */
	for (checked = 0; checked < cfg_desc->nr_refs; checked++) {
		feat_ref = &cfg_desc->refs[checked];
		if (cscfg_match_feat_info(&feat_ref->match, match_info)) {
			/* device matched - get the feature */
			feat = cscfg_get_feat_csdev(csdev, feat_ref->name);
			if (!feat)
				return -EINVAL;
			if (!dev_cfg) {
				dev_cfg = cscfg_alloc_csdev_cfg(csdev, cfg_desc->nr_refs);
				if (!dev_cfg)
					return -ENOMEM;
				dev_cfg->desc = cfg_desc;
			}
			dev_cfg->feats[dev_cfg->nr_feat++] = feat;
		}
	}

	/* if matched features, add config to device.*/
	if (dev_cfg) {
		mutex_lock(&cscfg_csdev_mutex);
		list_add(&dev_cfg->node, &csdev->config_csdev_list);
		mutex_unlock(&cscfg_csdev_mutex);
	}

	return 0;
}

/*
 * Add the config to the set of registered devices - call with mutex locked.
 * Iterates through devices - any device that matches one or more of the
 * configuration features will load it, the others will ignore it.
 */
static int cscfg_add_cfg_to_csdevs(struct cscfg_config_desc *cfg_desc)
{
	struct cscfg_csdev_register *curr_item;
	int err;

	list_for_each_entry(curr_item, &cscfg_mgr->data.csdev_desc_list, item) {
		err = cscfg_add_csdev_cfg(curr_item->csdev, &curr_item->match_info, cfg_desc);
		if (err)
			return err;
	}
	return 0;
}

/*
 * Allocate a feature object for load into a csdev.
 * memory allocated using the csdev->dev object using devm managed allocator.
 */
static struct cscfg_feature_csdev *
cscfg_alloc_csdev_feat(struct coresight_device *csdev, struct cscfg_feature_desc *feat_desc)
{
	struct cscfg_feature_csdev *feat = NULL;
	struct device *dev = csdev->dev.parent;
	int i;

	feat = devm_kzalloc(dev, sizeof(struct cscfg_feature_csdev), GFP_KERNEL);
	if (!feat)
		return NULL;

	/* parameters are optional - could be 0 */
	feat->nr_params = feat_desc->nr_params;

	/*
	 * if we need parameters, zero alloc the space here, the load routine in
	 * the csdev device driver will fill out some information according to
	 * feature descriptor.
	 */
	if (feat->nr_params) {
		feat->params = devm_kcalloc(dev, feat->nr_params,
					    sizeof(struct cscfg_parameter_csdev),
					    GFP_KERNEL);
		if (!feat->params)
			return NULL;

		/*
		 * fill in the feature reference in the param - other fields
		 * handled by loader in csdev.
		 */
		for (i = 0; i < feat->nr_params; i++)
			feat->params[i].feat = feat;
	}

	/*
	 * Always have registers to program - again the load routine in csdev device
	 * will fill out according to feature descriptor and device requirements.
	 */
	feat->nr_regs = feat_desc->nr_regs;
	feat->regs = devm_kcalloc(dev, feat->nr_regs,
				  sizeof(struct cscfg_reg_csdev), GFP_KERNEL);
	if (!feat->regs)
		return NULL;

	/* load the feature default values */
	feat->desc = feat_desc;
	feat->csdev = csdev;

	return feat;
}

/* load one feature into one coresight device */
static int cscfg_load_feat_csdev(struct coresight_device *csdev,
				 struct cscfg_feature_desc *feat_desc,
				 struct cscfg_csdev_feat_ops *ops)
{
	struct cscfg_feature_csdev *feat_csdev;
	int err;

	if (!ops->load_feat)
		return -EINVAL;

	feat_csdev = cscfg_alloc_csdev_feat(csdev, feat_desc);
	if (!feat_csdev)
		return -ENOMEM;

	/* load the feature into the device */
	err = ops->load_feat(csdev, feat_csdev);
	if (err)
		return err;

	/* add to internal csdev feature list & initialise using reset call */
	mutex_lock(&cscfg_csdev_mutex);
	list_add(&feat_csdev->node, &csdev->feature_csdev_list);
	cscfg_reset_feat(feat_csdev);
	mutex_unlock(&cscfg_csdev_mutex);

	return 0;
}

/*
 * Add feature to any matching devices - call with mutex locked.
 * Iterates through devices - any device that matches the feature will be
 * called to load it.
 */
static int cscfg_add_feat_to_csdevs(struct cscfg_feature_desc *feat_desc)
{
	struct cscfg_csdev_register *curr_item;
	int err;

	list_for_each_entry(curr_item, &cscfg_mgr->data.csdev_desc_list, item) {
		if (curr_item->match_info.match_flags & feat_desc->match_flags) {
			err = cscfg_load_feat_csdev(curr_item->csdev, feat_desc, &curr_item->ops);
			if (err)
				return err;
		}
	}
	return 0;
}

/* check feature list for a named feature - call with mutex locked. */
static bool cscfg_match_list_feat(const char *name)
{
	struct cscfg_feature_desc *curr_item;

	list_for_each_entry(curr_item, &cscfg_mgr->data.feat_desc_list, item) {
		if (strcmp(curr_item->name, name) == 0)
			return true;
	}
	return false;
}

/* check all feat needed for cfg are in the list - call with mutex locked. */
static int cscfg_check_feat_for_cfg(struct cscfg_config_desc *cfg_desc)
{
	int i;

	for (i = 0; i < cfg_desc->nr_refs; i++)
		if (!cscfg_match_list_feat(cfg_desc->refs[i].name))
			return -EINVAL;
	return 0;
}

/*
 * load feature - add to feature list.
 */
static int cscfg_load_feat(struct cscfg_feature_desc *feat_desc)
{
	int err;

	/* add feature to any matching registered devices */
	err = cscfg_add_feat_to_csdevs(feat_desc);
	if (err)
		return err;

	list_add(&feat_desc->item, &cscfg_mgr->data.feat_desc_list);

	return 0;
}

/*
 * load config into the system - validate used features exist then add to
 * config list.
 */
static int cscfg_load_config(struct cscfg_config_desc *cfg_desc)
{
	int err;

	/* validate features are present */
	err = cscfg_check_feat_for_cfg(cfg_desc);
	if (err)
		return err;

	/* add config to any matching registered device */
	err = cscfg_add_cfg_to_csdevs(cfg_desc);
	if (err)
		return err;

	/* add config to perf fs to allow selection */
	err = etm_perf_add_symlink_cscfg(to_device_cscfg(), cfg_desc);
	if (err)
		return err;

	list_add(&cfg_desc->item, &cscfg_mgr->data.config_desc_list);
	atomic_set(&cfg_desc->active_cnt, 0);
	return 0;
}

/* get a feature descriptor by name */
const struct cscfg_feature_desc *cscfg_get_named_feat_desc(const char *name)
{
	const struct cscfg_feature_desc *feat = NULL, *feat_item;

	mutex_lock(&cscfg_mutex);

	list_for_each_entry(feat_item, &cscfg_mgr->data.feat_desc_list, item) {
		if (strcmp(feat_item->name, name) == 0) {
			feat = feat_item;
			break;
		}
	}

	mutex_unlock(&cscfg_mutex);
	return feat;
}

static struct cscfg_feature_csdev *
cscfg_csdev_get_feat_from_desc(struct coresight_device *csdev,
			       struct cscfg_feature_desc *feat_desc)
{
	struct cscfg_feature_csdev *feat_csdev = NULL, *item;

	list_for_each_entry(item, &csdev->feature_csdev_list, node) {
		if (item->desc == feat_desc) {
			feat_csdev = item;
			break;
		}
	}
	return feat_csdev;
}

int cscfg_update_feat_param_val(struct cscfg_feature_desc *feat_desc,
				int param_idx, u64 value)
{
	int err = 0;
	struct cscfg_feature_csdev *feat_csdev;
	struct cscfg_csdev_register *item;

	mutex_lock(&cscfg_mutex);

	/* check if any config active & return busy */
	if (atomic_read(&cscfg_mgr->data.sys_active_cnt)) {
		err = -EBUSY;
		goto unlock_exit;
	}

	/* set the value */
	feat_desc->params[param_idx].value = value;

	/* update loaded instances.*/
	list_for_each_entry(item, &cscfg_mgr->data.csdev_desc_list, item) {
		feat_csdev = cscfg_csdev_get_feat_from_desc(item->csdev, feat_desc);
		if (feat_csdev)
			feat_csdev->params[param_idx].current_value = value;
	}

unlock_exit:
	mutex_unlock(&cscfg_mutex);
	return err;
}


/*
 * External API function to load feature and config sets.
 * Take a 0 terminated array of feature descriptors and/or configuration
 * descriptors and load into the system.
 * Features are loaded first to ensure configuration dependencies can be met.
 */
int cscfg_load_config_sets(struct cscfg_config_desc **cfg_descs,
			   struct cscfg_feature_desc **feat_descs)
{
	int err, i = 0;

	mutex_lock(&cscfg_mutex);

	/* load features first */
	if (feat_descs) {
		while (feat_descs[i]) {
			err = cscfg_load_feat(feat_descs[i]);
			if (err) {
				pr_err("coresight-syscfg: Failed to load feature %s\n",
				       feat_descs[i]->name);
				goto do_unlock;
			}
			cscfg_configfs_add_feature(feat_descs[i]);
			i++;
		}
	}

	/* next any configurations to check feature dependencies */
	i = 0;
	if (cfg_descs) {
		while (cfg_descs[i]) {
			err = cscfg_load_config(cfg_descs[i]);
			if (err) {
				pr_err("coresight-syscfg: Failed to load configuration %s\n",
				       cfg_descs[i]->name);
				goto do_unlock;
			}
			cscfg_configfs_add_config(cfg_descs[i]);
			i++;
		}
	}

do_unlock:
	mutex_unlock(&cscfg_mutex);
	return err;
}
EXPORT_SYMBOL_GPL(cscfg_load_config_sets);

/* Handle coresight device registration and add configs and features to devices */

/* iterate through config lists and load matching configs to device */
static int cscfg_add_cfgs_csdev(struct coresight_device *csdev,
				struct cscfg_match_desc *info)
{
	struct cscfg_config_desc *curr_item;
	int err = 0;

	list_for_each_entry(curr_item, &cscfg_mgr->data.config_desc_list, item) {
		err = cscfg_add_csdev_cfg(csdev, info, curr_item);
		if (err)
			break;
	}
	return err;
}

/* iterate through feature lists and load matching features to device */
static int cscfg_add_feats_csdev(struct coresight_device *csdev,
				 struct cscfg_match_desc *info,
				 struct cscfg_csdev_feat_ops *ops)
{
	struct cscfg_feature_desc *curr_item;
	int err = 0;

	if (!ops->load_feat)
		return -EINVAL;

	list_for_each_entry(curr_item, &cscfg_mgr->data.feat_desc_list, item) {
		if (curr_item->match_flags & info->match_flags) {
			err = cscfg_load_feat_csdev(csdev, curr_item, ops);
			if (err)
				break;
		}
	}
	return err;
}

/* Add coresight device to list and copy its matching info */
static int cscfg_list_add_csdev(struct coresight_device *csdev,
				struct cscfg_match_desc *info,
				struct cscfg_csdev_feat_ops *ops)
{
	struct cscfg_csdev_register *list_entry;

	/* allocate the list entry structure */
	list_entry = kzalloc(sizeof(struct cscfg_csdev_register), GFP_KERNEL);
	if (!list_entry)
		return -ENOMEM;

	list_entry->csdev = csdev;
	list_entry->match_info.match_flags = info->match_flags;
	list_entry->ops.load_feat = ops->load_feat;
	list_add(&list_entry->item, &cscfg_mgr->data.csdev_desc_list);

	INIT_LIST_HEAD(&csdev->feature_csdev_list);
	INIT_LIST_HEAD(&csdev->config_csdev_list);
	cscfg_mgr->data.nr_csdev++;

	return 0;
}

/* remove a coresight device from the list and free data */
static void cscfg_list_remove_csdev(struct coresight_device *csdev)
{
	struct cscfg_csdev_register *curr_item, *tmp;

	list_for_each_entry_safe(curr_item, tmp, &cscfg_mgr->data.csdev_desc_list, item) {
		if (curr_item->csdev == csdev) {
			list_del(&curr_item->item);
			kfree(curr_item);
			cscfg_mgr->data.nr_csdev--;
			break;
		}
	}
}

/* register a coresight device with the syscfg api */
int cscfg_register_csdev(struct coresight_device *csdev,
			 struct cscfg_match_desc *info,
			 struct cscfg_csdev_feat_ops *ops)
{
	int ret = 0;

	mutex_lock(&cscfg_mutex);

	/* add device to list of registered devices  */
	ret = cscfg_list_add_csdev(csdev, info, ops);
	if (ret)
		goto reg_csdev_unlock;

	/* now load any registered features and configs matching the device. */
	ret = cscfg_add_feats_csdev(csdev, info, ops);
	if (ret) {
		cscfg_list_remove_csdev(csdev);
		goto reg_csdev_unlock;
	}

	ret = cscfg_add_cfgs_csdev(csdev, info);
	if (ret) {
		cscfg_list_remove_csdev(csdev);
		goto reg_csdev_unlock;
	}

	pr_info("CSCFG registered %s", dev_name(&csdev->dev));

reg_csdev_unlock:
	mutex_unlock(&cscfg_mutex);
	return ret;
}
EXPORT_SYMBOL_GPL(cscfg_register_csdev);

/* remove coresight device and update counts - syscfg device at 0 */
void cscfg_unregister_csdev(struct coresight_device *csdev)
{
	struct cscfg_csdev_register *curr_item, *tmp;

	mutex_lock(&cscfg_mutex);
	list_for_each_entry_safe(curr_item, tmp, &cscfg_mgr->data.csdev_desc_list, item) {
		if (curr_item->csdev == csdev) {
			list_del(&curr_item->item);
			kfree(curr_item);
			cscfg_mgr->data.nr_csdev--;
			break;
		}
	}
	mutex_unlock(&cscfg_mutex);
}
EXPORT_SYMBOL_GPL(cscfg_unregister_csdev);

void cscfg_csdev_reset_feats(struct coresight_device *csdev)
{
	struct cscfg_feature_csdev *feat;

	mutex_lock(&cscfg_csdev_mutex);
	if (list_empty(&csdev->feature_csdev_list))
		goto unlock_exit;

	list_for_each_entry(feat, &csdev->feature_csdev_list, node)
		cscfg_reset_feat(feat);

unlock_exit:
	mutex_unlock(&cscfg_csdev_mutex);
}
EXPORT_SYMBOL_GPL(cscfg_csdev_reset_feats);

/**
 * Mark a config descriptor as active.
 * This will be seen when csdev devices are activated in the system.
 *
 * Selection by hash value - generated from the configuration name when it
 * was loaded and added to the cs_etm/configurations file system for selection
 * by perf.
 *
 * @cfg_hash: Hash value of the selected configuration name.
 */
int cscfg_activate_config(unsigned long cfg_hash)
{
	struct cscfg_config_desc *curr_item, *match_item = 0;

	mutex_lock(&cscfg_mutex);

	list_for_each_entry(curr_item, &cscfg_mgr->data.config_desc_list, item) {
		if ((unsigned long)curr_item->id_ea->var == cfg_hash) {
			match_item = curr_item;
			atomic_inc(&cscfg_mgr->data.sys_active_cnt);
			break;
		}
	}
	mutex_unlock(&cscfg_mutex);

	if (!match_item)
		return -EINVAL;

	dev_dbg(to_device_cscfg(), "Activate config %s.\n", match_item->name);

	/* mark the descriptors as active so enable config will use them */
	mutex_lock(&cscfg_csdev_mutex);
	atomic_inc(&match_item->active_cnt);
	mutex_unlock(&cscfg_csdev_mutex);

	return 0;
}
EXPORT_SYMBOL_GPL(cscfg_activate_config);

void cscfg_deactivate_config(unsigned long cfg_hash)
{
	struct cscfg_config_desc *curr_item, *match_item = 0;

	mutex_lock(&cscfg_mutex);

	list_for_each_entry(curr_item, &cscfg_mgr->data.config_desc_list, item) {
		if ((unsigned long)curr_item->id_ea->var == cfg_hash) {
			match_item = curr_item;
			break;
		}
	}
	mutex_unlock(&cscfg_mutex);
	if (!match_item)
		return;

	dev_dbg(to_device_cscfg(), "Deactivate config %s.\n", match_item->name);

	mutex_lock(&cscfg_csdev_mutex);
	atomic_dec(&match_item->active_cnt);
	mutex_unlock(&cscfg_csdev_mutex);

	atomic_dec(&cscfg_mgr->data.sys_active_cnt);
}
EXPORT_SYMBOL_GPL(cscfg_deactivate_config);

/* Find and program any active config for the supplied device.*/
int cscfg_csdev_enable_active_config(struct coresight_device *csdev,
				     unsigned long id_hash, int preset)
{
	struct cscfg_config_csdev *cfg = NULL, *item;
	const struct cscfg_config_desc *desc;
	int err = 0;

	/* quickly check global count */
	if (!atomic_read(&cscfg_mgr->data.sys_active_cnt))
		return 0;

	mutex_lock(&cscfg_csdev_mutex);
	list_for_each_entry(item, &csdev->config_csdev_list, node) {
		desc = item->desc;
		if ((atomic_read(&desc->active_cnt)) &&
		    ((unsigned long)desc->id_ea->var == id_hash)) {
			cfg = item;
			break;
		}
	}
	if (cfg) {
		err = cscfg_csdev_enable_config(cfg, preset);
		if (!err)
			csdev->active_cfg_ctxt = (void *)cfg;
	}
	mutex_unlock(&cscfg_csdev_mutex);
	return err;
}
EXPORT_SYMBOL_GPL(cscfg_csdev_enable_active_config);

/* save and disable the active config for the device */
void cscfg_csdev_disable_active_config(struct coresight_device *csdev)
{
	struct cscfg_config_csdev *cfg;

	mutex_lock(&cscfg_csdev_mutex);
	cfg = (struct cscfg_config_csdev *)csdev->active_cfg_ctxt;
	if (cfg)
		cscfg_csdev_disable_config(cfg);
	mutex_unlock(&cscfg_csdev_mutex);
}
EXPORT_SYMBOL_GPL(cscfg_csdev_disable_active_config);

/* Initialise system configuration management device. */

struct device *to_device_cscfg(void)
{
	return cscfg_mgr ? &cscfg_mgr->dev : NULL;
}

/* Must have a release function or the kernel will complain on module unload */
void cscfg_dev_release(struct device *dev)
{
	cscfg_configfs_release(cscfg_mgr);
	kfree(cscfg_mgr);
	cscfg_mgr = NULL;
}

/* a device is needed to "own" some kernel elements such as sysfs entries.  */
int cscfg_create_device(void)
{
	struct device *dev;
	int err = -ENOMEM;

	mutex_lock(&cscfg_mutex);
	if (cscfg_mgr) {
		err = -EINVAL;
		goto create_dev_exit_unlock;
	}

	cscfg_mgr = kzalloc(sizeof(struct cscfg_manager), GFP_KERNEL);
	if (!cscfg_mgr)
		goto create_dev_exit_unlock;

	/* setup the device */
	dev = to_device_cscfg();
	dev->release = cscfg_dev_release;
	dev->init_name = "system_cfg";

	err = device_register(dev);

	if (err)
		cscfg_dev_release(dev);

create_dev_exit_unlock:
	mutex_unlock(&cscfg_mutex);
	return err;
}

void cscfg_clear_device(void)
{
	struct cscfg_config_desc *cfg_desc;

	mutex_lock(&cscfg_mutex);
	list_for_each_entry(cfg_desc, &cscfg_mgr->data.config_desc_list, item) {
		etm_perf_del_symlink_cscfg(cfg_desc);
	}
	device_unregister(to_device_cscfg());
	mutex_unlock(&cscfg_mutex);
}

/* Initialise system config management API device  */
int __init cscfg_init(void)
{
	int err = 0;

	err = cscfg_create_device();
	if (err)
		return err;

	err = cscfg_configfs_init(cscfg_mgr);
	if (err)
		goto exit_dev_clear;

	INIT_LIST_HEAD(&cscfg_mgr->data.csdev_desc_list);
	INIT_LIST_HEAD(&cscfg_mgr->data.feat_desc_list);
	INIT_LIST_HEAD(&cscfg_mgr->data.config_desc_list);
	cscfg_mgr->data.nr_csdev = 0;
	atomic_set(&cscfg_mgr->data.sys_active_cnt, 0);

	dev_info(to_device_cscfg(), "CoreSight Configuration manager initialised");
	return 0;

exit_dev_clear:
	cscfg_clear_device();
	return err;
}

void __exit cscfg_exit(void)
{
	cscfg_clear_device();
}
