// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":ccci_core:%s: " fmt, __func__

#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/module.h>

#include "ccci_core.h"
#include "../fsm/ccci_fsm.h"
#include "../port/ccci_port.h"
#include "../ccci_core/modem_sys.h"

#define CCCI_SYSFS_NAME "ccci"

static void *dev_class;
static bool brom_dl_flag;
static bool md_enabled;
static unsigned int ccci_port_ver = 6;

bool get_brom_dl_flag(void)
{
	return brom_dl_flag;
}

static ssize_t md_en_show(struct device *dev, struct device_attribute *attr,
			  char *buf)
{
	return sprintf(buf, "%s\n", md_enabled ? "Enabled" : "Disabled");
}

static ssize_t version_show(struct device *dev, struct device_attribute *attr,
			    char *buf)
{
	return sprintf(buf, "%u\n", ccci_port_ver);
}

static DEVICE_ATTR_RO(md_en);
static DEVICE_ATTR_RO(version);

static struct attribute *ccci_default_attrs[] = {
	&dev_attr_md_en.attr,
	&dev_attr_version.attr,
	NULL
};

static const struct attribute_group ccci_default_group = {
	.name = CCCI_SYSFS_NAME,
	.attrs = ccci_default_attrs,
};

static ssize_t parameter_show(struct device *dev, struct device_attribute *attr,
			      char *buf)
{
	ssize_t count;

	count = snprintf(buf, 20, "modem parameter:\n");
	count += snprintf(buf + count, 20, "brom_dl_flag=%d\n", brom_dl_flag);

	return count;
}

static ssize_t parameter_store(struct device *dev, struct device_attribute *attr,
			       const char *buf, size_t count)
{
	char id = *buf - '0';

	switch (id) {
	case 1:
		dev_info(dev, "set brom dl flag\n");
		brom_dl_flag = true;
		break;
	case 2:
		dev_info(dev, "clear brom dl flag\n");
		brom_dl_flag = false;
		break;
	default:
		break;
	}
	return count;
}

static DEVICE_ATTR_RW(parameter);

static struct attribute *ccci_md_default_attrs[] = {
	&dev_attr_parameter.attr,
	NULL
};

static struct attribute_group ccci_md_grp = {
	.name = "mdsys",
	.attrs = ccci_md_default_attrs,
};

void sysfs_add_modem(struct device *dev)
{
	int err;
	struct attribute_group *tmp_grp = &ccci_md_grp;

	err = devm_device_add_group(dev, tmp_grp);
	if (err)
		dev_err(dev, "fail to add modem sysfs %d\n", err);
}

int common_sysfs_init(struct device *dev)
{
	int ret;

	ret = devm_device_add_group(dev, &ccci_default_group);
	if (ret)
		dev_err(dev, "failed to create sysfs: %d\n", ret);

	return ret;
}

int ccci_register_dev_node(const char *name, int major_id, int minor)
{
	int ret = 0;
	dev_t dev_n;
	struct device *dev;

	dev_n = MKDEV(major_id, minor);
	dev = device_create(dev_class, NULL, dev_n, NULL, "%s", name);

	if (IS_ERR(dev))
		ret = PTR_ERR(dev);

	return ret;
}

void ccci_unregister_dev_node(int major_id, int minor)
{
	device_destroy(dev_class, MKDEV(major_id, minor));
}

int ccci_init(void)
{
	md_enabled = true;

	dev_class = class_create(THIS_MODULE, "ccci_node");
	ccci_subsys_bm_init();

	return 0;
}

void ccci_uninit(void)
{
	ccci_subsys_bm_uninit();

	if (dev_class) {
		class_destroy(dev_class);
		dev_class = NULL;
	}
	md_enabled = false;
}

module_param(brom_dl_flag, bool, 0644);
MODULE_PARM_DESC(brom_dl_flag, "control dl behavior\n");
