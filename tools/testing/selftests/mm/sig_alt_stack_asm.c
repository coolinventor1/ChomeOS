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

#ifndef u16
#define u16 __u16
#endif

#ifndef u32
#define u32 __u32
#endif

#ifndef u64
#define u64 __u64
#endif

//gcc -mxsave  -o sigasm -O2 -g -std=gnu99 -pthread -Wall sig_alt_stack_asm.c sig_alt_stack_asm.s -lrt -ldl -lm

int sigaltstack_size = 2 * 1024 * 1024;

stack_t altstack;
void asm_handler(int);

static inline u32 read_pkru(void)
{
	unsigned int eax, edx;
	unsigned int ecx = 0;
	unsigned pkey_reg;

	asm volatile(".byte 0x0f,0x01,0xee\n\t"
		     : "=a" (eax), "=d" (edx)
		     : "c" (ecx));
	pkey_reg = eax;
	return pkey_reg;
}

static inline void write_pkru(u64 pkey_reg)
{
	unsigned int eax = pkey_reg;
	unsigned int ecx = 0;
	unsigned int edx = 0;

	asm volatile(".byte 0x0f,0x01,0xef\n\t"
		     : : "a" (eax), "c" (ecx), "d" (edx));
	assert(pkey_reg == read_pkru());
}

int g_pkey;
void inner()
{
	write_pkru(0);
	printf("handle sign done\n");
}

void *addr1 = (void *)0x5000000;

void setup_single_fixed_address_with_pkey(int size, int *pkeyOut,
					  void **ptrOut)
{
	int pkey;
	void *ptr;
	int ret;

	pkey = pkey_alloc(0, 0);
	assert(pkey > 0);

	ptr = mmap(addr1, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
	assert(ptr == (void *)addr1);

	// assign pkey to the memory.
	ret = pkey_mprotect((void *)ptr, size, PROT_READ | PROT_WRITE, pkey);
	assert(!ret);

	*pkeyOut = pkey;
	*ptrOut = ptr;
}

// use altstack + mmap
void setup_sigusr1_2()
{
	void * ptr;
	int pkey;
	int status;

	// create a couple of PKEY  first to avoid using 0-2
	for (int i = 0; i < 10; i++) {
		pkey = pkey_alloc(0, 0);
		assert(pkey > 0);
		//set_pkey_no_access(pkey);
		status = pkey_set(pkey, PKEY_DISABLE_ACCESS);
		if (status)
			assert(!status);
	}

	setup_single_fixed_address_with_pkey(sigaltstack_size, &g_pkey, &ptr);
	printf("use pkey=%x\n", g_pkey);
	//set_pkey_rw(g_pkey);
	status = pkey_set(pkey, 0);
	assert(!status);

	altstack.ss_sp = ptr;
	assert(altstack.ss_sp != 0);
	altstack.ss_flags = 0;
	altstack.ss_size = sigaltstack_size;

	int ret = sigaltstack(&altstack, NULL);
	assert(ret == 0);

	/*sigset_t - signals to block while in the handler */
	/* get the old signal mask. */
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = asm_handler;
	sa.sa_flags = SA_ONSTACK | SA_SIGINFO;
	sigemptyset(&sa.sa_mask);
	ret = sigaction(SIGUSR1, &sa, NULL);
	assert(ret == 0);
}

void test_signal_usr1()
{
	int pkru_orig, pkru;
	
	setup_sigusr1_2();

	pkru_orig = read_pkru();
	printf("PKRU(before):%x, pid:%d\n", pkru_orig, getpid());
	int ret = raise(SIGUSR1);
	assert(ret == 0);
	pkru = read_pkru();
	printf("PKRU(after):%x, pid:%d\n", pkru, getpid());
	assert(pkru_orig == pkru);
	pkey_free(g_pkey);
	munmap(addr1, sigaltstack_size);
}

int main(void)
{
	test_signal_usr1();
	printf("PKRU(after) test_signal_usr1:%x\n", read_pkru());
	return 0;
}
