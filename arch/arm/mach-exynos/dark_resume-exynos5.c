/* Copyright (C) 2013 Google, Inc.
 *
 * Author:
 *      Derek Basehore <dbasehore@chromium.org>
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <asm/io.h>

#include <linux/gpio.h>
#include <linux/list.h>
#include <linux/pm_dark_resume.h>

#include <mach/gpio.h>
#include <mach/irqs.h>
#include <mach/regs-pmu.h>

#include <plat/pm.h>

static int eint_to_gpio(int eint)
{
	if (eint < 8)
		return EXYNOS5_GPX0(eint & 7);
	else if (eint < 16)
		return EXYNOS5_GPX1(eint & 7);
	else if (eint < 24)
		return EXYNOS5_GPX2(eint & 7);
	else
		return EXYNOS5_GPX3(eint & 7);
}

static int irq_to_wksrc_bit(int irq)
{
	int eint_bit;

	switch (irq) {
	case EXYNOS5_IRQ_RTC_ALARM:
		return S5P_WAKEUP_STAT_RTCALARM;
	case EXYNOS5_IRQ_RTC_TIC:
		return S5P_WAKEUP_STAT_RTCTICK;
	/*
	 * TODO(dbasehore): add support for C2C reset and HDMI CEC interrupts
	 * when the irqs for those are figured out. These interrupts are not
	 * used for dark resume though, so it's not really an issue.
	 */
	default:
		eint_bit = IRQ_EINT_BIT(irq);
		if (eint_bit >= 0 && eint_bit < 32)
			return S5P_WAKEUP_STAT_EINT;
	}
	return -EINVAL;
}

/*
 * exynos_dark_resume_check - See if any of the dark resume sources resumed the
 * system
 * @list list of the dark resume sources. If one of these resumed the system,
 * this function will return true.
 */
static bool exynos_dark_resume_check(struct list_head *list)
{
	uint eint_mask;
	uint active_eints = 0;
	u32 eint_bit, wake_bit;
	u32 wakeup;
	struct dev_dark_resume *dark_resume;
	bool found_dark_resume = false;
	int i;

	/* Check which of the enabled wakeup souces are active */
	for (i = 0, eint_mask = 1; i < 32; i++, eint_mask <<= 1) {
		int gpio;

		if (!(s3c_irqwake_eintmask & eint_mask)) {
			gpio = eint_to_gpio(i);
			if (!gpio_get_value(gpio))
				active_eints |= eint_mask;
		}
	}

	/*
	 * We want to make sure that a dark resume source woke up the system,
	 * and not anything else. So whenever we find a dark resume source
	 * that's active, clear it from the variable containing the register
	 * value. This way, we only return true when we found an active dark
	 * resume source and if the variable for the wakeup register is 0.
	 */
	wakeup = __raw_readl(S5P_WAKEUP_STAT) & S5P_WAKEUP_STAT_WKSRC_MASK;
	list_for_each_entry(dark_resume, list, list_node) {
		wake_bit = irq_to_wksrc_bit(dark_resume->irq);
		if (!(wake_bit & wakeup))
			continue;
		if (wake_bit == S5P_WAKEUP_STAT_EINT) {
			eint_bit = IRQ_EINT_BIT(dark_resume->irq);
			if (active_eints & (1 << eint_bit))
				found_dark_resume = true;
			active_eints &= ~(1 << eint_bit);
		} else if (wake_bit & wakeup) {
			wakeup &= ~wake_bit;
			found_dark_resume = true;
		}
	}

	/*
	 * If we handled all of the external interrupts, clear its bit from the
	 * wakeup register value.
	 */
	if (!active_eints)
		wakeup &= ~S5P_WAKEUP_STAT_EINT;

	/*
	 * Only return true if all of the wakeup sources were dark resume
	 * sources.
	 */
	return found_dark_resume && !wakeup;
}

static struct pm_dark_resume_ops exynos_dark_resume_ops = {
	.check = exynos_dark_resume_check,
};

static __init int exynos_dark_resume_init(void)
{
	pm_dark_resume_register_ops(&exynos_dark_resume_ops);
	return 0;
}
arch_initcall(exynos_dark_resume_init);
