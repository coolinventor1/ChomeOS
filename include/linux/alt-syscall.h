#ifndef _ALT_SYSCALL_H
#define _ALT_SYSCALL_H

#include <linux/list.h>
#include <linux/sched.h>
#include <asm/syscall.h>

#define ALT_SYS_CALL_NAME_MAX	32

struct alt_sys_call_table {
	char name[ALT_SYS_CALL_NAME_MAX + 1];
	sys_call_ptr_t *table;
	int size;
#ifdef CONFIG_COMPAT
	sys_call_ptr_t *compat_table;
	int compat_size;
#endif
	struct list_head node;
};

#ifdef CONFIG_ALT_SYSCALL
int arch_dup_sys_call_table(struct alt_sys_call_table *table);
int arch_set_sys_call_table(struct alt_sys_call_table *table);

int register_alt_sys_call_table(struct alt_sys_call_table *table);
int set_alt_sys_call_table(char __user *name);
#else
static inline int arch_dup_sys_call_table(struct alt_sys_call_table *table)
{
	return -ENOTSUP;
}
static inline int arch_set_sys_call_table(struct alt_sys_call_table *table)
{
	return -ENOTSUP;
}
static inline int register_alt_sys_call_table(struct alt_sys_call_table *table)
{
	return -ENOTSUP;
}
static inline int set_alt_sys_call_table(char __user *name)
{
	return -ENOTSUP;
}
#endif

#endif /* _ALT_SYSCALL_H */
