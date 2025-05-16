/* SPDX-License-Identifier: GPL-2.0 */

#define ALTERNATE_MODE_DEVICE_TYPE_NAME "typec_alternate_mode"

enum {
	TYPEC_ALTMODE_DP = 0,
	TYPEC_ALTMODE_TBT,
	TYPEC_ALTMODE_USB4,
	TYPEC_ALTMODE_MAX,
};

int set_mode_priority(struct typec_port *port, const char *buf);
int get_mode_priority(struct typec_port *port, char *buf);

void partner_set_mode(struct typec_partner *partner, const int mode);
int set_mode_selection(struct typec_partner *partner, const bool start);
int get_mode_selection(struct typec_partner *partner, char *buf);
