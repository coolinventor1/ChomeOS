/*
 * Debug helper to dump the current raw page tables for a process via /proc.
 * As opposed to the pagemap file, this ignores any vmas or page structs and
 * just prints the raw page mappings.
 *
 * Derived from arm/x86 page table dumping code:
 * (C) Copyright 2008 Intel Corporation
 *
 * Author: Arjan van de Ven <arjan@linux.intel.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; version 2
 * of the License.
 */
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/pagemap.h>
#include <linux/ptrace.h>
#include <linux/slab.h>

#include <asm/div64.h>
#include <asm/pgtable.h>
#include "internal.h"

struct page_tables_entry {
	pgd_t pgd;
	pud_t pud;
	pmd_t pmd;
	pte_t pte;
};

#define PAGE_TABLES_ENTRY_SIZE sizeof(struct page_tables_entry)

struct page_tables_state {
	struct page_tables_entry *buffer;
	unsigned long len, pos;
	pgd_t *pgd;
	pud_t *pud;
	pmd_t *pmd;
	pte_t *pte;
};

static void emit_entry(struct page_tables_state *state)
{
	if (state->pos < state->len) {
		struct page_tables_entry *entry = state->buffer + state->pos++;

		memcpy(&entry->pgd, state->pgd, sizeof(pgd_t));
		memcpy(&entry->pud, state->pud, sizeof(pud_t));
		memcpy(&entry->pmd, state->pmd, sizeof(pmd_t));
		memcpy(&entry->pte, state->pte, sizeof(pte_t));
	}
}

static void dump_zero_pmd(struct page_tables_state *state,
			  unsigned long start, unsigned long end)
{
	pte_t zero_pte;

	memset(&zero_pte, 0, sizeof(pte_t));
	state->pte = &zero_pte;

	memset(&zero_pte, 0, sizeof(zero_pte));
	for (; start < end; start += PAGE_SIZE)
		emit_entry(state);
}

static void dump_zero_pud(struct page_tables_state *state,
			  unsigned long start, unsigned long end)
{
	unsigned long next;
	pmd_t zero_pmd;

	memset(&zero_pmd, 0, sizeof(pmd_t));
	state->pmd = &zero_pmd;

	do {
		next = pmd_addr_end(start, end);
		dump_zero_pmd(state, start, next);
	} while (start = next, start != end);
}

static void dump_zero_pgd(struct page_tables_state *state,
			  unsigned long start, unsigned long end)
{
	unsigned long next;
	pud_t zero_pud;

	memset(&zero_pud, 0, sizeof(pud_t));
	state->pud = &zero_pud;

	do {
		next = pud_addr_end(start, end);
		dump_zero_pud(state, start, next);
	} while (start = next, start != end);
}

static void walk_pte(struct page_tables_state *state,
		     pmd_t *pmd, unsigned long start, unsigned long end)
{
	pte_t *pte = pte_offset_map(pmd, start);

	while (start < end && state->pos < state->len) {
		state->pte = pte;
		emit_entry(state);
		start += PAGE_SIZE;
		pte++;
	}

	pte_unmap(pte);
}

static void walk_pmd(struct page_tables_state *state,
		     pud_t *pud, unsigned long start, unsigned long end)
{
	unsigned long next;
	pmd_t *pmd = pmd_offset(pud, start);

	do {
		state->pmd = pmd;
		next = pmd_addr_end(start, end);
		if (pmd_none(*pmd) || pmd_large(*pmd) || !pmd_present(*pmd))
			dump_zero_pmd(state, start, next);
		else
			walk_pte(state, pmd, start, end);
		pmd++;
	} while (start = next, start != end);
}

static void walk_pud(struct page_tables_state *state,
		     pgd_t *pgd, unsigned long start, unsigned long end)
{
	unsigned long next;
	pud_t *pud = pud_offset(pgd, start);

	do {
		state->pud = pud;
		next = pud_addr_end(start, end);
		if (!pud_none(*pud))
			walk_pmd(state, pud, start, next);
		else
			dump_zero_pud(state, start, next);
		pud++;
	} while (start = next, start != end);
}

static void walk_pgd(struct page_tables_state *state,
		     struct mm_struct *mm, unsigned long start,
		     unsigned long end)
{
	unsigned long next;
	pgd_t *pgd = pgd_offset(mm, start);

	do {
		state->pgd = pgd;
		next = pgd_addr_end(start, end);
		if (!pgd_none(*pgd))
			walk_pud(state, pgd, start, next);
		else
			dump_zero_pgd(state, start, next);
		pgd++;
	} while (start = next, start != end);
}

static ssize_t page_tables_read(struct file *file, char __user *buf,
				size_t count, loff_t *ppos)
{
	unsigned long pos = *ppos;
	int ret = -ESRCH;
	struct task_struct *task = NULL;
	struct mm_struct *mm = NULL;
	struct page_tables_state state;
	unsigned long start = 0, end = 0;

	/* Check parameters. */
	if (do_div(pos, PAGE_TABLES_ENTRY_SIZE) ||
	    (count % PAGE_TABLES_ENTRY_SIZE)) {
		ret = -EINVAL;
		goto out;
	}

	/* Grab task and mm. */
	task = get_proc_task(file_inode(file));
	if (!task)
		goto out;

	mm = mm_access(task, PTRACE_MODE_READ);
	if (!mm || IS_ERR(mm)) {
		ret = PTR_ERR(mm);
		goto out_put_task;
	}

	/* Allocate an output buffer. */
	state.pos = 0;
	state.len = (PMD_SIZE >> PAGE_SHIFT);
	state.buffer = kmalloc(state.len * PAGE_TABLES_ENTRY_SIZE,
			       GFP_TEMPORARY);
	if (!state.buffer) {
		ret = -ENOMEM;
		goto out_put_mm;
	}

	/* Figure out the virtual range to walk. The number of records is the
	 * minimum of the requested count in bytes and state.buffer size. Both
	 * start and end are clamped to the task size.
	 */
	start = min(pos << PAGE_SHIFT, TASK_SIZE_OF(task));
	end = start + (min(count / PAGE_TABLES_ENTRY_SIZE,
			   state.len) << PAGE_SHIFT);
	end = min(end, TASK_SIZE_OF(task));

	/* Start dumping. */
	down_read(&mm->mmap_sem);
	walk_pgd(&state, mm, start, end);
	up_read(&mm->mmap_sem);

	/* Copy output to user. */
	count = min(count, PAGE_TABLES_ENTRY_SIZE * state.pos);
	if (copy_to_user(buf, state.buffer, count)) {
		ret = -EFAULT;
		goto out_free_buffer;
	}

	*ppos += count;
	ret = count;

out_free_buffer:
	kfree(state.buffer);
out_put_mm:
	mmput(mm);
out_put_task:
	put_task_struct(task);
out:
	return ret;
}

static int page_tables_open(struct inode *inode, struct file *file)
{
	/* do not disclose physical addresses: attack vector */
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	return 0;
}

const struct file_operations proc_page_tables_operations = {
	.open		= page_tables_open,
	.read		= page_tables_read,
	.llseek		= mem_lseek,
};
