// SPDX-License-Identifier: GPL-2.0+

#include <linux/backing-dev.h>
#include <linux/ctype.h>
#include <linux/freezer.h>
#include <linux/hugetlb.h>
#include <linux/kstaled.h>
#include <linux/kthread.h>
#include <linux/low-mem-notify.h>
#include <linux/mm_inline.h>
#include <linux/mm_types.h>
#include <linux/module.h>
#include <linux/pagemap.h>
#include <linux/sched/signal.h>
#include <linux/sched/task_stack.h>
#include <linux/swap.h>
#include <linux/compaction.h>

#include "internal.h"

/* refcnts from page table owner and kstaled */
#define KSTALED_MAX_REF		2
#define KSTALED_REF_MASK	(((1 << (ilog2(KSTALED_MAX_REF) + 1)) - 1) << \
				 PAGE_TYPE_NEXT)

/* conditional reschedule every min scanned */
#define KSTALED_MIN_SCANNED	512
/* unconditional reschedule every max scanned */
#define KSTALED_MAX_SCANNED	8192


/* interval index = available pages * scale / total pages */
#define KSTALED_MEM_SCALE	100
/* scan intervals in second; see the index equation above */
static unsigned kstaled_intervals[KSTALED_MEM_SCALE] __read_mostly;

/* monitor scan intervals and wake up when they are set */
static bool kstaled_enabled __read_mostly;
static DECLARE_WAIT_QUEUE_HEAD(kstaled_wait);

/* usage shift for anon and file; file page ages faster */
#define KSTALED_ANON_SHIFT	1
#define KSTALED_FILE_SHIFT	2

static inline unsigned kstaled_shift_usage(struct page *page, unsigned long mask,
					   unsigned long bits)
{
	unsigned long old, new;
	int shift = PageSwapBacked(page) ? KSTALED_ANON_SHIFT : KSTALED_FILE_SHIFT;

	BUILD_BUG_ON(KSTALED_USAGE_WIDTH <= KSTALED_ANON_SHIFT);
	BUILD_BUG_ON(KSTALED_USAGE_WIDTH <= KSTALED_FILE_SHIFT);

	do {
		old = READ_ONCE(page->flags);
		new = (old & ~KSTALED_USAGE_MASK & ~mask) | bits |
		      (((old & KSTALED_USAGE_MASK) >> shift) & KSTALED_USAGE_MASK);
		if (old == new)
			break;
	} while (cmpxchg(&page->flags, old, new) != old);

	return (new & KSTALED_USAGE_MASK) >> KSTALED_USAGE_PGOFF;
}

static inline void kstaled_init_ref(struct page *page)
{
	VM_BUG_ON_PAGE(~page->page_type >> PAGE_TYPE_NEXT, page);

	page->page_type &= ~(1 << PAGE_TYPE_NEXT);
}

static inline bool kstaled_has_ref(struct page *page)
{
	unsigned cnt;

	BUILD_BUG_ON(KSTALED_REF_MASK & PAGE_TYPE_BASE);

	cnt = ~page->page_type >> PAGE_TYPE_NEXT;

	VM_BUG_ON_PAGE(cnt > KSTALED_MAX_REF, page);

	return !!cnt;
}

static inline bool kstaled_get_ref(struct page *page)
{
	unsigned cnt;
	unsigned old, new;

	do {
		old = READ_ONCE(page->page_type);
		cnt = ~old >> PAGE_TYPE_NEXT;
		if (!cnt)
			break;

		VM_BUG_ON_PAGE(cnt >= KSTALED_MAX_REF, page);

		new = old & ~KSTALED_REF_MASK;
		new |= ~(++cnt << PAGE_TYPE_NEXT) & KSTALED_REF_MASK;
	} while (cmpxchg(&page->page_type, old, new) != old);

	return !!cnt;
}

static inline bool kstaled_put_ref(struct page *page)
{
	unsigned cnt;
	unsigned old, new;

	do {
		old = READ_ONCE(page->page_type);
		cnt = ~old >> PAGE_TYPE_NEXT;

		VM_BUG_ON_PAGE(!cnt, page);
		VM_BUG_ON_PAGE(cnt > KSTALED_MAX_REF, page);

		new = old & ~KSTALED_REF_MASK;
		new |= ~(--cnt << PAGE_TYPE_NEXT) & KSTALED_REF_MASK;
	} while (cmpxchg(&page->page_type, old, new) != old);

	return !!cnt;
}

static inline void kstaled_set_ptl(struct kstaled_struct *kstaled, spinlock_t *ptl)
{
	VM_BUG_ON(kstaled->ptl);
	VM_BUG_ON(kstaled->ptl_held);

	kstaled->ptl = ptl;
}

static inline spinlock_t *kstaled_unset_ptl(struct kstaled_struct *kstaled)
{
	spinlock_t *ptl = kstaled->ptl;

	VM_BUG_ON(!ptl);

	if (kstaled->ptl_held) {
		lockdep_assert_held(kstaled->ptl);
		spin_unlock(ptl);
		kstaled->ptl_held = false;
	}

	kstaled->ptl = NULL;

	return ptl;
}

