// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright 2025 Google LLC.
 */

#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/usb/typec_altmode.h>
#include "class.h"

static const char *altmode_names[] = {"DP", "TBT", "USB4"};

int set_mode_priority(struct typec_port *port, const char *buf)
{
	int i, j;
	int priority[TYPEC_ALTMODE_MAX] = {-1, -1, -1};

	for (i = 0; i < TYPEC_ALTMODE_MAX; i++) {
		char *endptr;
		char *ptr = strstr(buf, altmode_names[i]);
		if (ptr) {
			ptr += strlen(altmode_names[i]);
			priority[i] = simple_strtol(ptr + 1, &endptr, 10);

			if (*ptr != '=' || endptr - ptr <= 1 || priority[i] < -1)
				return -EINVAL;
			if (priority[i] >= 0) {
				for (j = 0; j < i; j++) {
					if (priority[i] == priority[j])
						return -EINVAL;
				}
			}
		}
	}

	for (i = 0; i < TYPEC_ALTMODE_MAX; i++)
		port->priority[i] = priority[i];

	return 0;
}

int get_mode_priority(struct typec_port *port, char *buf)
{
	ssize_t count = 0;
	int i;

	for (i = 0; i < TYPEC_ALTMODE_MAX; i ++) {
		if (i != TYPEC_ALTMODE_USB4 ||
				port->cap->usb_capability & USB_CAPABILITY_USB4)
			count += sysfs_emit_at(buf, count, "%s=%d ",
				altmode_names[i], port->priority[i]);
	}
	count += sysfs_emit_at(buf, count, "\n");

	return count;
}

static int enter_altmode(struct device *dev, void *data)
{
	const int mode = *(int*)data;
	const u16 svid = (mode == TYPEC_ALTMODE_DP) ? 0xFF01 :
					(mode == TYPEC_ALTMODE_TBT) ? 0x8087 : 0;

	if (!strcmp(dev->type->name, ALTERNATE_MODE_DEVICE_TYPE_NAME)) {
		struct typec_altmode *alt = to_typec_altmode(dev);
		if (alt->svid == svid && alt->ops && alt->ops->activate) {
			const int ret = alt->ops->activate(alt, true);
printk("___%s %s 0x%x ret %d\n", __func__, dev_name(dev), svid, ret);
			return ret ? : 1;
		}
	}
	return 0;
}

void typec_run_mode_selection_work(struct work_struct *work)
{
	struct typec_partner *partner = container_of(work, struct typec_partner,
						  mode_selection_work);
	int activate_result = -ENODEV;

	while (activate_result) {
		int mode = TYPEC_ALTMODE_MAX;
		int n;

			// 1. Try next mode
		for (n = 0; n < TYPEC_ALTMODE_MAX && 
			partner->altmode_sequence[n] != TYPEC_ALTMODE_MAX; n++)
			mode = partner->altmode_sequence[n];
		if (mode == TYPEC_ALTMODE_MAX)
			break;

		if (mode == TYPEC_ALTMODE_USB4) {
			struct typec_port *port = to_typec_port(partner->dev.parent);

			if (!port->ops || !port->ops->enter_usb_mode)
				continue;
			activate_result = port->ops->enter_usb_mode(port, USB_MODE_USB4);
		} else {
			const int res = device_for_each_child(&partner->dev, &mode,
								enter_altmode);
			activate_result = (res == 1) ? 0 : (res == 0)? -ENODEV : res;
		}

printk("________%s trying to enter %d mode ret %d\n", __func__, mode, activate_result);
		if (activate_result) {
			// 2. Save result
			//      ....
			partner->altmode_sequence[n-1] = TYPEC_ALTMODE_MAX;
		}
	}
}

void typec_mode_selection_callback(struct typec_partner *partner, int result)
{
printk("________%s result %d\n", __func__, result);
	// 1. Save result
	//     ...
	if (result) {
	// 2. Try next mode
		if (partner->altmode_sequence[0] != TYPEC_ALTMODE_MAX)
			schedule_work(&partner->mode_selection_work);
	}
}
EXPORT_SYMBOL_GPL(typec_mode_selection_callback);

int typec_run_mode_selection(struct typec_partner *partner)
{
	struct typec_port *port = to_typec_port(partner->dev.parent);
	int priority[TYPEC_ALTMODE_MAX];
	int mode = -1;
	int n = 0;
	int i;

	for (i = 0; i < TYPEC_ALTMODE_MAX; i++)
		priority[i] = (test_bit(i, &partner->altmodes)) ?
						port->priority[i] : -1;

	while(mode != TYPEC_ALTMODE_MAX) {
		int max_priority = -1;

		mode = TYPEC_ALTMODE_MAX;
		for (i = 0; i < TYPEC_ALTMODE_MAX; i++) {
			if (priority[i] > max_priority) {
				max_priority = priority[i];
				mode = i;
			}
		}
		if (mode != TYPEC_ALTMODE_MAX)
			priority[mode] = -1;

		partner->altmode_sequence[n++] = mode;
printk("___put %d mode\n", mode);
	}

	INIT_WORK(&partner->mode_selection_work, typec_run_mode_selection_work);

	schedule_work(&partner->mode_selection_work);

	return 0;
}

void partner_set_mode(struct typec_partner *partner, const int mode)
{
	set_bit(mode, &partner->altmodes);
}

int set_mode_selection(struct typec_partner *partner, const bool start)
{
	if (start)
		return typec_run_mode_selection(partner);

	return -EINVAL;
}

int get_mode_selection(struct typec_partner *partner, char *buf)
{
	ssize_t count = 0;
	int i;

	for (i = 0; i < TYPEC_ALTMODE_MAX; i++) {
		if (test_bit(i, &partner->altmodes))
			count += sysfs_emit_at(buf, count, "%s ", altmode_names[i]);
	}
	if (count)
		count += sysfs_emit_at(buf, count, "\n");

	return count;
}
