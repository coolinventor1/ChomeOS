// SPDX-License-Identifier: GPL-2.0
#include <linux/pagewalk.h>
#include <linux/pagemap.h>
#include <linux/swap.h>
#include <linux/page_idle.h>
#include <linux/shmem_fs.h>

#include <asm/tlbflush.h>

#include "internal.h"
#include "../../mm/internal.h"

enum reclaim_type {
	RECLAIM_FILE = 1,
	RECLAIM_ANON,
	RECLAIM_ALL,
	/*
	 * For safety and backwards compatability, shmem reclaim mode
	 * is only possible by directly using 'shmem', 'all' does not
	 * inlcude shmem.
	 */
	RECLAIM_SHMEM,
};

struct walk_data {
	unsigned long nr_to_try;
	enum reclaim_type type;
};

static int deactivate_pte_range(pmd_t *pmd, unsigned long addr,
				unsigned long end, struct mm_walk *walk)
{
	pte_t *orig_pte, *pte, ptent;
	spinlock_t *ptl;
	struct page *page;
	struct vm_area_struct *vma = walk->vma;
	struct mm_struct *mm = vma->vm_mm;
	unsigned long next = pmd_addr_end(addr, end);

	ptl = pmd_trans_huge_lock(pmd, vma);
	if (ptl) {
		if (!pmd_present(*pmd))
			goto huge_unlock;

		if (is_huge_zero_pmd(*pmd))
			goto huge_unlock;

		page = pmd_page(*pmd);
		if (page_mapcount(page) > 1)
			goto huge_unlock;

		if (next - addr != HPAGE_PMD_SIZE) {
			int err;

			get_page(page);
			spin_unlock(ptl);
			lock_page(page);
			err = split_huge_page(page);
			unlock_page(page);
			put_page(page);
			if (!err)
				goto regular_page;
			return 0;
		}

		pmdp_test_and_clear_young(vma, addr, pmd);
		deactivate_page(page);
huge_unlock:
		spin_unlock(ptl);
		return 0;
	}

regular_page:
	if (pmd_trans_unstable(pmd))
		return 0;

	orig_pte = pte_offset_map_lock(vma->vm_mm, pmd, addr, &ptl);
	for (pte = orig_pte; addr < end; pte++, addr += PAGE_SIZE) {
		ptent = *pte;

		if (!pte_present(ptent))
			continue;

		page = vm_normal_page(vma, addr, ptent);
		if (!page)
			continue;

		if (PageTransCompound(page))  {
			if (page_mapcount(page) != 1)
				break;
			get_page(page);
			if (!trylock_page(page)) {
				put_page(page);
				break;
			}
			pte_unmap_unlock(orig_pte, ptl);
			if (split_huge_page(page)) {
				unlock_page(page);
				put_page(page);
				pte_offset_map_lock(mm, pmd, addr, &ptl);
				break;
			}
			unlock_page(page);
			put_page(page);
			pte = pte_offset_map_lock(mm, pmd, addr, &ptl);
			pte--;
			addr -= PAGE_SIZE;
			continue;
		}

		VM_BUG_ON_PAGE(PageTransCompound(page), page);

		if (page_mapcount(page) > 1)
			continue;

		ptep_test_and_clear_young(vma, addr, pte);
		deactivate_page(page);
	}
	pte_unmap_unlock(orig_pte, ptl);
	cond_resched();
	return 0;
}