static inline bool kstaled_grab_ptl(struct kstaled_struct *kstaled)
{
	VM_BUG_ON(!kstaled->ptl);
	VM_BUG_ON(!rcu_read_lock_sched_held());

	if (kstaled->ptl_held) {
		lockdep_assert_held(kstaled->ptl);
		return false;
	}

	while (!spin_trylock(kstaled->ptl)) {
		rcu_read_unlock_sched();
		cond_resched();
		rcu_read_lock_sched();
	}

	kstaled->ptl_held = true;

	return true;
}

static void kstaled_check_pte(struct kstaled_struct *kstaled, pte_t *ptep)
{
	pte_t pte;
	struct page *page;

restart:
	pte = READ_ONCE(*ptep);
	if (!pte_present(pte) || pte_special(pte) || pte_devmap(pte) ||
	    !pte_young(pte))
		return;

	VM_BUG_ON(!pfn_valid(pte_pfn(pte)));

	page = compound_head(pte_page(pte));
	if (!PageLRU(page) || PageMlocked(page) || PageUnevictable(page))
		return;

	if (kstaled_grab_ptl(kstaled)) {
		if (!pte_same(*ptep, pte))
			goto restart;

		page = compound_head(pte_page(pte));
		if (!PageLRU(page))
			return;
	}

	VM_BUG_ON_PAGE(PageHuge(page), page);
	VM_BUG_ON_PAGE(PageTail(page), page);
	VM_BUG_ON_PAGE(!page_count(page), page);
	VM_BUG_ON_PAGE(!page_mapped(page), page);
	VM_BUG_ON_PAGE(!PageAnon(page) && !page->mapping, page);

	if (!PageAnon(page) && mapping_unevictable(page->mapping))
		return;

	if (ptep_test_and_clear_young(NULL, 0, ptep)) {
		kstaled->avail[kstaled_get_usage(page)] -= hpage_nr_pages(page);
		kstaled_mark_accessed(page);
	}
}

static void kstaled_scan_ptep(struct kstaled_struct *kstaled, struct page *page)
{
	int i;
	pte_t *pte = page_address(page);

	VM_BUG_ON(!rcu_read_lock_sched_held());
	VM_BUG_ON_PAGE(!PageTable(page), page);
	VM_BUG_ON_PAGE(!kstaled_has_ref(page), page);

	kstaled_set_ptl(kstaled, ptlock_ptr(page));

	for (i = 0; i < PTRS_PER_PTE; i++)
		kstaled_check_pte(kstaled, pte + i);

	kstaled_unset_ptl(kstaled);

	rcu_read_unlock_sched();
	cond_resched();
	rcu_read_lock_sched();
}

static void kstaled_check_pmd(struct kstaled_struct *kstaled, pmd_t *pmdp)
{
	pmd_t pmd;
	struct page *page;

restart:
	pmd = READ_ONCE(*pmdp);
	if (!pmd_present(pmd) || pmd_devmap(pmd) || !pmd_young(pmd))
		return;

	VM_BUG_ON(!pfn_valid(pmd_pfn(pmd)));

	page = pmd_page(pmd);
	if (!pmd_trans_huge(pmd) && !pmd_huge(pmd)) {
		spinlock_t *ptl;

		if (!kstaled_get_ref(page))
			return;

		ptl = kstaled_unset_ptl(kstaled);
		kstaled_scan_ptep(kstaled, page);
		kstaled_put_ptep(page);
		kstaled_set_ptl(kstaled, ptl);
		return;
	}

	if (!PageLRU(page) || PageMlocked(page) || PageUnevictable(page))
		return;

	if (kstaled_grab_ptl(kstaled)) {
		if (!pmd_same(*pmdp, pmd))
			goto restart;

		if (!PageLRU(page))
			return;
	}

	VM_BUG_ON_PAGE(PageHuge(page), page);
	VM_BUG_ON_PAGE(!PageTransHuge(page), page);
	VM_BUG_ON_PAGE(!PageSwapBacked(page), page);
	VM_BUG_ON_PAGE(!page_count(page), page);
	VM_BUG_ON_PAGE(!page_mapped(page), page);
	VM_BUG_ON_PAGE(!PageAnon(page) && !page->mapping, page);

	if (!PageAnon(page) && mapping_unevictable(page->mapping))
		return;

	if (pmdp_test_and_clear_young(NULL, 0, pmdp)) {
		kstaled->avail[kstaled_get_usage(page)] -= hpage_nr_pages(page);
		kstaled_mark_accessed(page);
	}
}

static void kstaled_scan_pmdp(struct kstaled_struct *kstaled, struct page *page)
{
	int i;
	pmd_t *pmd = page_address(page);

	VM_BUG_ON(!rcu_read_lock_sched_held());
	VM_BUG_ON_PAGE(!kstaled_has_ref(page), page);

	kstaled_set_ptl(kstaled, ptlock_ptr(page));

	for (i = 0; i < PTRS_PER_PMD; i++)
		kstaled_check_pmd(kstaled, pmd + i);

	kstaled_unset_ptl(kstaled);

	rcu_read_unlock_sched();
	cond_resched();
	rcu_read_lock_sched();
}

