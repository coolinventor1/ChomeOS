// SPDX-License-Identifier: GPL-2.0-or-later

#define pr_fmt(fmt) "MANATEE: " fmt

#include <linux/err.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/manatee.h>
#include <linux/types.h>

#define MANATEE_ATTR_RO(_name) \
static struct manatee_sysfs_attr  _name##_attr = __ATTR_RO(_name)

#define MANATEE_ATTR_RW(_name) \
static struct manatee_sysfs_attr _name##_attr = \
	__ATTR(_name, 0644, _name##_show, _name##_store)

struct manatee_sysfs_attr {
	struct attribute attr;
	ssize_t (*show)(struct manatee_sysfs_attr *, char *);
	ssize_t (*store)(struct manatee_sysfs_attr *, const char *, size_t);
	void *hyp_attr_data;
};

static struct kobject *manatee_hyp_kobj;
enum manatee_domain_type __ro_after_init manatee_domain_type = MANATEE_NATIVE;

static int __init manatee_parse_param(char *str)
{
	if (!strncmp(str, "hyp", 3)) {
		manatee_domain_type = MANATEE_HYP;
	} else if (!strncmp(str, "chromeos", 7)) {
		manatee_domain_type = MANATEE_CHROMEOS;
	} else if (!strncmp(str, "sibling", 7)) {
		manatee_domain_type = MANATEE_SIBLING;
	} else {
		pr_err("Unknown option `%s'\n", str);
	}

	return 0;
}
early_param("manatee", manatee_parse_param);

static ssize_t type_show(struct manatee_sysfs_attr *attr, char *buffer)
{
	return sprintf(buffer, "manatee\n");
}

MANATEE_ATTR_RO(type);

static int __init manatee_sysfs_type_init(void)
{
	return sysfs_create_file(manatee_hyp_kobj, &type_attr.attr);
}

static ssize_t mode_show(struct manatee_sysfs_attr *attr, char *buffer)
{
	const char *type;

	switch (manatee_domain_type) {
	case MANATEE_NATIVE:
		type = "native";
		break;
	case MANATEE_HYP:
		type = "hypervisor";
		break;
	case MANATEE_CHROMEOS:
		type = "chromeos";
		break;
	case MANATEE_SIBLING:
		type = "sibling";
		break;
	default:
		return -EINVAL;
	}

	return sprintf(buffer, "%s\n", type);
}

MANATEE_ATTR_RO(mode);

static int __init manatee_sysfs_guest_type_init(void)
{
	return sysfs_create_file(manatee_hyp_kobj, &mode_attr.attr);
}

static int __init manatee_sysfs_init(void)
{
	int ret;

	if (!manatee_domain())
		return -ENODEV;

	manatee_hyp_kobj = kobject_create_and_add("manatee", NULL);
	if (!manatee_hyp_kobj)
		return -ENOMEM;

	ret = manatee_sysfs_type_init();
	if (ret)
		goto out;
	ret = manatee_sysfs_guest_type_init();
	if (ret)
		goto guest_type_out;

	return 0;

guest_type_out:
	sysfs_remove_file(manatee_hyp_kobj, &type_attr.attr);
out:
	return ret;
}
device_initcall(manatee_sysfs_init);
