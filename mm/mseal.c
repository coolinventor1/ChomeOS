// SPDX-License-Identifier: GPL-2.0
/*
 *  Implement mseal() syscall.
 *
 *  Copyright 2023 Google Inc.
 *
 *  Author: Jeff Xu <jeffxu@google.com>
 */

#include <linux/mman.h>
#include <linux/mm.h>
#include <linux/syscalls.h>
#include <linux/sched.h>
#include "internal.h"

#define MM_SEAL_ALL ( \
	MM_SEAL_MSEAL | \
	MM_SEAL_MPROTECT | \
	MM_SEAL_MUNMAP | \
	MM_SEAL_MMAP | \
	MM_SEAL_MREMAP)

static bool can_do_mseal(unsigned int types, unsigned int flags)
{
	if (types & ~MM_SEAL_ALL)
		return false;

	if (flags)
		return false;

	return true;
}

/*
 * check if a vma is sealed for a syscall from user space.
 * return true, if syscall is allowed.
 */
bool can_modify_vma(struct vm_area_struct *vma, enum mm_action action,
		    enum caller_origin called)
{
	if (called == ON_BEHALF_OF_KERNEL)
		return true;

	switch (action) {
	case MM_ACTION_MPROTECT:
		if (vma->vm_seals & VM_SEAL_MPROTECT)
			return false;
		break;

	case MM_ACTION_MUNMAP:
		if (vma->vm_seals & VM_SEAL_MUNMAP)
			return false;
		break;

	case MM_ACTION_MREMAP:
		if (vma->vm_seals & VM_SEAL_MREMAP)
			return false;
		break;

	case MM_ACTION_MMAP:
		if (vma->vm_seals & VM_SEAL_MMAP)
			return false;
		break;
	}

	return true;
}

/*
 * Check if the vmas of a memory range are allowed to be modified.
 * the memory ranger can have a gap (unallocated memory).
 * return true, if syscall is allowed.
 */
bool can_modify_mm(struct mm_struct *mm, unsigned long start, unsigned long end,
		   enum mm_action action, enum caller_origin called)
{
	struct vm_area_struct *vma;

	if (called == ON_BEHALF_OF_KERNEL)
		return true;

	vma = find_vma_intersection(mm, start, end);
	if (!vma)
		return true;

	while (true) {
		if (!can_modify_vma(vma, action, called))
			return false;

		if (end <= vma->vm_end)
			break;

		vma = vma->vm_next;
		if (!vma)
			break;
		if (vma->vm_start >= end)
			break;
	}

	// Allow by default.
	return true;
}

/*
 * Check if a seal type can be added to VMA.
 */
static bool can_add_vma_seals(struct vm_area_struct *vma, unsigned int newSeals)
{
	if ((vma->vm_seals & VM_SEAL_MSEAL) &&
	    (newSeals & ~(vma->vm_seals & VM_SEAL_ALL)))
		return false;

	return true;
}

static int mseal_fixup(struct vm_area_struct *vma, struct vm_area_struct **prev,
		       unsigned long start, unsigned long end,
		       unsigned int addtypes)
{
	struct mm_struct *mm = vma->vm_mm;
	int ret = 0;

	if (addtypes & ~(vma->vm_seals & VM_SEAL_ALL)) {
		/*
		 * Handle split at start and end.
		 * Note: sealed VMA doesn't merge with other VMAs.
		 */
		if (start != vma->vm_start) {
			ret = split_vma(mm, vma, start, 1);
			if (ret)
				goto out;
		}

		if (end != vma->vm_end) {
			ret = split_vma(mm, vma, end, 0);
			if (ret)
				goto out;
		}

		vma->vm_seals |= addtypes;
	}

out:
	*prev = vma;
	return ret;
}

static unsigned int convert_user_seal_type(unsigned int types)
{
	unsigned int newtypes = VM_SEAL_NONE;

	if (types & MM_SEAL_MSEAL)
		newtypes |= VM_SEAL_MSEAL;

	if (types & MM_SEAL_MPROTECT)
		newtypes |= VM_SEAL_MPROTECT;

	if (types & MM_SEAL_MUNMAP)
		newtypes |= VM_SEAL_MUNMAP;

	if (types & MM_SEAL_MMAP)
		newtypes |= VM_SEAL_MMAP;

	if (types & MM_SEAL_MREMAP)
		newtypes |= VM_SEAL_MREMAP;

	return newtypes;
}

/*
 * Check for following:
 * 1> start is part of a valid vma.
 * 2> end is part of a valid vma.
 * 3> No gap (unallocated address) between start and end.
 * 4> requested seal type can be added in given address range.
 */