static int reclaim_pte_range(pmd_t *pmd, unsigned long addr,
				unsigned long end, struct mm_walk *walk)
{
	pte_t *orig_pte, *pte, ptent;
	spinlock_t *ptl;
	LIST_HEAD(page_list);
	struct page *page;
	int isolated = 0;
	struct vm_area_struct *vma = walk->vma;
	struct walk_data *data = (struct walk_data*)walk->private;
	enum reclaim_type type = 0;
	struct mm_struct *mm = vma->vm_mm;
	unsigned long next = pmd_addr_end(addr, end);

	if (data)
		type = data->type;

	ptl = pmd_trans_huge_lock(pmd, vma);
	if (ptl) {
		if (!pmd_present(*pmd))
			goto huge_unlock;

		if (is_huge_zero_pmd(*pmd))
			goto huge_unlock;

		page = pmd_page(*pmd);
		if (type != RECLAIM_SHMEM && page_mapcount(page) > 1)
			goto huge_unlock;

		if (!data->nr_to_try)
			goto huge_unlock;
		if (next - addr != HPAGE_PMD_SIZE) {
			int err;

			get_page(page);
			spin_unlock(ptl);
			lock_page(page);
			err = split_huge_page(page);
			unlock_page(page);
			put_page(page);
			if (!err)
				goto regular_page;
			return 0;
		}

		if (isolate_lru_page(page))
			goto huge_unlock;

		/*
		 * Reclaim the whole huge page even if it would make us go
		 * over our limit. The alternative would be to split the
		 * huge page, but if we try to do that pmd_trans_unstable()
		 * below would fail, and we wouldn't progress.
		 */
		data->nr_to_try -= min_t(unsigned long, data->nr_to_try,
		    thp_nr_pages(page));

		/* Clear all the references to make sure it gets reclaimed */
		pmdp_test_and_clear_young(vma, addr, pmd);
		ClearPageReferenced(page);
		test_and_clear_page_young(page);
		list_add(&page->lru, &page_list);
huge_unlock:
		spin_unlock(ptl);
		reclaim_pages(&page_list);
		return 0;
	}

regular_page:
	if (pmd_trans_unstable(pmd))
		return 0;

	orig_pte = pte_offset_map_lock(vma->vm_mm, pmd, addr, &ptl);
	for (pte = orig_pte; addr < end; pte++, addr += PAGE_SIZE) {
		if (!data->nr_to_try)
			break;
		ptent = *pte;
		if (!pte_present(ptent))
			continue;

		page = vm_normal_page(vma, addr, ptent);
		if (!page)
			continue;

		if (PageTransCompound(page)) {
			if (type != RECLAIM_SHMEM && page_mapcount(page) != 1)
				break;
			get_page(page);
			if (!trylock_page(page)) {
				put_page(page);
				break;
			}
			pte_unmap_unlock(orig_pte, ptl);

			if (split_huge_page(page)) {
				unlock_page(page);
				put_page(page);
				pte_offset_map_lock(mm, pmd, addr, &ptl);
				break;
			}
			unlock_page(page);
			put_page(page);
			pte = pte_offset_map_lock(mm, pmd, addr, &ptl);
			pte--;
			addr -= PAGE_SIZE;
			continue;
		}

		VM_BUG_ON_PAGE(PageTransCompound(page), page);

		if (!PageLRU(page))
			continue;

		if (type != RECLAIM_SHMEM && page_mapcount(page) > 1)
			continue;

		if (isolate_lru_page(page))
			continue;

		isolated++;
		data->nr_to_try--;
		list_add(&page->lru, &page_list);
		/* Clear all the references to make sure it gets reclaimed */
		ptep_test_and_clear_young(vma, addr, pte);
		ClearPageReferenced(page);
		test_and_clear_page_young(page);
		if (isolated >= SWAP_CLUSTER_MAX) {
			pte_unmap_unlock(orig_pte, ptl);
			reclaim_pages(&page_list);
			isolated = 0;
			pte = pte_offset_map_lock(vma->vm_mm, pmd, addr, &ptl);
			orig_pte = pte;
		}
	}

	pte_unmap_unlock(orig_pte, ptl);
	reclaim_pages(&page_list);

	cond_resched();
	return 0;
}