/*
 * Traverse PMD list to move the accessed bit from PTE/PMD entry to
 * the MSB of the usage counter.
 */
static void kstaled_walk_tables(struct kstaled_struct *kstaled)
{
	struct page *page;

	rcu_read_lock_sched();

	list_for_each_entry_rcu(page, &kstaled->pmdp_list, pmdp_list) {
		if (!kstaled_get_ref(page))
			continue;

		kstaled_scan_pmdp(kstaled, page);
		kstaled_put_pmdp(page);
	}

	rcu_read_unlock_sched();
}

static inline unsigned kstaled_reclaim_batch(enum kstaled_action action)
{
	switch (action) {
	case KSTALED_DROP:
		return 1;
	case KSTALED_SWAP:
		return SWAP_BATCH * 2;
	case KSTALED_WRITEBACK:
		return SWAP_BATCH * 4;
	default:
		VM_BUG_ON(true);
		return UINT_MAX;
	}
}

static bool kstaled_lru_reclaimable(bool file)
{
	struct backing_dev_info *bdi;
	bool can_writeback = false;

	if (!file)
		return get_nr_swap_pages() > kstaled_reclaim_batch(KSTALED_SWAP);

	rcu_read_lock();

	list_for_each_entry_rcu(bdi, &bdi_list, bdi_list) {
		if (bdi->owner && bdi->owner->parent &&
		    !bdi_write_congested(bdi)) {
			can_writeback = true;
			break;
		}
	}

	rcu_read_unlock();

	return can_writeback;
}

static enum kstaled_action kstaled_page_action(struct kstaled_struct *kstaled,
					       struct page *page)
{
	struct address_space *mapping = READ_ONCE(page->mapping);

	VM_BUG_ON(!rcu_read_lock_held());
	VM_BUG_ON_PAGE(PageHuge(page), page);
	VM_BUG_ON_PAGE(PageTail(page), page);

	if (PageMlocked(page))
		return KSTALED_UNEVICT;
	if (!PageAnon(page) && mapping_unevictable(mapping))
		return KSTALED_UNEVICT;
	if (PageLocked(page))
		return KSTALED_KEEP;
	if (PageWriteback(page))
		return KSTALED_KEEP;
	if (kstaled->target[kstaled_get_usage(page)] <= 0)
		return KSTALED_KEEP;
	if (!PageDirty(page))
		return KSTALED_DROP;
	if (PageSwapBacked(page))
		return KSTALED_SWAP;
	if (PageAnon(page))
		return KSTALED_DROP;

	/* not checking inode_write_congested() due to its overhead */
	return mapping ? KSTALED_WRITEBACK : KSTALED_KEEP;
}

extern bool kstaled_shrink_list(struct kstaled_struct *kstaled,
				struct list_head *head, unsigned long isolated,
				unsigned interval, unsigned long scanned,
				bool file);

static bool kstaled_direct_reclaim(struct kstaled_struct *kstaled, bool lru)
{
	int i;
	LIST_HEAD(head);
	struct page *page, *prev;
	unsigned long scanned;
	unsigned long reclaimed;
	unsigned long isolated = 0;
	struct pglist_data *node = kstaled_node(kstaled);
	struct lruvec *lruvec = node_lruvec(node);
	unsigned long zone_isolated[MAX_NR_ZONES] = {};
	unsigned batch = kstaled_reclaim_batch(KSTALED_SWAP);

	VM_BUG_ON(current_is_kswapd());

	spin_lock(&kstaled->direct_reclaim_lock);

	VM_BUG_ON(!list_empty(&kstaled->direct_reclaim_list) ==
		  !kstaled->direct_reclaim_size);

	scanned = 0;
	list_for_each_entry_safe_reverse(page, prev,
					 &kstaled->direct_reclaim_list, lru) {
		VM_BUG_ON_PAGE(PageLRU(page), page);
		VM_BUG_ON_PAGE(PageActive(page), page);
		VM_BUG_ON_PAGE(PageUnevictable(page), page);
		VM_BUG_ON_PAGE(!PageSwapBacked(page), page);

		if (++scanned == batch)
			break;

		list_move(&page->lru, &head);
		isolated += hpage_nr_pages(page);
	}

	kstaled->direct_reclaim_size -= isolated;

	spin_unlock(&kstaled->direct_reclaim_lock);

	if (isolated)
		goto reclaim;

	if (!lru || !spin_trylock_irq(&node->lru_lock))
		return false;

	scanned = 0;
	list_for_each_entry_safe_reverse(page, prev,
					 lruvec->lists + LRU_INACTIVE_ANON, lru) {
		int npages = hpage_nr_pages(page);

		VM_BUG_ON_PAGE(!PageLRU(page), page);
		VM_BUG_ON_PAGE(PageActive(page), page);
		VM_BUG_ON_PAGE(PageUnevictable(page), page);
		VM_BUG_ON_PAGE(!PageSwapBacked(page), page);

		if (++scanned == batch)
			break;

		if (test_bit(KSTALED_USAGE_MSB, &page->flags))
			continue;
		if (!get_page_unless_zero(page))
			continue;

		ClearPageLRU(page);
		list_move(&page->lru, &head);
		zone_isolated[page_zonenum(page)] += npages;
		isolated += npages;
	}

	for (i = 0; i < MAX_NR_ZONES; i++)
		update_lru_size(lruvec, LRU_INACTIVE_ANON, i, -zone_isolated[i]);

	__mod_node_page_state(node, NR_ISOLATED_ANON, isolated);
	__count_vm_events(PGSCAN_DIRECT, scanned);

	spin_unlock_irq(&node->lru_lock);

	if (!isolated)
		return false;
reclaim:
	reclaimed = kstaled_shrink_list(kstaled, &head, isolated, 0, 0, false);
	atomic_long_add(reclaimed, &kstaled->direct_reclaimed);

	return reclaimed;
}

