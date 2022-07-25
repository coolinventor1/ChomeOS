// SPDX-License-Identifier: GPL-2.0-or-later

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/manatee.h>
#include <linux/notifier.h>
#include <asm/hypervisor.h>

enum manatee_domain_type __ro_after_init manatee_domain_type = MANATEE_NATIVE;

static bool manatee_guest_in_s2idle;
static BLOCKING_NOTIFIER_HEAD(manatee_guest_s2idle_notifier_list);

void manatee_guest_enter_s2idle(void)
{
	manatee_guest_in_s2idle = true;
	blocking_notifier_call_chain(&manatee_guest_s2idle_notifier_list,
				     MANATEE_GUEST_ENTER_S2IDLE, NULL);
}
EXPORT_SYMBOL(manatee_guest_enter_s2idle);

void manatee_guest_exit_s2idle(void)
{
	manatee_guest_in_s2idle = false;
	blocking_notifier_call_chain(&manatee_guest_s2idle_notifier_list,
				     MANATEE_GUEST_EXIT_S2IDLE, NULL);
}
EXPORT_SYMBOL(manatee_guest_exit_s2idle);

bool manatee_guest_is_s2idle(void)
{
	return manatee_guest_in_s2idle;
}
EXPORT_SYMBOL(manatee_guest_is_s2idle);

int register_manatee_guest_s2idle_notifier(struct notifier_block *nb)
{
	return blocking_notifier_chain_register(&manatee_guest_s2idle_notifier_list, nb);
}
EXPORT_SYMBOL(register_manatee_guest_s2idle_notifier);

int unregister_manatee_guest_s2idle_notifier(struct notifier_block *nb)
{
	return blocking_notifier_chain_unregister(&manatee_guest_s2idle_notifier_list, nb);
}
EXPORT_SYMBOL(unregister_manatee_guest_s2idle_notifier);

static int __init manatee_detect_mode(void)
{
	if (IS_ENABLED(CONFIG_MANATEE_HYP))
		manatee_domain_type = MANATEE_HYP;
	else if (!hypervisor_is_type(X86_HYPER_NATIVE))
		manatee_domain_type = MANATEE_CHROMEOS;

	return 0;
}
core_initcall(manatee_detect_mode);
