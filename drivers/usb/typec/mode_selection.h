/* SPDX-License-Identifier: GPL-2.0 */

#include <linux/usb/typec_dp.h>
#include <linux/usb/typec_tbt.h>
#include <linux/kfifo.h>

#define ALTERNATE_MODE_DEVICE_TYPE_NAME "typec_alternate_mode"

enum {
	TYPEC_ALTMODE_DP = 0,
	TYPEC_ALTMODE_TBT,
	TYPEC_ALTMODE_USB4,
	TYPEC_ALTMODE_MAX,
};

#define TYPEC_SVID_TO_ALTMODE(svid) \
	((svid) == USB_TYPEC_DP_SID) ? TYPEC_ALTMODE_DP : \
	((svid) == USB_TYPEC_TBT_SID) ? TYPEC_ALTMODE_TBT : TYPEC_ALTMODE_MAX

struct mode_selection_state {
	int mode;
	bool enable;
	bool cable_capability;
	bool enter;
	int result;
};

int typec_set_mode_priorities(struct typec_port *port,
		const char *user_priorities);
int typec_get_mode_priorities(struct typec_port *port, char *buf);

void typec_mode_selection_create(struct typec_partner *partner);
void typec_mode_selection_destroy(struct typec_partner *partner);
int typec_mode_selection_start(struct typec_partner *partner);
int typec_mode_selection_reset(struct typec_partner *partner);
void typec_mode_selection_add_mode(struct typec_partner *partner,
		const int mode);
void typec_mode_selection_add_cable(struct typec_partner *partner,
		struct typec_cable *cable);
int typec_mode_selection_get(struct typec_partner *partner, char *buf);