static bool kstaled_reclaim_pages(struct kstaled_struct *kstaled,
				  bool file, bool flush)
{
	int i;
	LIST_HEAD(head);
	unsigned long isolated = 0;
	unsigned long reclaimed = 0;
	unsigned long threshold = SWAP_BATCH * num_online_cpus();

	VM_BUG_ON(!current_is_kswapd());
	VM_BUG_ON(kstaled->reclaim_size[KSTALED_SWAP + !file]);

	for (i = 0; i < ARRAY_SIZE(kstaled->reclaim_list); i++) {
		VM_BUG_ON(!list_empty(kstaled->reclaim_list + i) ==
			  !kstaled->reclaim_size[i]);

		if (!flush && kstaled->reclaim_size[i] < kstaled_reclaim_batch(i))
			continue;

		list_splice_init(kstaled->reclaim_list + i, &head);
		isolated += kstaled->reclaim_size[i];
		kstaled->reclaim_size[i] = 0;
	}

	if (!isolated && !flush)
		return false;

	if (file)
		goto reclaim;

	spin_lock(&kstaled->direct_reclaim_lock);

	VM_BUG_ON(!list_empty(&kstaled->direct_reclaim_list) ==
		  !kstaled->direct_reclaim_size);

	if (flush) {
		list_splice_tail_init(&kstaled->direct_reclaim_list, &head);
		isolated += kstaled->direct_reclaim_size;
		kstaled->direct_reclaim_size = 0;
	} else if (kstaled->direct_reclaim_size < threshold) {
		count_vm_events(PGREFILL, isolated);
		list_splice_init(&head, &kstaled->direct_reclaim_list);
		kstaled->direct_reclaim_size += isolated;
		isolated = 0;
	}

	spin_unlock(&kstaled->direct_reclaim_lock);

	if (!flush)
		wake_up(&kstaled->reclaim_wait);
reclaim:
	if (isolated)
		reclaimed += kstaled_shrink_list(kstaled, &head, isolated,
						 0, 0, file);
	kstaled->reclaimed += reclaimed;
	return reclaimed;
}

static inline bool kstaled_need_resched(spinlock_t *lock, unsigned long scanned)
{
	lockdep_assert_held(lock);

	if (scanned % KSTALED_MIN_SCANNED)
		return false;

	if (!(scanned % KSTALED_MAX_SCANNED))
		return true;

	return spin_is_contended(lock) || need_resched();
}

static struct page *kstaled_cond_resched(struct kstaled_struct *kstaled,
					 enum lru_list lru, struct page *prev)
{
	bool reclaimable;
	struct page *page = &kstaled->iter;
	struct pglist_data *node = kstaled_node(kstaled);
	bool file = is_file_lru(lru);

	lockdep_assert_held(&node->lru_lock);
	VM_BUG_ON(!rcu_read_lock_held());
	VM_BUG_ON_PAGE(!PageLRU(page), page);
	VM_BUG_ON_PAGE(page_count(page), page);

	if (file)
		__ClearPageSwapBacked(page);
	else
		__SetPageSwapBacked(page);

	list_add(&page->lru, &prev->lru);

	rcu_read_unlock();
	spin_unlock_irq(&node->lru_lock);

	if (kstaled_reclaim_pages(kstaled, file, false))
		cond_resched();

	reclaimable = kstaled_lru_reclaimable(file);

	while (!spin_trylock_irq(&node->lru_lock))
		cond_resched();
	rcu_read_lock();

	prev = reclaimable ? list_prev_entry(page, lru) : NULL;

	list_del(&page->lru);

	return prev;
}

static void kstaled_update_stats(struct kstaled_struct *kstaled,
				 enum lru_list lru, unsigned long scanned)
{
	int i;
	unsigned long isolated = 0;
	unsigned long unevicted = 0;
	unsigned long deactivated = 0;
	bool file = is_file_lru(lru);
	struct pglist_data *node = kstaled_node(kstaled);
	struct lruvec *lruvec = node_lruvec(node);

	lockdep_assert_held(&node->lru_lock);
	VM_BUG_ON(!scanned);

