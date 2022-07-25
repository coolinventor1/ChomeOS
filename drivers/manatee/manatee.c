// SPDX-License-Identifier: GPL-2.0-or-later

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/manatee.h>
#include <linux/notifier.h>
#include <asm/hypervisor.h>

enum manatee_domain_type __ro_after_init manatee_domain_type = MANATEE_NATIVE;

static bool manatee_guest_suspended;
static BLOCKING_NOTIFIER_HEAD(manatee_guest_suspend_notifier_list);

void manatee_guest_set_suspended(bool suspended)
{
	manatee_guest_suspended = suspended;

	if (suspended) {
		blocking_notifier_call_chain(&manatee_guest_suspend_notifier_list,
					     MANATEE_GUEST_ENTER_SUSPEND, NULL);
	} else {
		blocking_notifier_call_chain(&manatee_guest_suspend_notifier_list,
					     MANATEE_GUEST_EXIT_SUSPEND, NULL);
	}
}
EXPORT_SYMBOL(manatee_guest_set_suspended);

bool manatee_guest_is_suspended(void)
{
	return manatee_guest_suspended;
}
EXPORT_SYMBOL(manatee_guest_is_suspended);

int register_manatee_guest_suspend_notifier(struct notifier_block *nb)
{
	return blocking_notifier_chain_register(&manatee_guest_suspend_notifier_list, nb);
}
EXPORT_SYMBOL(register_manatee_guest_suspend_notifier);

int unregister_manatee_guest_suspend_notifier(struct notifier_block *nb)
{
	return blocking_notifier_chain_unregister(&manatee_guest_suspend_notifier_list, nb);
}
EXPORT_SYMBOL(unregister_manatee_guest_suspend_notifier);

static int __init manatee_detect_mode(void)
{
	if (IS_ENABLED(CONFIG_MANATEE_HYP))
		manatee_domain_type = MANATEE_HYP;
	else if (!hypervisor_is_type(X86_HYPER_NATIVE))
		manatee_domain_type = MANATEE_CHROMEOS;

	return 0;
}
core_initcall(manatee_detect_mode);