static void reclaim_mm(struct mm_struct *mm, enum reclaim_type type, unsigned long nr_to_try)
{
	struct vm_area_struct *start, *vma;
	struct mm_walk_ops reclaim_walk = {};
	struct walk_data reclaim_data = {
		.type = type,
		.nr_to_try = nr_to_try,
	};

	mmap_read_lock(mm);

	start = find_vma(mm, 0);
	if (nr_to_try != ULONG_MAX) {
		unsigned int start_idx;

		/*
		 * Try to start at a random VMA to avoid always
		 * reclaiming the same pages.
		 */
		start_idx = get_random_u32() % mm->map_count;
		for (; start_idx && start; start_idx--)
			start = find_vma(mm, start->vm_end);
	}
	BUG_ON(!start);

	vma = start;
	while (reclaim_data.nr_to_try) {
		if (is_vm_hugetlb_page(vma))
			goto next;

		if (vma->vm_flags & VM_LOCKED)
			goto next;

		if (type == RECLAIM_ANON && !vma_is_anonymous(vma))
			goto next;
		if ((type == RECLAIM_FILE || type == RECLAIM_SHMEM)
				&& vma_is_anonymous(vma)) {
			goto next;
		}

		if (vma_is_anonymous(vma) || shmem_file(vma->vm_file)) {
			if (get_nr_swap_pages() <= 0 ||
				get_mm_counter(mm, MM_ANONPAGES) == 0) {
				if (type == RECLAIM_ALL)
					goto next;
				else
					break;
			}

			if (shmem_file(vma->vm_file) && type != RECLAIM_SHMEM)
				goto next;

			reclaim_walk.pmd_entry = reclaim_pte_range;
		} else {
			reclaim_walk.pmd_entry = deactivate_pte_range;
		}

		/*
		 * Use a random start address if we are limited in order
		 * to avoid always hitting the same pages when we only
		 * have a few eligible mappings.
		 */
		if (nr_to_try != ULONG_MAX) {
			unsigned long idx, start;

			idx = (vma->vm_end - vma->vm_start) / PAGE_SIZE;
			idx = idx ? (get_random_u32() % idx) : 0;
			start = vma->vm_start + PAGE_SIZE * idx;

			walk_page_range(mm, start, vma->vm_end,
			    &reclaim_walk, (void *)&reclaim_data);
			if (start != vma->vm_start)
				walk_page_range(mm, vma->vm_start,
				    start, &reclaim_walk,
				    (void *)&reclaim_data);
		} else {
			walk_page_range(mm, vma->vm_start, vma->vm_end,
			    &reclaim_walk, (void *)&reclaim_data);
		}

next:
		vma = find_vma(mm, vma->vm_end);
		if (!vma)
			vma = find_vma(mm, 0);

		/* Already walked through all of them. */
		if (vma == start)
			break;
	}

	flush_tlb_mm(mm);
	mmap_read_unlock(mm);
}

static ssize_t reclaim_write(struct file *file, const char __user *buf,
				size_t count, loff_t *ppos)
{
	struct task_struct *task;
	char buffer[PROC_NUMBUF];
	struct mm_struct *mm;
	enum reclaim_type type;
	unsigned long num;
	char *tok, *type_buf;

	memset(buffer, 0, sizeof(buffer));
	if (count > sizeof(buffer) - 1)
		count = sizeof(buffer) - 1;

	if (copy_from_user(buffer, buf, count))
		return -EFAULT;

	type_buf = strstrip(buffer);
	tok = strsep(&type_buf, " ");
	if (!strcmp(tok, "file"))
		type = RECLAIM_FILE;
	else if (!strcmp(tok, "anon"))
		type = RECLAIM_ANON;
#ifdef CONFIG_SHMEM
	else if (!strcmp(tok, "shmem"))
		type = RECLAIM_SHMEM;
#endif
	else if (!strcmp(tok, "all"))
		type = RECLAIM_ALL;
	else
		return -EINVAL;

	tok = strsep(&type_buf, " ");
	if (!tok || kstrtol(tok, 10, &num) < 0)
		num = ULONG_MAX;

	task = get_proc_task(file->f_path.dentry->d_inode);
	if (!task)
		return -ESRCH;

	mm = get_task_mm(task);
	if (mm) {
		reclaim_mm(mm, type, num);
		mmput(mm);
	}

	put_task_struct(task);

	return count;
}

const struct file_operations proc_reclaim_operations = {
	.write		= reclaim_write,
	.llseek		= noop_llseek,
};
