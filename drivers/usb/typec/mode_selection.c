// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright 2025 Google LLC.
 */

#include <linux/usb/typec_altmode.h>
#include "class.h"

#define MODE_PRIORITY_DISABLED -1
#define MODE_SELECTION_NO_RESULT 1

static const char *altmode_names[] = {"DP", "TBT", "USB4"};

/* -------------------------------------------------------------------------- */
/* port 'priority' attribute */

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

/* -------------------------------------------------------------------------- */
/* partner 'mod_selection' attribute */

static int __get_current_mode_index(struct typec_partner *partner)
{
	int index = 0;

	while (index < TYPEC_ALTMODE_MAX &&
		partner->mode_selection_sequence[index] != TYPEC_ALTMODE_MAX)
		index++;

	return index - 1;
}

static void __clean_modes_sequence(struct typec_partner *partner)
{
	partner->mode_selection_sequence[0] = TYPEC_ALTMODE_MAX;
}

static void __mode_selection_clean(struct typec_partner *partner)
{
	int i;

	for (i = 0; i < TYPEC_ALTMODE_MAX; i++)
		partner->altmode_results[i] = MODE_SELECTION_NO_RESULT;

	__clean_modes_sequence(partner);
	partner->active_mode = TYPEC_ALTMODE_MAX;
}

static void __mode_selection_complete(
	struct typec_partner *partner, const int index, const int result)
{
	const int mode = partner->mode_selection_sequence[index];

	partner->altmode_results[mode] = result;

	if (!result) {
		partner->active_mode = mode;
		__clean_modes_sequence(partner);
	} else {
		partner->mode_selection_sequence[index] = TYPEC_ALTMODE_MAX;
		schedule_work(&partner->mode_selection_work);
	}
}

void typec_mode_selection_complete(struct typec_altmode *alt,
				const int result)
{
	struct typec_partner *partner = to_typec_partner(alt->dev.parent);
	int index;

	mutex_lock(&partner->ms_lock);
	index = __get_current_mode_index(partner);
	if (index >= 0) {
		const int mode = partner->mode_selection_sequence[index];

		if (mode == TYPEC_SVID_TO_ALTMODE(alt->svid))
			__mode_selection_complete(partner, index, result);
		else
			__mode_selection_clean(partner);
	}
	mutex_unlock(&partner->ms_lock);
}
EXPORT_SYMBOL_GPL(typec_mode_selection_complete);

static int __activate_altmode(struct device *dev, void *data)
{
	int *io_vars = (int *)data;

	if (!strcmp(dev->type->name, ALTERNATE_MODE_DEVICE_TYPE_NAME)) {
		struct typec_altmode *alt = to_typec_altmode(dev);

		if (*io_vars == TYPEC_SVID_TO_ALTMODE(alt->svid)) {
			const bool enter = *(io_vars + 1);

			*io_vars = (alt->ops && alt->ops->activate) ?
				alt->ops->activate(alt, enter) : -EOPNOTSUPP;

			return 1;
		}
	}

	return 0;
}

static int __change_mode_state(struct typec_partner *partner,
	const int mode, const bool enter)
{
	int result;

	if (mode == TYPEC_ALTMODE_USB4) {
		struct typec_port *port = to_typec_port(partner->dev.parent);

		if (!port->ops || !port->ops->enter_usb_mode)
			result = -EOPNOTSUPP;
		else {
			result = port->ops->enter_usb_mode(port,
				enter? USB_MODE_USB4 : USB_MODE_NONE);
		}
	} else {
		int io_vars[2] = {mode, enter};
		const int ret = device_for_each_child(&partner->dev,
			io_vars, __activate_altmode);

		result = ret ? io_vars[0] : -ENODEV;
	}

	return result;
}

static void __mode_selection_work(struct work_struct *work)
{
	struct typec_partner *partner = container_of(work, struct typec_partner,
						  mode_selection_work);

	const int index = __get_current_mode_index(partner);

	if (index >= 0) {
		const int mode = partner->mode_selection_sequence[index];
		const int result = __change_mode_state(partner, mode, true);

		if (result || mode == TYPEC_ALTMODE_USB4)
			__mode_selection_complete(partner, index, result);
	}
}

void typec_mode_selection_init(struct typec_partner *partner)
{
	__mode_selection_clean(partner);

	mutex_init(&partner->ms_lock);
	INIT_WORK(&partner->mode_selection_work, __mode_selection_work);
}

int typec_mode_selection_start(struct typec_partner *partner)
{
	struct typec_port *port = to_typec_port(partner->dev.parent);
	int priority[TYPEC_ALTMODE_MAX];
	int index = 0;
	int i;

	if (__get_current_mode_index(partner) >= 0)
		return -EINPROGRESS;
	if (partner->active_mode != TYPEC_ALTMODE_MAX)
		return -EALREADY;

	__mode_selection_clean(partner);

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

		priority[mode] = MODE_PRIORITY_DISABLED;
	}

	if (index)
		schedule_work(&partner->mode_selection_work);

	return 0;
}

void typec_mode_selection_cancel_work(struct typec_partner *partner)
{
	mutex_lock(&partner->ms_lock);
	__clean_modes_sequence(partner);
	mutex_unlock(&partner->ms_lock);

	cancel_work_sync(&partner->mode_selection_work);
}

int typec_mode_selection_reset(struct typec_partner *partner)
{
	int ret = 0;

	typec_mode_selection_cancel_work(partner);

	if (partner->active_mode != TYPEC_ALTMODE_MAX)
		ret = __change_mode_state(partner, partner->active_mode, false);

	if (!ret)
		__mode_selection_clean(partner);

	return ret;
}

void typec_mode_selection_add_mode(struct typec_partner *partner, const int mode)
{
	if (mode < TYPEC_ALTMODE_MAX) {
		if (mode == TYPEC_ALTMODE_USB4) {
			struct typec_port *port = to_typec_port(partner->dev.parent);
			if (!(port->cap->usb_capability & USB_CAPABILITY_USB4))
				return;
		}

		set_bit(mode, &partner->altmodes);
	}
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
				count += sysfs_emit_at(buf, count, "[%s] ", altmode_names[i]);
			else
				count += sysfs_emit_at(buf, count, "%s=%pe ", altmode_names[i],
					ERR_PTR(partner->altmode_results[i]));
		}
	}

	if (count)
		count += sysfs_emit_at(buf, count, "\n");

	return count;
}