	for (i = 0; i < MAX_NR_ZONES; i++) {
		if (kstaled->isolated[i]) {
			isolated += kstaled->isolated[i];
			update_lru_size(lruvec, lru, i, -kstaled->isolated[i]);
			kstaled->isolated[i] = 0;
		}

		if (kstaled->unevicted[i]) {
			unevicted += kstaled->unevicted[i];
			update_lru_size(lruvec, lru, i, -kstaled->unevicted[i]);
			update_lru_size(lruvec, LRU_UNEVICTABLE, i,
					kstaled->unevicted[i]);
			kstaled->unevicted[i] = 0;
		}

		if (kstaled->deactivated[i]) {
			VM_BUG_ON(!is_active_lru(lru));

			deactivated += kstaled->deactivated[i];
			update_lru_size(lruvec, lru, i, -kstaled->deactivated[i]);
			update_lru_size(lruvec, lru - LRU_ACTIVE, i,
					kstaled->deactivated[i]);
			kstaled->deactivated[i] = 0;
		}
	}

	if (isolated)
		__mod_node_page_state(node, NR_ISOLATED_ANON + file, isolated);
	if (unevicted)
		__count_vm_events(UNEVICTABLE_PGCULLED, unevicted);
	if (deactivated)
		__count_vm_events(PGDEACTIVATE, deactivated);

	__count_vm_events(PGSCAN_KSWAPD, scanned);
	kstaled->scanned += scanned;
}

static struct page *kstaled_reset_buckets(struct kstaled_struct *kstaled,
					  enum lru_list lru)
{
	int i;
	bool file = is_file_lru(lru);
	struct pglist_data *node = kstaled_node(kstaled);
	struct lruvec *lruvec = node_lruvec(node);

	lockdep_assert_held(&node->lru_lock);

	i = ARRAY_SIZE(kstaled->buckets[file]);
	while (i--) {
		struct page *page = &kstaled->buckets[file][i];

		VM_BUG_ON_PAGE(!PageLRU(page), page);
		VM_BUG_ON_PAGE(page_count(page), page);
		VM_BUG_ON_PAGE(PageSwapBacked(page) == file, page);

		list_move_tail(&page->lru, lruvec->lists + lru);
	}

	i = ARRAY_SIZE(kstaled->buckets[file]) - 1;
	return list_prev_entry(&kstaled->buckets[file][i], lru);
}

static void kstaled_walk_pages(struct kstaled_struct *kstaled, enum lru_list lru)
{
	unsigned usage;
	struct page *page, *prev;
	unsigned long scanned = 0;
	bool file = is_file_lru(lru);
	bool active = is_active_lru(lru);
	struct pglist_data *node = kstaled_node(kstaled);
	struct lruvec *lruvec = node_lruvec(node);
	unsigned long bits = file ? BIT(PG_reclaim) : 0;
	unsigned long mask = active ? BIT(PG_active) : 0;

	while (!spin_trylock_irq(&node->lru_lock))
		cond_resched();
	rcu_read_lock();

	if (active)
		page = list_last_entry(lruvec->lists + lru, struct page, lru);
	else
		page = kstaled_reset_buckets(kstaled, lru);

	for (prev = list_prev_entry(page, lru);
	     &page->lru != lruvec->lists + lru;
	     page = prev, prev = list_prev_entry(prev, lru)) {
		int npages = hpage_nr_pages(page);
		enum zone_type zone = page_zonenum(page);
		enum kstaled_action action = kstaled_page_action(kstaled, page);

		VM_BUG_ON_PAGE(!PageLRU(page), page);
		VM_BUG_ON_PAGE(PageUnevictable(page), page);
		VM_BUG_ON_PAGE(PageActive(page) != active, page);
		VM_BUG_ON_PAGE(PageSwapBacked(page) == file, page);

		if (&prev->lru != lruvec->lists + lru)
			prefetchw(&prev->flags);

		switch (action) {
		case KSTALED_KEEP:
			usage = kstaled_shift_usage(page, mask, 0);
			kstaled->avail[usage] += npages;
			list_move(&page->lru, &kstaled->buckets[file][usage].lru);
			if (active)
				kstaled->deactivated[zone] += npages;
			break;
		case KSTALED_UNEVICT:
			set_mask_bits(&page->flags, mask,
				      KSTALED_USAGE_MSB | BIT(PG_unevictable));
			list_move(&page->lru, lruvec->lists + LRU_UNEVICTABLE);
			kstaled->unevicted[zone] += npages;
			break;
		case KSTALED_DROP:
		case KSTALED_SWAP:
		case KSTALED_WRITEBACK:
			usage = kstaled_get_usage(page);
			kstaled->target[usage] -= npages;
			if (!get_page_unless_zero(page))
				break;
			kstaled_shift_usage(page, BIT(PG_lru) | mask, bits);
			list_move(&page->lru, kstaled->reclaim_list + action);
			kstaled->reclaim_size[action] += npages;
			kstaled->isolated[zone] += npages;
			break;
		default:
			VM_BUG_ON(true);
		}

		if (!kstaled_need_resched(&node->lru_lock, ++scanned))
			continue;

		kstaled_update_stats(kstaled, lru, scanned);
		scanned = 0;

		prev = kstaled_cond_resched(kstaled, lru, prev);
		if (!prev)
			break;
	}

	if (scanned)
		kstaled_update_stats(kstaled, lru, scanned);

	rcu_read_unlock();
	spin_unlock_irq(&node->lru_lock);

	if (scanned)
		cond_resched();
}

