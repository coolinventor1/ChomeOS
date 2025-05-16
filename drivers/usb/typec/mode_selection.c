// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright 2025 Google LLC.
 */

#include <linux/usb/typec_altmode.h>
#include <linux/slab.h>
#include "mode_selection.h"
#include "class.h"

static const char * const mode_names[TYPEC_MODE_MAX] = {
	[TYPEC_DP_ALTMODE] = "DP",
	[TYPEC_TBT_ALTMODE] = "TBT",
	[TYPEC_USB4_MODE] = "USB4",
};

/*
 * Default priority order, used if the user's configuration is entirely
 * absent or partially defined, in which case it completes the list.
 */
static const char * const default_priorities = "USB4 TBT DP";

/* -------------------------------------------------------------------------- */
/* port 'mode_priorities' attribute */
static int typec_mode_parse_priority_string(
	const char *str, const size_t size, enum typec_mode_type *list)
{
	const bool user_settings = list[0] == TYPEC_MODE_MAX;
	char *buf, *ptr;
	char *token;
	int ret = -EINVAL;

	buf = kmalloc(size + 1, GFP_KERNEL);
	if (!buf)
		return -ENOMEM;

	strscpy(buf, str, size + 1);
	strreplace(buf, '\n', ' ');
	ptr = buf;

	while ((token = strsep(&ptr, " "))) {
		if (strlen(token)) {
			enum typec_mode_type mode;

			for (mode = 0; mode < TYPEC_MODE_MAX; mode++)
				if (mode_names[mode] && !strcmp(token, mode_names[mode]))
					break;
			if (mode == TYPEC_MODE_MAX)
				goto mode_parse_exit;

			for (int i = 0; i < TYPEC_MODE_MAX; i++) {
				if (list[i] == TYPEC_MODE_MAX) {
					list[i] = mode;
					break;
				}
				if (list[i] == mode) {
					if (user_settings)
						goto mode_parse_exit;
					break;
				}
			}
		}
	}
	ret = 0;

mode_parse_exit:
	kfree(buf);

	return ret;
}

int typec_mode_priorities_set(struct typec_port *port,
		const char *user_priorities, const size_t size)
{
	enum typec_mode_type list[TYPEC_MODE_MAX];
	int ret;

	for (int i = 0; i < TYPEC_MODE_MAX; i++)
		list[i] = TYPEC_MODE_MAX;

	ret = typec_mode_parse_priority_string(user_priorities, size, list);
	if (!ret)
		ret = typec_mode_parse_priority_string(
			default_priorities, strlen(default_priorities), list);

	if (!ret)
		for (int i = 0; i < TYPEC_MODE_MAX; i++)
			port->mode_priority_list[i] = list[i];

	return ret;
}

static int port_altmode_supported(struct device *dev, void *data)
{
	if (!strcmp(dev->type->name, ALTERNATE_MODE_DEVICE_TYPE_NAME)) {
		struct typec_altmode *alt = to_typec_altmode(dev);
		const enum typec_mode_type mode = *(enum typec_mode_type *)data;

		if (mode == typec_svid_to_altmode(alt->svid))
			return 1;
	}
	return 0;
}

static bool port_mode_supported(struct typec_port *port,
	enum typec_mode_type mode)
{
	if (mode >= TYPEC_MODE_MAX || !mode_names[mode])
		return false;
	if (mode == TYPEC_USB4_MODE)
		return !!(port->cap->usb_capability & USB_CAPABILITY_USB4);
	return device_for_each_child(&port->dev, &mode, port_altmode_supported);
}

int typec_mode_priorities_get(struct typec_port *port, char *buf)
{
	ssize_t count = 0;

	for (int i = 0; i < TYPEC_MODE_MAX; i++) {
		enum typec_mode_type mode = port->mode_priority_list[i];

		if (port_mode_supported(port, mode))
			count += sysfs_emit_at(buf, count, "%s ", mode_names[mode]);
	}

	return count + sysfs_emit_at(buf, count, "\n");
}
