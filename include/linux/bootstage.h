#ifndef __BOOTSTAGE_H
#define __BOOTSTAGE_H

enum bootstage_id {
	BOOTSTAGE_START,
	BOOTSTAGE_THREAD1_DONE,
	BOOTSTAGE_PRE_REST_INIT,
	BOOTSTAGE_PRE_INITCALLS,
	BOOTSTAGE_KTHREADD_INIT,
	BOOTSTAGE_INIT_SMP,
	BOOTSTAGE_POST_BASIC_SETUP,
	BOOTSTAGE_PRE_INIT_POST,
	BOOTSTAGE_COUNT
};
unsigned long timer_get_us(void);
#ifdef CONFIG_BOOTSTAGE
unsigned long bootstage_mark(enum bootstage_id id, const char *name);
#else
static inline unsigned long bootstage_mark(enum bootstage_id id,
		const char *name)
{
	return 0;
}
#endif
/* TODO define empty timer_get_us for non-tegra2 platform. */

struct bootstage_record;

#endif