/*
 * Traverse page lists to reclaim pages with the lowest usage counter
 * values and shift the usage counters.
 */
static void kstaled_reclaim_lru(struct kstaled_struct *kstaled)
{
	enum lru_list lru;

	VM_BUG_ON(memchr_inv(kstaled->reclaim_size, 0,
			     sizeof(kstaled->reclaim_size)));

	for_each_evictable_lru(lru) {
		bool file = is_file_lru(lru);

		if (!kstaled_lru_reclaimable(file))
			continue;

		kstaled_walk_pages(kstaled, lru);
		kstaled_reclaim_pages(kstaled, file, is_active_lru(lru));
	}
}

static void kstaled_may_compact(struct kstaled_struct *kstaled, unsigned interval)
{
	int i;
	LIST_HEAD(head);
	int order = 0;
	struct pglist_data *node = kstaled_node(kstaled);
	unsigned long reclaimed = kstaled->reclaimed;

	reclaimed += atomic_long_xchg(&kstaled->direct_reclaimed, 0);
	reclaimed += kstaled_shrink_list(kstaled, &head, 0, interval,
					 kstaled->scanned, false);
	if (!reclaimed)
		return;

	for (i = 0; i < MAX_NR_ZONES; i++) {
		struct zone *zone = node->node_zones + i;

		if (!managed_zone(zone) || !zone->compact_defer_shift)
			continue;

		order = max(order, zone->compact_order_failed);
	}

	order = min(order, MAX_ORDER - 1);
	if (order && (1 << order) < reclaimed)
		wakeup_kcompactd(node, order, MAX_NR_ZONES);
}

static unsigned kstaled_should_reclaim(struct kstaled_struct *kstaled)
{
	int i;
	unsigned interval;
	unsigned long avail, total;
	unsigned long min = 0, free = 0, used = 0;
	struct pglist_data *node = kstaled_node(kstaled);

	/* assume all zones are subject to reclaim for now */
	for (i = 0; i < MAX_NR_ZONES; i++) {
		enum lru_list lru;
		struct zone *zone = node->node_zones + i;

		if (!managed_zone(zone))
			continue;

		min += min_wmark_pages(zone);
		free += zone_page_state_snapshot(zone, NR_FREE_PAGES);

		for_each_lru(lru)
			used += zone_page_state_snapshot(zone,
					NR_ZONE_LRU_BASE + lru);
	}

	total = free + used;
	avail = free > min ? free - min : 0;
	if (!total || total <= min) {
		WARN_ONCE(true, "kstaled: total pages %lu min pages %lu",
			  total, min);
		return 0;
	}

	i = avail * ARRAY_SIZE(kstaled_intervals) / total;
	interval = READ_ONCE(kstaled_intervals[i]);
	if (interval && interval <= kstaled->ticks - kstaled->reclaim_tick) {
		kstaled->reclaim_tick = kstaled->ticks++;
		return interval;
	}

	if (avail)
		wake_up_all(&kstaled->reclaim_wait);

	kstaled->ticks++;
	return 0;
}

static void kstaled_calc_target(struct kstaled_struct *kstaled, unsigned interval)
{
	int i;
	unsigned long target = 0;
	struct pglist_data *node = kstaled_node(kstaled);

	memset(kstaled->target, 0, sizeof(kstaled->target));

	for (i = 0; i < MAX_NR_ZONES; i++) {
		struct zone *zone = node->node_zones + i;

		if (!managed_zone(zone))
			continue;

		target += high_wmark_pages(zone);
	}

	target = max(target, kstaled->reclaimed * kstaled->interval / interval);

	/* never reclaim pages found used in the last scan */
	for (i = 0; i < KSTALED_MAX_USAGE >> 1; i++) {
		if (kstaled->avail[i] <= 0) {
			kstaled->target[i] = UINT_MAX;
		} else if (target > kstaled->avail[i]) {
			target -= kstaled->avail[i];
			kstaled->target[i] = UINT_MAX;
		} else {
			kstaled->target[i] = target;
			break;
		}
	}

	/* always reclaim pages with the lowest usage count */
	kstaled->target[0] = UINT_MAX;

	kstaled->interval = interval;
	kstaled->scanned = kstaled->reclaimed = 0;
	memset(kstaled->avail, 0, sizeof(kstaled->avail));
}

