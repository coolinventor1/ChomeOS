/*
 * linux/arch/arm/mach-s5pv310/charger-slp7.c
 * COPYRIGHT(C) 2011
 * MyungJoo Ham <myungjoo.ham@samsung.com>
 *
 * Exynos Board Charger Support with Charger-Manager Framework
 *
 */

#include <asm/io.h>

#include <linux/err.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>
#include <linux/power/charger-manager.h>

#include <mach/regs-pmu.h>
#include <mach/irqs.h>

/* Temperatures in milli-centigrade */
#define SECBATTSPEC_TEMP_HIGH		(60 * 1000)
#define SECBATTSPEC_TEMP_HIGH_REC	(40 * 1000)
#define SECBATTSPEC_TEMP_LOW		(0 * 1000)
#define SECBATTSPEC_TEMP_LOW_REC	(5 * 1000)

static bool s3c_wksrc_rtc_alarm(void)
{
	u32 reg = __raw_readl(S5P_WAKEUP_STAT) & S5P_WAKEUP_STAT_WKSRC_MASK;

	if ((reg & S5P_WAKEUP_STAT_RTCALARM) &&
	    !(reg & ~S5P_WAKEUP_STAT_RTCALARM))
		return true; /* yes, it is */

	return false;
}

enum temp_stat { TEMP_OK = 0, TEMP_HOT = 1, TEMP_COLD = -1 };

static int tps65090_thermistor_ck(int *mC)
{
	static enum temp_stat state = TEMP_OK;

	/*
	 * TODO(sjg@chromium.org): tps65090 does have one thermistor so
	 * we could read that here. But it is only a very rough measure.
	 * So we rely on our battery_knows_temp property, and that *mC
	 * will be valid on entry.
	 */
	switch (state) {
	case TEMP_OK:
		if (*mC >= SECBATTSPEC_TEMP_HIGH)
			state = TEMP_HOT;
		else if (*mC <= SECBATTSPEC_TEMP_LOW)
			state = TEMP_COLD;
		break;
	case TEMP_HOT:
		if (*mC <= SECBATTSPEC_TEMP_LOW)
			state = TEMP_COLD;
		else if (*mC < SECBATTSPEC_TEMP_HIGH_REC)
			state = TEMP_OK;
		break;
	case TEMP_COLD:
		if (*mC >= SECBATTSPEC_TEMP_HIGH)
			state = TEMP_HOT;
		else if (*mC > SECBATTSPEC_TEMP_LOW_REC)
			state = TEMP_OK;
		break;
	default:
		pr_err("%s has invalid state %d\n", __func__, state);
	}

	return state;
}

static char *exynos_charger_stats[] = { "tps65090-charger", NULL };
static struct regulator_bulk_data exynos_chargers[] = {
	{ .supply = "vinchg", },
};

static struct charger_desc exynos_charger_desc = {
	.psy_name		= "battery",
	.polling_interval_ms	= 10000,
	.polling_mode		= CM_POLL_ALWAYS,
	.fullbatt_vchkdrop_ms	= 30000,
	.fullbatt_vchkdrop_uV	= 100000,	/* TODO(sjg@chromium.org) */
	.fullbatt_uV		= 42000000,	/* TODO(sjg@chromium.org) */
	.battery_present	= CM_FUEL_GAUGE,
	.psy_charger_stat	= exynos_charger_stats,
	.charger_regulators	= exynos_chargers,
	.num_charger_regulators	= ARRAY_SIZE(exynos_chargers),
	.psy_fuel_gauge		= "sbs-4-000b",

	.temperature_out_of_range	= tps65090_thermistor_ck,
	.measure_battery_temp	= true,
	.battery_knows_temp	= true,
	.battery_knows_online	= true,
};

struct charger_global_desc exynos_charger_g_desc = {
	.rtc_name = "rtc0",
	.rtc_only_wakeup = s3c_wksrc_rtc_alarm,
	.assume_timer_stops_in_suspend	= true,
};

struct platform_device exynos_charger_manager = {
	.name			= "charger-manager",
	.dev			= {
		.platform_data = &exynos_charger_desc,
	},
};
