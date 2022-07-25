/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MANATEE_H
#define _MANATEE_H

#include <linux/notifier.h>

enum manatee_domain_type {
	MANATEE_NATIVE,		/* default, no ManaTEE */
	MANATEE_HYP,		/* running as hypervisor      */
	MANATEE_CHROMEOS,	/* running as ChromeOS VM */
};

#ifdef CONFIG_MANATEE
extern enum manatee_domain_type manatee_domain_type;
#else
#define manatee_domain_type		MANATEE_NATIVE
#endif

#define manatee_domain()		(manatee_domain_type != MANATEE_NATIVE)
#define manatee_hyp_domain()		(manatee_domain_type == MANATEE_HYP)
#define manatee_chromeos_domain()	(manatee_domain_type == MANATEE_CHROMEOS)

extern void manatee_guest_enter_s2idle(void);
extern void manatee_guest_exit_s2idle(void);
extern bool manatee_guest_is_s2idle(void);

#define MANATEE_GUEST_ENTER_S2IDLE     1
#define MANATEE_GUEST_EXIT_S2IDLE      2
extern int register_manatee_guest_s2idle_notifier(struct notifier_block *nb);
extern int unregister_manatee_guest_s2idle_notifier(struct notifier_block *nb);

#endif	/* _MANATEE_H */
