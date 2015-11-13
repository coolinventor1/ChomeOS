/*
 * Chromium OS alt-syscall tables
 *
 * Copyright (C) 2015 Google, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/alt-syscall.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/syscalls.h>

#include <asm/unistd.h>

struct syscall_whitelist {
	const char *name;
	const unsigned int *whitelist;
	unsigned int nr_whitelist;
#ifdef CONFIG_COMPAT
	const unsigned int *compat_whitelist;
	unsigned int nr_compat_whitelist;
#endif
};

#ifdef CONFIG_COMPAT
#define SYSCALL_WHITELIST_COMPAT(x)					\
	.compat_whitelist = x ## _compat_whitelist,			\
	.nr_compat_whitelist = ARRAY_SIZE(x ## _compat_whitelist),
#else
#define SYSCALL_WHITELIST_COMPAT(x)
#endif

#define SYSCALL_WHITELIST(x)						\
	{								\
		.name = #x,						\
		.whitelist = x ## _whitelist,				\
		.nr_whitelist = ARRAY_SIZE(x ## _whitelist),		\
		SYSCALL_WHITELIST_COMPAT(x)				\
	}

static unsigned int test_whitelist[] = {
	__NR_exit,
	__NR_exit_group,
	__NR_open,
	__NR_close,
	__NR_read,
};

#ifdef CONFIG_COMPAT
static unsigned int test_compat_whitelist[] = { };
#endif

static struct syscall_whitelist whitelists[] = {
	SYSCALL_WHITELIST(test),
};

static int alt_syscall_apply_whitelist(const struct syscall_whitelist *wl,
				       struct alt_sys_call_table *t)
{
	unsigned int i;
	DECLARE_BITMAP(whitelist, t->size);

	bitmap_zero(whitelist, t->size);
	for (i = 0; i < wl->nr_whitelist; i++) {
		if (wl->whitelist[i] >= t->size)
			return -EINVAL;
		bitmap_set(whitelist, wl->whitelist[i], 1);
	}

	for (i = 0; i < t->size; i++) {
		if (!test_bit(i, whitelist))
			t->table[i] = (sys_call_ptr_t)sys_ni_syscall;
	}

	return 0;
}

#ifdef CONFIG_COMPAT
static int
alt_syscall_apply_compat_whitelist(const struct syscall_whitelist *wl,
				   struct alt_sys_call_table *t)
{
	unsigned int i;
	DECLARE_BITMAP(whitelist, t->compat_size);

	bitmap_zero(whitelist, t->compat_size);
	for (i = 0; i < wl->nr_compat_whitelist; i++) {
		if (wl->compat_whitelist[i] >= t->compat_size)
			return -EINVAL;
		bitmap_set(whitelist, wl->compat_whitelist[i], 1);
	}

	for (i = 0; i < t->compat_size; i++) {
		if (!test_bit(i, whitelist))
			t->compat_table[i] = (sys_call_ptr_t)sys_ni_syscall;
	}

	return 0;
}
#else
static inline int
alt_syscall_apply_compat_whitelist(const struct syscall_whitelist *wl,
				   struct alt_sys_call_table *t)
{
	return 0;
}
#endif

static int alt_syscall_init_one(const struct syscall_whitelist *wl)
{
	struct alt_sys_call_table *t;
	int err;

	t = kzalloc(sizeof(*t), GFP_KERNEL);
	if (!t)
		return -ENOMEM;
	strncpy(t->name, wl->name, sizeof(t->name));

	err = arch_dup_sys_call_table(t);
	if (err)
		return err;

	err = alt_syscall_apply_whitelist(wl, t);
	if (err)
		return err;
	err = alt_syscall_apply_compat_whitelist(wl, t);
	if (err)
		return err;

	return register_alt_sys_call_table(t);
}

/*
 * Register an alternate syscall table for each whitelist.  Note that the
 * lack of a module_exit() is intentional - once a syscall table is registered
 * it cannot be unregistered.
 *
 * TODO(abrestic) Support unregistering syscall tables?
 */
static int chromiumos_alt_syscall_init(void)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(whitelists); i++) {
		int err;

		err = alt_syscall_init_one(&whitelists[i]);
		if (err)
			pr_warn("Failed to register syscall table %s: %d\n",
				whitelists[i].name, err);
	}

	return 0;
}
module_init(chromiumos_alt_syscall_init);
