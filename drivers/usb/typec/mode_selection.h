/* SPDX-License-Identifier: GPL-2.0 */

enum {
	TYPEC_ALTMODE_DP = 0,
	TYPEC_ALTMODE_TBT,
	TYPEC_ALTMODE_USB4,
	TYPEC_ALTMODE_MAX,
};

int set_mode_priority(struct typec_port *port, const char *buf);
int get_mode_priority(struct typec_port *port, char *buf);