static int check_mm_seal(unsigned long start, unsigned long end,
			 unsigned int newtypes,
			 struct vm_area_struct **startVma)
{
	unsigned long nstart;
	struct vm_area_struct *vma, *next = NULL;
	int error = 0;

	/* check start address is part of valid vma */
	vma = find_vma(current->mm, start);
	if (!vma || vma->vm_start > start)
		return -ENOMEM;

	*startVma = vma;

	/* going through each vma to update */
	for (nstart = start;;) {
		if (!can_add_vma_seals(vma, newtypes))
			return -EACCES;

		if (vma->vm_end >= end)
			break;

		/* not reach end yet, continue next vma. */
		next = vma->vm_next;
		if (!next || next->vm_start != vma->vm_end) {
			/* unallocated memory found */
			error = -ENOMEM;
			break;
		}

		/* move to next vma */
		vma = vma->vm_next;
		nstart = vma->vm_start;
	}

	return error;
}

static int apply_mm_seal(unsigned long start, unsigned long end,
			 unsigned int newtypes, struct vm_area_struct *vma)
{
	unsigned long nstart, tmp;
	struct vm_area_struct *prev = NULL;
	int error;

	prev = vma->vm_prev;
	if (start > vma->vm_start)
		prev = vma;
	for (nstart = start;;) {
		/* Here we know that vma->vm_start <= nstart < vma->vm_end. */
		tmp = vma->vm_end;
		if (tmp > end)
			tmp = end;

		error = mseal_fixup(vma, &prev, nstart, tmp, newtypes);
		if (error)
			break;

		nstart = tmp;
		if (nstart < prev->vm_end)
			nstart = prev->vm_end;
		if (nstart >= end)
			break;

		vma = prev->vm_next;
		if (!vma || vma->vm_start != nstart) {
			error = -ENOMEM;
			break;
		}
	}

	return error;
}

/*
 * mseal(2) seals the calling process's virtual address space from
 * userspace calling VM related syscalls.
 *
 * addr/len: VM address range.
 *  addr must be paged aligned.
 *  if len is not aligned, it will be PAGE_ALIGN implicitly.
 *
 *  The address range by addr/len must meet:
 *   start (addr) must be in a valid VMA.
 *   end (addr + len) must be in a valid VMA.
 *   no gap (unallocated memory) between start and end.
 *
 *  types: bit mask for sealed syscalls.
 *   MM_SEAL_MPROTECT: seal mprotect(2)/pkey_mprotect(2).
 *   MM_SEAL_MUNMAP: seal munmap(2).
 *   MM_SEAL_MMAP: seal mmap(2).
 *   MM_SEAL_MREMAP: seal mremap(2).
 *   MM_SEAL_MSEAL: adding new seal type will be rejected.
 *
 *  flags: reserved.
 *
 * return values:
 *  zero: success
 *  -EINVAL:
 *   invalid seal type.
 *   invalid input flags.
 *   addr is not page aligned.
 *   addr + len overflow.
 *  -ENOMEM:
 *   addr is not a valid address (not allocated).
 *   end (addr + len) is not a valid address.
 *   a gap (unallocated memory) between start and end.
 *  -EACCES:
 *   MM_SEAL_MSEAL applied, adding a new seal is rejected.
 *
 * Note:
 *  user can call mseal(2) multiple times to add new seal types.
 *  adding an already added seal type is a no-action (no error).
 *  adding a new seal type after MM_SEAL_MSEAL will be rejected.
 *  unseal() or removing a seal type is not supported.
 */
static int do_mseal(unsigned long start, size_t len_in, unsigned int types,
		    unsigned int flags)
{
	int ret = 0;
	unsigned long end;
	struct mm_struct *mm = current->mm;
	struct vm_area_struct *vma = NULL;
	unsigned int newtypes;
	size_t len;

	if (!can_do_mseal(types, flags))
		return -EINVAL;

	newtypes = convert_user_seal_type(types);

	start = untagged_addr(start);
	if (!PAGE_ALIGNED(start))
		return -EINVAL;

	len = PAGE_ALIGN(len_in);
	/* Check to see whether len was rounded up from small -ve to zero */
	if (len_in && !len)
		return -EINVAL;

	end = start + len;
	if (end < start)
		return -EINVAL;

	if (end == start)
		return 0;

	if (mmap_write_lock_killable(mm))
		return -EINTR;

	ret = check_mm_seal(start, end, newtypes, &vma);
	if (ret)
		goto out;

	ret = apply_mm_seal(start, end, newtypes, vma);

out:
	mmap_write_unlock(current->mm);
	return ret;
}

SYSCALL_DEFINE4(mseal, unsigned long, start, size_t, len, unsigned int, types, unsigned int,
		flags)
{
	return do_mseal(start, len, types, flags);
}
