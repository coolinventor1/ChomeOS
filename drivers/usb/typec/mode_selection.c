// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright 2025 Google LLC.
 */

#include <linux/usb/typec_altmode.h>
#include "class.h"

#define MODE_PRIORITY_DISABLED -1

static const char *altmode_names[] = {
	[TYPEC_ALTMODE_DP] = "DP",
	[TYPEC_ALTMODE_TBT] = "TBT",
	[TYPEC_ALTMODE_USB4] = "USB4",
};

/* -------------------------------------------------------------------------- */
/* port 'altmode_priorities' attribute */

int typec_set_mode_priorities(struct typec_port *port,
		const char *user_priorities)
{
	int i, j;
	int priorities[TYPEC_ALTMODE_MAX];
	const char *default_priorities = "USB4=0 TBT=1 DP=2";
	const char *buf = user_priorities ? : default_priorities;

	for (i = 0; i < TYPEC_ALTMODE_MAX; i++) {
		char *ptr = strstr(buf, altmode_names[i]);

		if (ptr) {
			char *endptr;
			ptr += strlen(altmode_names[i]);
			priorities[i] = simple_strtol(ptr + 1, &endptr, 10);

			if (*ptr != '=' || endptr - ptr <= 1 ||
				priorities[i] < MODE_PRIORITY_DISABLED)
				return -EINVAL;
			if (priorities[i] >= 0) {
				for (j = 0; j < i; j++) {
					if (priorities[i] == priorities[j])
						return -EINVAL;
				}
			}
		} else
			priorities[i] = MODE_PRIORITY_DISABLED;
	}

	for (i = 0; i < TYPEC_ALTMODE_MAX; i++)
		port->altmode_priorities[i] = priorities[i];

	return 0;
}

int typec_get_mode_priorities(struct typec_port *port, char *buf)
{
	ssize_t count = 0;
	int i;

	for (i = 0; i < TYPEC_ALTMODE_MAX; i ++) {
		if (i != TYPEC_ALTMODE_USB4 ||
				port->cap->usb_capability & USB_CAPABILITY_USB4)
			count += sysfs_emit_at(buf, count, "%s=%d ",
				altmode_names[i], port->altmode_priorities[i]);
	}
	return count + sysfs_emit_at(buf, count, "\n");
}
