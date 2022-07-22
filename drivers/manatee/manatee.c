// SPDX-License-Identifier: GPL-2.0-or-later

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/manatee.h>
#include <asm/hypervisor.h>

enum manatee_domain_type __ro_after_init manatee_domain_type = MANATEE_NATIVE;

static bool manatee_guest_in_s2idle;

void manatee_guest_enter_s2idle(void)
{
	manatee_guest_in_s2idle = true;
}
EXPORT_SYMBOL(manatee_guest_enter_s2idle);

void manatee_guest_exit_s2idle(void)
{
	manatee_guest_in_s2idle = false;
}
EXPORT_SYMBOL(manatee_guest_exit_s2idle);

static int __init manatee_detect_mode(void)
{
	if (IS_ENABLED(CONFIG_MANATEE_HYP))
		manatee_domain_type = MANATEE_HYP;
	else if (!hypervisor_is_type(X86_HYPER_NATIVE))
		manatee_domain_type = MANATEE_CHROMEOS;

	return 0;
}
core_initcall(manatee_detect_mode);
