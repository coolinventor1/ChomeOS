/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2020 Linaro Limited, All rights reserved.
 * Author: Mike Leach <mike.leach@linaro.org>
 */

#ifndef _CORESIGHT_CORESIGHT_CONFIG_H
#define _CORESIGHT_CORESIGHT_CONFIG_H

#include <linux/coresight.h>
#include <linux/types.h>

/* CoreSight Configuration Management - component and system wide configuration */

/*
 * Register type flags for register value descriptor:
 * describe how the value is interpreted, and handled.
 */
#define CS_CFG_REG_TYPE_STD		0x80	/* reg is standard reg */
#define CS_CFG_REG_TYPE_RESOURCE	0x40	/* reg is a resource */
#define CS_CFG_REG_TYPE_VAL_PARAM	0x08	/* reg value uses param */
#define CS_CFG_REG_TYPE_VAL_MASK	0x04	/* reg value bit masked */
#define CS_CFG_REG_TYPE_VAL_64BIT	0x02	/* reg value 64 bit */
#define CS_CFG_REG_TYPE_VAL_SAVE	0x01	/* reg value save on disable */

/*
 * flags defining what device class a feature will match to when processing a
 * system configuration - used by config data and devices.
 */
#define	CS_CFG_MATCH_CLASS_SRC_ALL	0x0001	/* match any source */
#define CS_CFG_MATCH_CLASS_SRC_ETM4	0x0002	/* match any ETMv4 device */

/* flags defining device instance matching - used in config match desc data. */
#define CS_CFG_MATCH_INST_ANY		0x80000000 /* any instance of a class */

/*
 * Limit number of presets in a configuration
 * This is related to the number of bits (4) we use to select the preset on
 * the perf command line. Preset 0 is always none selected.
 * See PMU_FORMAT_ATTR(preset, "config:0-3") in coresight-etm-perf.c
 */
#define CS_CFG_CONFIG_PRESET_MAX 15

/**
 * Parameter descriptor for a device feature.
 *
 * @name:  Name of parameter.
 * @value: Initial or default value.
 */
struct cscfg_parameter_desc {
	const char *name;
	u64 value;
};

/**
 * Representation of register value and a descriptor of register usage.
 *
 * Used as a descriptor in the feature descriptors.
 * Used as a value in when in a feature loading into a csdev.
 *
 * Supports full 64 bit register value, or 32 bit value with optional mask
 * value.
 *
 * @type:	define register usage and interpretation.
 * @offset:	the address offset for register in the hardware device (per device specification).
 * @hw_info:	optional hardware device type specific information. (ETM / CTI specific etc)
 * @val64:	64 bit value.
 * @val32:	32 bit value.
 * @mask32:	32 bit mask when using 32 bit value to access device register.
 */
struct cscfg_regval_desc {
	struct {
		u32 type:8;
		u32 offset:12;
		u32 hw_info:12;
	};
	union {
		u64 val64;
		struct {
			u32 val32;
			u32 mask32;
		};
	};
};

/**
 * Device feature descriptor - combination of registers and parameters to
 * program a device to implement a specific complex function.
 *
 * @name:	feature name.
 * @brief:	brief description of the feature.
 * @item:	List entry.
 * @match_flags: matching information if loading into a device
 * @nr_params:  number of parameters used.
 * @params:	array of parameters used.
 * @nr_regs:	number of registers used.
 * @reg:	array of registers used.
 */
struct cscfg_feature_desc {
	const char *name;
	const char *brief;
	struct list_head item;
	u32 match_flags;
	int nr_params;
	struct cscfg_parameter_desc *params;
	int nr_regs;
	struct cscfg_regval_desc *regs;
};

/**
 * Match descriptor - Device / feature matching when loading into devices
 *
 * Used by loading configurations to define which class or specific devices
 * they want to match used features to, and registered devices to specify which
 * matching class and information they support.
 *
 * The load process uses these matching pairs to load feature instances into
 * matching devices.
 *
 * @match_flags:	used to match to a particular class of device.
 *
 */
struct cscfg_match_desc {
	u32 match_flags;
};

/**
 * Descriptor for features referenced by a configuration.
 *
 * @name:	name of feature to use. Match against the @name in struct
 *		cscfg_feature_desc.
 * @match:	match info for the feature when used in this configuration -
 *		may be all devices of a class or a specific device in that class.
 */
struct cscfg_config_feat_ref {
	const char *name;
	struct cscfg_match_desc match;
};

