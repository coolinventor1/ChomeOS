/* SPDX-License-Identifier: GPL-2.0 */

enum {
	TYPEC_ALTMODE_DP = 0,
	TYPEC_ALTMODE_TBT,
	TYPEC_ALTMODE_USB4,
	TYPEC_ALTMODE_MAX,
};

int typec_set_mode_priorities(struct typec_port *port,
		const char *user_priorities);
int typec_get_mode_priorities(struct typec_port *port, char *buf);
