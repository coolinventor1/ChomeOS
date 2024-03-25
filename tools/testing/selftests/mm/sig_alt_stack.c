// SPDX-License-Identifier: GPL-2.0
#define _GNU_SOURCE
#define __SANE_USERSPACE_TYPES__
#include <errno.h>
#include <linux/elf.h>
#include <linux/futex.h>
#include <time.h>
#include <sys/time.h>
#include <sys/syscall.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <signal.h>
#include <assert.h>
#include <stdlib.h>
#include <ucontext.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ptrace.h>
#include <setjmp.h>
#include <linux/types.h>
#include "pkeyutil.h"

stack_t altstack;
int g_pkey;
void *addr1 = (void *)0x5000000;
int sigaltstack_size = 64 * 1024;

void signal_handler_usr1(int signum, siginfo_t *info, void *context)
{
	print_sigframe_pkru((unsigned long long)altstack.ss_sp, altstack.ss_size);
	printf("handle sign done:PKRU=%x\n", read_pkru());
}

// use altstack + mmap
void register_usr1()
{
	void * ptr;
	int size = sigaltstack_size;
	int ret;

	reserve_pkeys();

	//create normal PKEY.
	g_pkey = sys_pkey_alloc(0, 0);
	//create PKEY WITH ALTSTK
	//g_pkey = sys_pkey_alloc(1, 0);
	assert(g_pkey > 0);
	printf("use pkey=%d\n", g_pkey);

	//allocate a memory at fixed address
	ptr = mmap(addr1, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
	assert(ptr == (void *)addr1);

	// assign pkey to the memory.
	ret = sys_mprotect_pkey((void *)ptr, size, PROT_READ | PROT_WRITE, g_pkey);
	assert(!ret);

	altstack.ss_sp = ptr;
	assert(altstack.ss_sp != 0);
	altstack.ss_flags = 0;
	altstack.ss_size = sigaltstack_size;

	ret = sigaltstack(&altstack, NULL);
	assert(ret == 0);

	/*sigset_t - signals to block while in the handler */
	/* get the old signal mask. */
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_sigaction = signal_handler_usr1;
	sa.sa_flags = SA_ONSTACK | SA_SIGINFO;
	sigemptyset(&sa.sa_mask);
	ret = sigaction(SIGUSR1, &sa, NULL);
	assert(ret == 0);
}

void test_signal_usr1()
{
	register_usr1();
	//allow rw access to altstack.
	set_pkey_rw(g_pkey);
	int pkru_before = read_pkru();
	printf("PKRU(before raise USR1):%x, pid:%d\n", read_pkru(), getpid());
	int ret = raise(SIGUSR1);
	assert(ret == 0);
	int pkru_after = read_pkru();
	printf("PKRU(after sigreturn):%x, pid:%d\n", read_pkru(), getpid());
	assert(pkru_before == pkru_after);
}

int main(void)
{
	printf("pid:%d\n", getpid());
	test_signal_usr1();
	return 0;
}
