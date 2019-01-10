/* SPDX-License-Identifier: GPL-2.0+ */

#ifndef _LINUX_KSTALED_H
#define _LINUX_KSTALED_H

#include <linux/mm_types.h>

#ifdef CONFIG_KSTALED

#define KSTALED_USAGE_WIDTH	8
#define KSTALED_USAGE_MSB	(KSTALED_USAGE_PGOFF + KSTALED_USAGE_WIDTH - 1)
#define KSTALED_USAGE_MASK	GENMASK(KSTALED_USAGE_MSB, KSTALED_USAGE_PGOFF)
#define KSTALED_MAX_USAGE	BIT(KSTALED_USAGE_WIDTH)

#define kstaled_node(p)		container_of(p, struct pglist_data, kstaled)

enum kstaled_action {
	KSTALED_DROP,
	KSTALED_SWAP,
	KSTALED_WRITEBACK,
	/* above are reclaimable */
	KSTALED_RECLAIM,
	/* below are not reclaimable */
	KSTALED_KEEP,
	KSTALED_UNEVICT,
};

/* anon + file */
#define KSTALED_PAGE_TYPES	2

struct kstaled_struct {
	unsigned interval;
	bool ptl_held;
	spinlock_t *ptl;
	struct list_head pmdp_list;
	spinlock_t pmdp_list_lock;
	unsigned long ticks;
	unsigned long reclaim_tick;
	unsigned long scanned;
	unsigned long reclaimed;
	struct list_head reclaim_list[KSTALED_RECLAIM];
	unsigned long reclaim_size[KSTALED_RECLAIM];
	atomic_long_t direct_reclaimed;
	spinlock_t direct_reclaim_lock;
	struct list_head direct_reclaim_list;
	unsigned long direct_reclaim_size;
	unsigned long isolated[MAX_NR_ZONES];
	unsigned long unevicted[MAX_NR_ZONES];
	unsigned long deactivated[MAX_NR_ZONES];
	long avail[KSTALED_MAX_USAGE];
	long target[KSTALED_MAX_USAGE];
	wait_queue_head_t reclaim_wait;
	struct page iter;
	struct page buckets[KSTALED_PAGE_TYPES][KSTALED_MAX_USAGE];
};

bool kstaled_is_enabled(void);
bool kstaled_put_ptep(struct page *page);
bool kstaled_put_pmdp(struct page *page);
void kstaled_init_ptep(pmd_t *pmd, struct page *page);
void kstaled_init_pmdp(struct mm_struct *mm, pmd_t *pmd);
unsigned kstaled_get_usage(struct page *page);
void kstaled_set_usage(struct page *page, unsigned usage);
void kstaled_mark_accessed(struct page *page);
bool kstaled_made_progress(struct kstaled_struct *kstaled);
void kstaled_inc_unthrottled(void);
void kstaled_dec_unthrottled(void);

#else /* CONFIG_KSTALED */

#define KSTALED_USAGE_WIDTH	0
#define KSTALED_USAGE_MSB	BUILD_BUG()
#define KSTALED_USAGE_MASK	0
#define KSTALED_MAX_USAGE	BUILD_BUG()

#define kstaled_node(p)		BUILD_BUG()

struct kstaled_struct {
};

static inline bool kstaled_is_enabled(void)
{
	return false;
}

static inline bool kstaled_put_ptep(struct page *page)
{
	return false;
}

static inline bool kstaled_put_pmdp(struct page *page)
{
	return false;
}

static inline void kstaled_init_ptep(pmd_t *pmd, struct page *page)
{
}

static inline void kstaled_init_pmdp(struct mm_struct *mm, pmd_t *pmd)
{
}

static inline unsigned kstaled_get_usage(struct page *page)
{
	return 0;
}

static inline void kstaled_set_usage(struct page *page, unsigned usage)
{
}

static inline void kstaled_mark_accessed(struct page *page)
{
}

static inline bool kstaled_made_progress(struct kstaled_struct *kstaled)
{
	return false;
}

static inline void kstaled_inc_unthrottled(void)
{
}

static inline void kstaled_dec_unthrottled(void)
{
}

#endif /* CONFIG_KSTALED */
#endif /* _LINUX_KSTALED_H */