static int kstaled_node_worker(void *data)
{
	DEFINE_WAIT(wait);
	struct kstaled_struct *kstaled = data;

	set_freezable();
	current->flags |= PF_MEMALLOC | PF_SWAPWRITE | PF_KSWAPD;

	while (!kthread_should_stop()) {
		unsigned interval;
		int tick = READ_ONCE(kstaled_enabled) ? HZ : 0;

		if (try_to_freeze())
			continue;

		if (!tick)
			goto sleep;

		tick += jiffies;

		interval = kstaled_should_reclaim(kstaled);
		if (interval) {
			lru_add_drain_all();
			/* first pass: traverse PMD list */
			kstaled_walk_tables(kstaled);
			kstaled_calc_target(kstaled, interval);
			/* second pass: traverse page lists */
			kstaled_reclaim_lru(kstaled);
			kstaled_may_compact(kstaled, interval);
		}

		tick -= jiffies;
		if (tick <= 0)
			continue;
sleep:
		prepare_to_wait(&kstaled_wait, &wait, TASK_INTERRUPTIBLE);
		schedule_timeout(tick ? : MAX_SCHEDULE_TIMEOUT);
		finish_wait(&kstaled_wait, &wait);
	}

	return 0;
}

static ssize_t intervals_show(struct kobject *kobj, struct kobj_attribute *attr,
			      char *buf)
{
	int i;
	int n = 0;

	for (i = 0; i < ARRAY_SIZE(kstaled_intervals) - 1; i++)
		n += snprintf(buf + n, PAGE_SIZE - n, "%u ",
			      kstaled_intervals[i]);

	return n + snprintf(buf + n, PAGE_SIZE - n, "%u\n",
			    kstaled_intervals[i]);
}

static ssize_t intervals_store(struct kobject *kobj, struct kobj_attribute *attr,
			       const char *buf, size_t len)
{
	int i;
	typeof(*kstaled_intervals) *intervals;
	int err = 0;
	char *str = (void *)buf;
	int size = sizeof(kstaled_intervals);

	str = strim(str);
	if (!*str)
		return -EINVAL;

	intervals = kzalloc(size, GFP_KERNEL);
	if (!intervals)
		return -ENOMEM;

	for (i = 0; i < ARRAY_SIZE(kstaled_intervals); i++) {
		intervals[i] = simple_strtoull(str, &str, 0);
		if (!*str)
			break;

		if (!isspace(*str)) {
			err = -EINVAL;
			goto failed;
		}

		while (isspace(*str))
			str++;
	}

	if (i == ARRAY_SIZE(kstaled_intervals)) {
		err = -E2BIG;
		goto failed;
	}

	while (i--) {
		if (intervals[i] > intervals[i + 1]) {
			err = -EINVAL;
			goto failed;
		}
	}

	memcpy(kstaled_intervals, intervals, size);

	kstaled_enabled = !!memchr_inv(intervals, 0, size);
	if (kstaled_enabled)
		wake_up_all(&kstaled_wait);
failed:
	kfree(intervals);

	return err ? : len;
}

static struct kobj_attribute kstaled_intervals_attr = __ATTR_RW(intervals);

static struct attribute *kstaled_attrs[] = {
	&kstaled_intervals_attr.attr,
	NULL
};

static struct attribute_group kstaled_attr_group = {
	.name = "kstaled",
	.attrs = kstaled_attrs,
};

static int __init kstaled_module_init(void)
{
	int i, j;
	int err;
	struct task_struct *task;
	struct pglist_data *node = NODE_DATA(first_memory_node);
	struct kstaled_struct *kstaled = &node->kstaled;
	struct lruvec *lruvec = node_lruvec(node);

	INIT_LIST_HEAD(&kstaled->pmdp_list);
	spin_lock_init(&kstaled->pmdp_list_lock);

	for (i = 0; i < ARRAY_SIZE(kstaled->reclaim_list); i++)
		INIT_LIST_HEAD(kstaled->reclaim_list + i);

	INIT_LIST_HEAD(&kstaled->direct_reclaim_list);
	spin_lock_init(&kstaled->direct_reclaim_lock);

	init_waitqueue_head(&kstaled->reclaim_wait);

	/* pages are sorted into buckets based on usage count */
	spin_lock_irq(&node->lru_lock);
	for (i = 0; i < ARRAY_SIZE(kstaled->buckets); i++) {
		enum lru_list lru = i ? LRU_INACTIVE_FILE : LRU_INACTIVE_ANON;

		for (j = 0; j < ARRAY_SIZE(kstaled->buckets[i]); j++) {
			struct page *page = &kstaled->buckets[i][j];

			page_mapcount_reset(page);
			INIT_LIST_HEAD(&page->lru);
			SetPageLRU(page);
			if (!is_file_lru(lru))
				__SetPageSwapBacked(page);
			list_add(&page->lru, lruvec->lists + lru);
		}
	}
	spin_unlock_irq(&node->lru_lock);

	/* page used as a placeholder when iterating lru list */
	page_mapcount_reset(&kstaled->iter);
	INIT_LIST_HEAD(&kstaled->iter.lru);
	SetPageLRU(&kstaled->iter);

	err = sysfs_create_group(mm_kobj, &kstaled_attr_group);
	if (err) {
		pr_err("kstaled: failed to create sysfs group\n");
		return err;
	}

	task = kthread_run(kstaled_node_worker, kstaled, "kstaled");
	err = PTR_ERR_OR_ZERO(task);
	if (err) {
		pr_err("kstaled: failed to start worker thread\n");
		sysfs_remove_group(mm_kobj, &kstaled_attr_group);
		return err;
	}

	return 0;
}

late_initcall(kstaled_module_init);

