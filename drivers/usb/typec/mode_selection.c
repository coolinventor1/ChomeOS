// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright 2025 Google LLC.
 */

#include <linux/usb/typec_altmode.h>
#include "class.h"

#define MODE_PRIORITY_DISABLED -1
#define MODE_SELECTION_NO_RESULT 1

static const char *altmode_names[] = {"DP", "TBT", "USB4"};

int typec_set_mode_priority(struct typec_port *port, const char *buf)
{
	int i, j;
	int priority[TYPEC_ALTMODE_MAX];

	for (i = 0; i < TYPEC_ALTMODE_MAX; i++) {
		char *ptr = strstr(buf, altmode_names[i]);

		if (ptr) {
			char *endptr;
			ptr += strlen(altmode_names[i]);
			priority[i] = simple_strtol(ptr + 1, &endptr, 10);

			if (*ptr != '=' || endptr - ptr <= 1 ||
				priority[i] < MODE_PRIORITY_DISABLED)
				return -EINVAL;
			if (priority[i] >= 0) {
				for (j = 0; j < i; j++) {
					if (priority[i] == priority[j])
						return -EINVAL;
				}
			}
		} else {
			priority[i] = MODE_PRIORITY_DISABLED;
		}
	}

	for (i = 0; i < TYPEC_ALTMODE_MAX; i++)
		port->priority[i] = priority[i];

	return 0;
}

int typec_get_mode_priority(struct typec_port *port, char *buf)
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

static void typec_clear_mode_selection_sequence(struct typec_partner *partner)
{
	partner->mode_selection_sequence[0] = TYPEC_ALTMODE_MAX;
}

static int typec_get_current_mode_selection_index(struct typec_partner *partner)
{
	int index = 0;

	while (index < TYPEC_ALTMODE_MAX &&
		partner->mode_selection_sequence[index] != TYPEC_ALTMODE_MAX)
		index++;

	return index - 1;
}

static void typec_mode_selection_partner_complete(
	struct typec_partner *partner, const int mode, const int result)
{
	const int index = typec_get_current_mode_selection_index(partner);

	if (index >= 0) {
		const int running_mode = partner->mode_selection_sequence[index];

		if (mode == running_mode) {
			partner->altmode_results[mode] = result;
			partner->mode_selection_sequence[index] = TYPEC_ALTMODE_MAX;

			if (result && index)
				schedule_work(&partner->mode_selection_work);
			else
				typec_clear_mode_selection_sequence(partner);
		}
	}
}

void typec_mode_selection_complete(struct typec_altmode *alt,
				const int result)
{
	struct typec_partner *partner = to_typec_partner(alt->dev.parent);
	const int requested_mode = (alt->svid == 0xFF01) ? TYPEC_ALTMODE_DP :
			(alt->svid == 0x8087) ? TYPEC_ALTMODE_TBT : TYPEC_ALTMODE_MAX;

	if (requested_mode != TYPEC_ALTMODE_MAX)
		typec_mode_selection_partner_complete(partner, requested_mode, result);
}
EXPORT_SYMBOL_GPL(typec_mode_selection_complete);

static int typec_activate_altmode(struct device *dev, void *data)
{
	if (!strcmp(dev->type->name, ALTERNATE_MODE_DEVICE_TYPE_NAME)) {
		struct typec_altmode *alt = to_typec_altmode(dev);
		const int mode = *(int *)data;
		const u16 svid = (mode == TYPEC_ALTMODE_DP) ? 0xFF01 :
				(mode == TYPEC_ALTMODE_TBT) ? 0x8087 : 0;

		if (alt->svid == svid) {
			int *result = (int *)data;

			*result = (alt->ops && alt->ops->activate) ?
				alt->ops->activate(alt, true) : -EOPNOTSUPP;

			return 1;
		}
	}

	return 0;
}

static void typec_mode_selection_run_work(struct work_struct *work)
{
	struct typec_partner *partner = container_of(work, struct typec_partner,
						  mode_selection_work);
	const int index = typec_get_current_mode_selection_index(partner);

	if (index >= 0) {
		const int mode = partner->mode_selection_sequence[index];

		if (mode == TYPEC_ALTMODE_USB4) {
			struct typec_port *port = to_typec_port(partner->dev.parent);
			const int result = (port->ops && port->ops->enter_usb_mode) ?
				port->ops->enter_usb_mode(port, USB_MODE_USB4) : -EOPNOTSUPP;
			typec_mode_selection_partner_complete(partner, mode, result);
		} else {
			int result = mode;
			const int ret = device_for_each_child(&partner->dev,
				&result, typec_activate_altmode);

			if (!ret)
				result = -ENODEV;
			if (result)
				typec_mode_selection_partner_complete(partner, mode, result);
		}
	}
}

static int typec_mode_selection_start(struct typec_partner *partner)
{
	struct typec_port *port = to_typec_port(partner->dev.parent);
	int priority[TYPEC_ALTMODE_MAX];
	int index = 0;
	int i;

	for (i = 0; i < TYPEC_ALTMODE_MAX; i++)
		priority[i] = (test_bit(i, &partner->altmodes)) ?
						port->priority[i] : MODE_PRIORITY_DISABLED;

	while (index < TYPEC_ALTMODE_MAX) {
		int mode = TYPEC_ALTMODE_MAX;
		int max_priority = MODE_PRIORITY_DISABLED;

		for (i = 0; i < TYPEC_ALTMODE_MAX; i++) {
			if (priority[i] > max_priority) {
				max_priority = priority[i];
				mode = i;
			}
		}
		partner->mode_selection_sequence[index++] = mode;

		if (mode == TYPEC_ALTMODE_MAX)
			break;

		partner->altmode_results[mode] = MODE_SELECTION_NO_RESULT;
		priority[mode] = MODE_PRIORITY_DISABLED;
	}

	if (index) {
		INIT_WORK(&partner->mode_selection_work, typec_mode_selection_run_work);
		schedule_work(&partner->mode_selection_work);
	}

	return 0;
}

static int typec_mode_selection_stop(struct typec_partner *partner)
{
	typec_clear_mode_selection_sequence(partner);
	return 0;
}

int typec_mode_selection_run(struct typec_partner *partner, const bool start)
{
	if (start)
		return typec_mode_selection_start(partner);

	return typec_mode_selection_stop(partner);
}

void typec_mode_selection_add(struct typec_partner *partner, const int mode)
{
	if (mode == TYPEC_ALTMODE_USB4) {
		struct typec_port *port = to_typec_port(partner->dev.parent);
		if (!(port->cap->usb_capability & USB_CAPABILITY_USB4))
			return;
	}

	set_bit(mode, &partner->altmodes);
	partner->altmode_results[mode] = MODE_SELECTION_NO_RESULT;
}

int typec_mode_selection_get(struct typec_partner *partner, char *buf)
{
	ssize_t count = 0;
	int i;

	for (i = 0; i < TYPEC_ALTMODE_MAX; i++) {
		if (test_bit(i, &partner->altmodes)) {
			if (partner->altmode_results[i] == MODE_SELECTION_NO_RESULT)
				count += sysfs_emit_at(buf, count, "%s ", altmode_names[i]);
			else if (partner->altmode_results[i] == 0)
				count += sysfs_emit_at(buf, count, "%s=OK ", altmode_names[i]);
			else
				count += sysfs_emit_at(buf, count, "%s=%pe ", altmode_names[i],
					ERR_PTR(partner->altmode_results[i]));
		}
	}

	if (count)
		count += sysfs_emit_at(buf, count, "\n");

	return count;
}
