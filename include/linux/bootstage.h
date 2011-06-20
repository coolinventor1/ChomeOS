#ifndef __BOOTSTAGE_H
#define __BOOTSTAGE_H

enum bootstage_id {
	BOOTSTAGE_START,			/* where we start to measure timing. */
	BOOTSTAGE_THREAD1_DONE,		/* the first kernel thread finishes work */
	BOOTSTAGE_PRE_REST_INIT,	/* before the kernel enters rest_init(). */
	BOOTSTAGE_PRE_INITCALLS,	/* before starting initcalls */
	BOOTSTAGE_KTHREADD_INIT,	/* kthreadd started */
	BOOTSTAGE_INIT_SMP,			/* after initializing SMP */
	BOOTSTAGE_POST_BASIC_SETUP,	/* after do_basic_setup */
	BOOTSTAGE_PRE_INIT_POST,	/* before the kernel invoke init process */
	BOOTSTAGE_COUNT				/* the number of boot stages. */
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
