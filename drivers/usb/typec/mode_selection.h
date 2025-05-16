/* SPDX-License-Identifier: GPL-2.0 */

#define ALTERNATE_MODE_DEVICE_TYPE_NAME "typec_alternate_mode"

enum {
	TYPEC_ALTMODE_DP = 0,
	TYPEC_ALTMODE_TBT,
	TYPEC_ALTMODE_USB4,
	TYPEC_ALTMODE_MAX,
};

int typec_set_mode_priority(struct typec_port *port, const char *buf);
int typec_get_mode_priority(struct typec_port *port, char *buf);

int typec_mode_selection_run(struct typec_partner *partner, const bool start);
void typec_mode_selection_add(struct typec_partner *partner, const int mode);
int typec_mode_selection_get(struct typec_partner *partner, char *buf);