/**
 * Configuration descriptor - describes selectable system configuration.
 *
 * A configuration describes device features in use, and may provide preset
 * values for the parameters in those features.
 *
 * A single set of presets is the sum of the parameters declared by
 * all the features in use - this value is @nr_total_params.
 *
 * @name:	name of the configuration - used for selection.
 * @brief:	description of the purpose of the configuration.
 * @item:	list entry.
 * @nr_refs:	Number of features used in this configuration.
 * @refs:	references to features used in this configuration..
 * @nr_presets:	Number of sets of presets supplied by this configuration.
 * @nr_total_params: Sum of all parameters declared by used features
 * @presets:	Array of preset values.
 * @id_ea:	Extended attribute for perf configid value
 * @event_ea:	Extended attribute for perf event value
 * @active_cnt: ref count for activate on this configuration.
 */
struct cscfg_config_desc {
	const char *name;
	const char *brief;
	struct list_head item;
	int nr_refs;
	struct cscfg_config_feat_ref *refs;
	int nr_presets;
	int nr_total_params;
	const u64 *presets; /* nr_presets * nr_total_params */
	struct dev_ext_attribute *id_ea;
	struct dev_ext_attribute *event_ea;
	atomic_t active_cnt;
};

/**
 * config register instance - part of a loaded feature.
 *                            maps register values to csdev driver structures
 *
 * @value:	value to use when setting feature on device / store for
 *		readback of volatile values.
 * @drv_store:	pointer to internal driver element used to set the value
 *		in hardware.
 */
struct cscfg_reg_csdev {
	struct cscfg_regval_desc value;
	void *drv_store;
};

/**
 * config parameter instance - part of a loaded feature.
 *
 * @feat:		parent feature
 * @reg:		register value updated by this parameter.
 * @current_value:	current value of parameter - may be set by user via
 *			sysfs, or modified during device operation.
 * @val64:		true if 64 bit value
 */
struct cscfg_parameter_csdev {
	struct cscfg_feature_csdev *feat;
	struct cscfg_reg_csdev *reg;
	u64 current_value;
	bool val64;
};

/**
 * Feature instance loaded into a CoreSight device.
 *
 * When a feature is loaded into a specific device, then this structure holds
 * the connections between the register / parameter values used and the
 * internal data structures that are written when the feature is enabled.
 *
 * Since applying a feature modifies internal data structures in the device,
 * then we have a reference to the device spinlock to protect access to these
 * structures (@csdev_spinlock).
 *
 * @desc:		pointer to the static descriptor for this feature.
 * @csdev:		parent CoreSight device instance.
 * @node:		list entry into feature list for this device.
 * @csdev_spinlock:	device spinlock from csdev instance..
 * @nr_params:		number of parameters.
 * @params:		current parameter values on this device
 * @nr_regs:		number of registers to be programmed.
 * @regs:		Programming details for the registers
 */
struct cscfg_feature_csdev {
	const struct cscfg_feature_desc *desc;
	struct coresight_device *csdev;
	struct list_head node;
	spinlock_t *csdev_spinlock;
	int nr_params;
	struct cscfg_parameter_csdev *params;
	int nr_regs;
	struct cscfg_reg_csdev *regs;
};

/**
 * Configuration instance when loaded into a CoreSight device.
 *
 * The instance contains references to loaded features on this device that are
 * used by the configuration.
 *
 * @desc:	reference to the descriptor for this configuration
 * @csdev:	parent coresight device for this configuration instance.
 * @node:	list entry within the coresight device
 * @nr_feat:	Number of features on this device that are used in the
 *		 configuration.
 * @feats:	reference to the device features to enable.
 * @enabled:	true if configuration is enabled on this device.
 */
struct cscfg_config_csdev {
	const struct cscfg_config_desc *desc;
	struct coresight_device *csdev;
	struct list_head node;
	int nr_feat;
	struct cscfg_feature_csdev **feats;
	bool enabled;
};

/**
 * Coresight device operations.
 *
 * Registered coresight devices provide these operations to manage feature
 * instances compatible with the device hardware and drivers
 *
 * @load_feat:	Pass a feature descriptor into the device and create the
 *		loaded feature instance (struct cscfg_feature_csdev).
 */
struct cscfg_csdev_feat_ops {
	int (*load_feat)(struct coresight_device *csdev,
			 struct cscfg_feature_csdev *feat);
};

/* coresight config helper functions*/

/* enable / disable config on a device - called with appropriate locks set.*/
int cscfg_csdev_enable_config(struct cscfg_config_csdev *cfg, int preset);
void cscfg_csdev_disable_config(struct cscfg_config_csdev *cfg);

/* reset a feature to default values */
void cscfg_reset_feat(struct cscfg_feature_csdev *feat);

#endif /* _CORESIGHT_CORESIGHT_CONFIG_H */
