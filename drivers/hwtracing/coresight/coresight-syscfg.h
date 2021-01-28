/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Coresight system configuration driver.
 */

#ifndef CORESIGHT_SYSCFG_H
#define CORESIGHT_SYSCFG_H

#include <linux/configfs.h>
#include <linux/coresight.h>
#include <linux/device.h>

#include "coresight-config.h"

/**
 * System configuration manager API data.
 *
 * @csdev_list:		List of coresight devices registered with the configuration manager.
 * @feat_desc_list:	List of feature descriptors to load into registered devices.
 * @config_desc_list:	List of system configuration descriptors to load into registered devices.
 * @nr_csdev:		Number of registered devices with the cscfg system
 * @sys_active_cnt:	Total number of active config descriptor references.
 */
struct cscfg_api_data {
	struct list_head csdev_desc_list;
	struct list_head feat_desc_list;
	struct list_head config_desc_list;
	int nr_csdev;
	atomic_t sys_active_cnt;
};

/**
 * List entry for Coresight devices that are registered as supporting complex
 * config operations.
 *
 * @csdev:	The registered device.
 * @match_info: The matching type information.
 * @ops:	Operations supported by the registered device.
 * @item:	list entry.
 */
struct cscfg_csdev_register {
	struct coresight_device *csdev;
	struct cscfg_match_desc match_info;
	struct cscfg_csdev_feat_ops ops;
	struct list_head item;
};

/* internal core operations for cscfg */
int __init cscfg_init(void);
void __exit cscfg_exit(void);
int cscfg_preload(void);
const struct cscfg_feature_desc *cscfg_get_named_feat_desc(const char *name);
int cscfg_update_feat_param_val(struct cscfg_feature_desc *feat_desc,
				int param_idx, u64 value);


/* syscfg manager external API */
int cscfg_load_config_sets(struct cscfg_config_desc **cfg_descs,
			   struct cscfg_feature_desc **feat_descs);
int cscfg_register_csdev(struct coresight_device *csdev,
			 struct cscfg_match_desc *info,
			 struct cscfg_csdev_feat_ops *ops);
void cscfg_unregister_csdev(struct coresight_device *csdev);
int cscfg_activate_config(unsigned long cfg_hash);
void cscfg_deactivate_config(unsigned long cfg_hash);
void cscfg_csdev_reset_feats(struct coresight_device *csdev);
int cscfg_csdev_enable_active_config(struct coresight_device *csdev,
				     unsigned long id_hash, int preset);
void cscfg_csdev_disable_active_config(struct coresight_device *csdev);

/**
 * System configuration manager device.
 *
 * Need a device to 'own' some coresight system wide sysfs entries in
 * perf events, configfs etc.
 *
 * @dev:	The device.
 * @data:	The API data.
 * @cfgfs_subsys: configfs subsystem used to manage configurations.
 */
struct cscfg_manager {
	struct device dev;
	struct cscfg_api_data data;
	struct configfs_subsystem cfgfs_subsys;
};

/* get reference to dev in cscfg_manager */
struct device *to_device_cscfg(void);

#endif /* CORESIGHT_SYSCFG_H */
