/*
 * Alternate Syscall Table Demo
 *
 * Copyright 2014 Google Inc. All Rights Reserved
 *
 * Authors:
 *      Kees Cook   <keescook@chromium.org>
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

/***

#include <stdio.h>
#include <linux/prctl.h>
#include <sys/syscall.h>

int native_getpid(void)
{
	return syscall(__NR_getpid);
}

int main(void)
{
	printf("pid:%d\n", native_getpid());
	if (prctl(0x43724f53, 1, "getpid-is-1")) {
		perror("prctl");
		return 1;
	}
	printf("Syscall table flipped\n");

	// This should return 1.
	printf("pid:%d\n", native_getpid());

	// This should fail with EIO.
	if (prctl(0x43724f53, 1, "getpid-is-1")) {
		perror("prctl");
		return 1;
	}
	return 0;
}

**/
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/alt-syscall.h>

#include <uapi/linux/prctl.h>

static struct alt_sys_call_table entry = {
	.name = "getpid-is-1",
};

/* Replaced syscall example. */
static asmlinkage long alt_sys_getpid(void)
{
	return 1;
}

/* Chained syscall example. */
static asmlinkage long (*orig_prctl)(int,
				     unsigned long, unsigned long,
				     unsigned long, unsigned long);

static asmlinkage long alt_sys_prctl(int option,
				     unsigned long arg2,
				     unsigned long arg3,
				     unsigned long arg4,
				     unsigned long arg5)
{
	/* Block further syscall changes. */
	if (option == PR_BRILLO && arg2 == PR_BRILLO_SET_SYSCALL_TABLE)
		return -EIO;

	return orig_prctl(option, arg2, arg3, arg4, arg5);
}

static int __init poc_module_init(void)
{
	int rc;

	rc = arch_dup_sys_call_table(&entry);
	if (rc) {
		pr_err("failed to arch_dup_sys_call_table: %d\n", rc);
		return rc;
	}

	/* Save original entry point, just like DOS TSR. :) */
	orig_prctl = (void *)entry.table[__NR_prctl];

	/* Override syscalls. */
	entry.table[__NR_getpid] = (sys_call_ptr_t)alt_sys_getpid;
	entry.table[__NR_prctl] = (sys_call_ptr_t)alt_sys_prctl;
#ifdef CONFIG_COMPAT
	/* Redirect compat syscalls too: */
	entry.compat_table[__NR_ia32_getpid] = (sys_call_ptr_t)alt_sys_getpid;
	entry.compat_table[__NR_ia32_prctl] = (sys_call_ptr_t)alt_sys_prctl;
	/* Or instead, entirely kill compat syscalls: */
	entry.compat_size = 0;
	kfree(entry.compat_table);
	entry.compat_table = NULL;
#endif

	/* As there is no way to unregister later, lock our refcount first. */
	if (!try_module_get(THIS_MODULE)) {
		rc = -EIO;
		goto failed;
	}

	rc = register_alt_sys_call_table(&entry);
	if (rc) {
		pr_err("failed to register_alt_sys_call_table: %d\n", rc);
		goto failed;
	}

	return 0;

failed:
	kfree(entry.table);
#ifdef CONFIG_COMPAT
	kfree(entry.compat_table);
#endif
	return rc;
}

static void __exit poc_module_exit(void)
{
	/* We intentionally blocked being unloaded. */
	BUG_ON("no way to unregister alternate syscall tables!\n");
}

module_init(poc_module_init);
module_exit(poc_module_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Alternate syscall table PoC");
MODULE_AUTHOR("Kees Cook <keescook@chromium.org>");