static void kstaled_free_ptep(struct rcu_head *head)
{
	struct page *page = container_of(head, struct page, rcu_head);

	__free_page(page);
}

static void kstaled_free_pmdp(struct rcu_head *head)
{
	struct page *page = container_of(head, struct page, rcu_head);

	/* pmdp_list overlaps with mapping */
	page->mapping = NULL;
	__free_page(page);
}

inline bool kstaled_is_enabled(void)
{
	return READ_ONCE(kstaled_enabled);
}

bool kstaled_put_ptep(struct page *page)
{
	VM_BUG_ON_PAGE(!PageTable(page), page);

	if (!kstaled_has_ref(page))
		return false;

	if (kstaled_put_ref(page))
		return true;

	pgtable_page_dtor(page);
	call_rcu_sched(&page->rcu_head, kstaled_free_ptep);

	return true;
}

bool kstaled_put_pmdp(struct page *page)
{
	struct kstaled_struct *kstaled;

	if (!kstaled_has_ref(page))
		return false;

	if (kstaled_put_ref(page))
		return true;

	kstaled = &NODE_DATA(page_to_nid(page))->kstaled;
	spin_lock(&kstaled->pmdp_list_lock);
	list_del_rcu(&page->pmdp_list);
	spin_unlock(&kstaled->pmdp_list_lock);

	pgtable_pmd_page_dtor(page);
	call_rcu_sched(&page->rcu_head, kstaled_free_pmdp);

	return true;
}

void kstaled_init_ptep(pmd_t *pmd, struct page *page)
{
	VM_BUG_ON_PAGE(!PageTable(page), page);

	/* ignore temporary pmd_t during thp split */
	if (object_is_on_stack(pmd))
		return;

	lockdep_assert_held(ptlock_ptr(virt_to_page(pmd)));

	if (kstaled_has_ref(virt_to_page(pmd)) && !kstaled_has_ref(page))
		kstaled_init_ref(page);
}

void kstaled_init_pmdp(struct mm_struct *mm, pmd_t *pmd)
{
	struct page *page;
	struct kstaled_struct *kstaled;

	/* ignore static mm_struct like init_mm, etc. */
	if (core_kernel_data((unsigned long)mm))
		return;

	lockdep_assert_held(&mm->page_table_lock);

	page = virt_to_page(pmd);
	if (kstaled_has_ref(page))
		return;

	kstaled_init_ref(page);

	VM_BUG_ON_PAGE(page->mapping, page);

	kstaled = &NODE_DATA(page_to_nid(page))->kstaled;
	spin_lock(&kstaled->pmdp_list_lock);
	list_add_tail_rcu(&page->pmdp_list, &kstaled->pmdp_list);
	spin_unlock(&kstaled->pmdp_list_lock);
}

inline unsigned kstaled_get_usage(struct page *page)
{
	unsigned usage = (READ_ONCE(page->flags) & KSTALED_USAGE_MASK) >>
			 KSTALED_USAGE_PGOFF;

	BUILD_BUG_ON(KSTALED_USAGE_PGOFF < NR_PAGEFLAGS);

	return usage;
}

inline void kstaled_set_usage(struct page *page, unsigned usage)
{
	unsigned long old, new;

	do {
		old = READ_ONCE(page->flags);
		new = (old & ~KSTALED_USAGE_MASK) |
		      (((unsigned long)usage << KSTALED_USAGE_PGOFF) &
		       KSTALED_USAGE_MASK);
		if (old == new)
			break;
	} while (cmpxchg(&page->flags, old, new) != old);
}

inline void kstaled_mark_accessed(struct page *page)
{
	if (!test_bit(KSTALED_USAGE_MSB, &page->flags))
		set_bit(KSTALED_USAGE_MSB, &page->flags);
}

/*
 * Allocation is throttled before retrying after a failed allocation
 * attempt.
 */
bool kstaled_made_progress(struct kstaled_struct *kstaled)
{
	DEFINE_WAIT(wait);
	long timeout = HZ;

	if (kstaled_direct_reclaim(kstaled, false))
		return true;

#ifdef CONFIG_LOW_MEM_NOTIFY
	low_mem_notify();
#endif

	if (fatal_signal_pending(current))
		return false;

	if (kstaled_direct_reclaim(kstaled, true))
		return true;

	if ((current->flags & PF_KTHREAD) ||
	    (current->mm && atomic_read(&current->mm->unthrottled)))
		return true;

	prepare_to_wait_exclusive(&kstaled->reclaim_wait, &wait, TASK_KILLABLE);
	count_vm_event(PGSCAN_DIRECT_THROTTLE);
	timeout = schedule_timeout(timeout);
	finish_wait(&kstaled->reclaim_wait, &wait);

	if (timeout)
		kstaled_direct_reclaim(kstaled, false);

	return timeout;
}

inline void kstaled_inc_unthrottled(void)
{
	VM_BUG_ON(!current->mm);

	if (current->mm)
		atomic_inc(&current->mm->unthrottled);
}

inline void kstaled_dec_unthrottled(void)
{
	if (current->mm)
		atomic_dec(&current->mm->unthrottled);
}
