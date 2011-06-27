#ifndef __BOOTSTAGE_H
#define __BOOTSTAGE_H

enum bootstage_id {
	BOOTSTAGE_START,
	BOOTSTAGE_PRE_REST_INIT,
	BOOTSTAGE_PRE_INITCALLS,
	BOOTSTAGE_CORE_INITCALL,
	BOOTSTAGE_POSTCORE_INITCALL,
	BOOTSTAGE_ARCH_INITCALL,
	BOOTSTAGE_SUBSYS_INITCALL,
	BOOTSTAGE_FS_INITCALL,
	BOOTSTAGE_DEVICE_INITCALL,
	BOOTSTAGE_LATE_INITCALL,
	BOOTSTAGE_POST_BASIC_SETUP,
	BOOTSTAGE_PRE_INIT_POST,
	BOOTSTAGE_COUNT
};
unsigned long timer_get_us(void);
#ifdef CONFIG_BOOTSTAGE
unsigned long bootstage_mark(enum bootstage_id id, const char *name);
int write_bootstage_dt(char *buf, int size);
#else
static inline unsigned long bootstage_mark(enum bootstage_id id,
		const char *name)
{
	return 0;
}

static inline int write_bootstage_dt(char *buf, int size)
{
	return 0;
}
#endif
/* TODO define empty timer_get_us for non-tegra2 platform. */

struct bootstage_record;

#endif
