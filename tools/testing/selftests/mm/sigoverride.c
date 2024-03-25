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

#ifdef __i386__

#ifndef SYS_mprotect_key
# define SYS_mprotect_key	380
#endif

#ifndef SYS_pkey_alloc
# define SYS_pkey_alloc		381
# define SYS_pkey_free		382
#endif

#define REG_IP_IDX		REG_EIP
#define si_pkey_offset		0x14

#else

#ifndef SYS_mprotect_key
# define SYS_mprotect_key	329
#endif

#ifndef SYS_pkey_alloc
# define SYS_pkey_alloc		330
# define SYS_pkey_free		331
#endif
#endif

#ifndef u16
#define u16 __u16
#endif

#ifndef u32
#define u32 __u32
#endif

//gcc -mxsave      -o sig -O2 -g -std=gnu99 -pthread -Wall sigoverride.c -lrt -ldl -lm

int sigaltstack_size = 64 * 1024;

extern void *__libc_stack_end;
stack_t altstack;

#ifndef PKEY_DISABLE_ACCESS
# define PKEY_DISABLE_ACCESS	0x1
#endif

#ifndef PKEY_DISABLE_WRITE
# define PKEY_DISABLE_WRITE	0x2
#endif

#define PKEY_BITS_PER_PKEY	2
#define PKEY_MASK	(PKEY_DISABLE_ACCESS | PKEY_DISABLE_WRITE)

sigjmp_buf buf;

static inline u32 pkey_bit_position(int pkey)
{
	return pkey * PKEY_BITS_PER_PKEY;
}

static inline unsigned int __read_pkey_reg(void)
{
	unsigned int eax, edx;
	unsigned int ecx = 0;
	unsigned int pkey_reg;

	asm volatile(".byte 0x0f,0x01,0xee\n\t"
		     : "=a" (eax), "=d" (edx)
		     : "c" (ecx));
	pkey_reg = eax;
	return pkey_reg;
}

static inline void __write_pkey_reg(unsigned long long pkey_reg)
{
	unsigned int eax = pkey_reg;
	unsigned int ecx = 0;
	unsigned int edx = 0;

	asm volatile(".byte 0x0f,0x01,0xef\n\t"
		     : : "a" (eax), "c" (ecx), "d" (edx));
	assert(pkey_reg == __read_pkey_reg());
}

static inline unsigned long long set_pkey_bits(unsigned long long reg, int pkey, unsigned long long flags)
{
	u32 shift = pkey_bit_position(pkey);
	/* mask out bits from pkey in old value */
	reg &= ~((unsigned long long)PKEY_MASK << shift);
	/* OR in new bits for pkey */
	reg |= (flags & PKEY_MASK) << shift;
	return reg;
}

static inline unsigned long long get_pkey_bits(unsigned long long reg, int pkey)
{
	u32 shift = pkey_bit_position(pkey);
	/*
	 * shift down the relevant bits to the lowest two, then
	 * mask off all the other higher bits
	 */
	return ((reg >> shift) & PKEY_MASK);
}

static u32 get_pkey(int pkey)
{
	return (u32)get_pkey_bits(__read_pkey_reg(), pkey);
}

static void set_pkey(int pkey, unsigned long pkey_value)
{
	u32 mask = (PKEY_DISABLE_ACCESS | PKEY_DISABLE_WRITE);
	unsigned long long new_pkey_reg;

	assert(!(pkey_value & ~mask));
	new_pkey_reg = set_pkey_bits(__read_pkey_reg(), pkey, pkey_value);
	__write_pkey_reg(new_pkey_reg);
}

void pkey_disable_set(int pkey, int value)
{
	int pkey_new;

	assert(value & (PKEY_DISABLE_ACCESS | PKEY_DISABLE_WRITE));

	pkey_new = get_pkey(pkey);
	pkey_new |= value;
	set_pkey(pkey, pkey_new);
}

void pkey_disable_clear(int pkey, int value)
{
	int pkey_new;

	assert(value & (PKEY_DISABLE_ACCESS | PKEY_DISABLE_WRITE));

	pkey_new = get_pkey(pkey);
	pkey_new &= ~value;

	set_pkey(pkey, pkey_new);
}

void pkey_write_allow(int pkey)
{
	pkey_disable_clear(pkey, PKEY_DISABLE_WRITE);
}
void pkey_write_deny(int pkey)
{
	pkey_disable_set(pkey, PKEY_DISABLE_WRITE);
}
void pkey_access_allow(int pkey)
{
	pkey_disable_clear(pkey, PKEY_DISABLE_ACCESS);
}
void pkey_access_deny(int pkey)
{
	pkey_disable_set(pkey, PKEY_DISABLE_ACCESS);
}

int g_pkey;
void inner()
{
/*
	pkey_write_allow(g_pkey);
	pkey_access_allow(g_pkey);
	printf(">>>>===============SIGUSR1============================\n");

	unsigned long stackbase = (unsigned long) altstack.ss_sp;
	unsigned long stacktop = (unsigned long) altstack.ss_sp + altstack.ss_size;
	printf("PKRU: %x\n", __read_pkey_reg());
	void *stack_ptr;
	asm("movq %%rsp,%0" : "=r"(stack_ptr));
	printf("stackbase=%lx, stack_ptr=%lx, stacktop=%lx, PKRU=%x\n",  stackbase, (unsigned long)stack_ptr, stacktop, __read_pkey_reg());

	//search signal stack for PKRU pattern:0xCCCC0000
	for (unsigned long itr = stackbase; itr < stacktop; itr=itr+4) {
		unsigned int val = *(unsigned int *) itr;
		if (val == 0x46505845) {
			printf("found majic2 at offset %lx, modify PKRU at offset majic2-8\n",stacktop-itr);
			// majic2 is at offset 38, PKRU is at offset 40.
			*(unsigned int *) (itr-8) = 0xcc00cc00;
		}
	//	   if (val != 0 || stacktop-itr <= 0x30) printf("%lx:%x\n",itr,val);
		// offset 8f0
		if (val == 0x46505853) printf("found majic1 at offset %lx\n",stacktop-itr);
		// offset 40
		if (val == 0xCCCC0000) printf("found 0xCCCC0000 at offset %lx\n",stacktop-itr);
		// offset 40
		if (val == 0xccffffcc) printf("found ccfffffcc at offset %lx\n",stacktop-itr);
		// offset 38
		if (val == 0xccffffcc) {
		// override
		 *(unsigned int *) itr = 0xcc00cc00;
		 printf("found ccfffffcc at offset %lx, override to 0xcc00cc00\n",stacktop-itr);
		 }
		 if (val == 0x46505845) {
		 printf("found majic2 at offset %lx\n",stacktop-itr);
		 }
	}
*/
	printf("handle sign done\n");
}

void signal_handler_usr1(int signum, siginfo_t *info, void *context)
{
	inner(signum, info, context);
}

// use altstack + malloc
void setup_sigusr1_1()
{
	altstack.ss_sp = malloc(sigaltstack_size);
	assert(altstack.ss_sp != 0);
	altstack.ss_flags = 0;
	altstack.ss_size = sigaltstack_size;

	int ret = sigaltstack(&altstack, NULL);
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

int sys_pkey_alloc(unsigned long flags, unsigned long init_val)
{
	int ret = syscall(SYS_pkey_alloc, flags, init_val);
	return ret;
}

int sys_pkey_free(unsigned long pkey)
{
	int ret = syscall(SYS_pkey_free, pkey);
	return ret;
}

int sys_mprotect_pkey(void *ptr, size_t size, unsigned long orig_prot,
		      unsigned long pkey)
{
	int sret;

	errno = 0;
	sret = syscall(SYS_mprotect_key, ptr, size, orig_prot, pkey);
	return sret;
}

void *addr1 = (void *)0x5000000;
void *addr2 = (void *)0x5001000;
void *addr3 = (void *)0x5002000;
void *addr4 = (void *)0x5003000;
void setup_single_fixed_address_with_pkey(int size, int *pkeyOut,
					  void **ptrOut)
{
	int pkey;
	void *ptr;
	int ret;

	pkey = sys_pkey_alloc(1, 0);
	assert(pkey > 0);
	printf("new pkdy=%d\n", pkey);

	ptr = mmap(addr1, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
	assert(ptr == (void *)addr1);

	// assign pkey to the memory.
	ret = sys_mprotect_pkey((void *)ptr, size, PROT_READ | PROT_WRITE, pkey);
	assert(!ret);

	*pkeyOut = pkey;
	*ptrOut = ptr;
}

void inner2()
{
	printf("inner 2 enter\n");
	siglongjmp(buf,1);
	printf("inner 2 exit\n");
}

void signal_handler_usr2(int signum, siginfo_t *info, void *context)
{
	inner2(signum, info, context);
}

// use altstack + mmap
void setup_sigusr1_2()
{
	void * ptr;
	int pkey;

	// create 1 first
	pkey = sys_pkey_alloc(1, 0);
	assert(pkey > 0);

	setup_single_fixed_address_with_pkey(sigaltstack_size, &g_pkey, &ptr);
	pkey_access_allow(g_pkey);
	pkey_write_allow(g_pkey);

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
	sa.sa_sigaction = signal_handler_usr1;
	sa.sa_flags = SA_ONSTACK | SA_SIGINFO;
	sigemptyset(&sa.sa_mask);
	ret = sigaction(SIGUSR1, &sa, NULL);
	assert(ret == 0);

	pkey_write_deny(g_pkey);
}

// use altstack + mmap
void setup_sigusr2()
{
	void * ptr;
	int pkey;

	// create 1 first
	pkey = sys_pkey_alloc(1, 0);
	assert(pkey > 0);

	setup_single_fixed_address_with_pkey(sigaltstack_size, &g_pkey, &ptr);
	pkey_access_allow(g_pkey);
	pkey_write_allow(g_pkey);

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
	sa.sa_sigaction = signal_handler_usr2;
	sa.sa_flags = SA_ONSTACK | SA_SIGINFO;
	sigemptyset(&sa.sa_mask);
	ret = sigaction(SIGUSR2, &sa, NULL);
	assert(ret == 0);

	pkey_write_deny(g_pkey);
}


void test_signal_usr1()
{
	setup_sigusr1_2();
	printf("PKRU(before):%x, pid:%d\n", __read_pkey_reg(), getpid());
	int ret = raise(SIGUSR1);
	assert(ret == 0);
	sleep(2);
	printf("PKRU(after):%x, pid:%d\n", __read_pkey_reg(), getpid());
	sys_pkey_free(g_pkey);
	munmap(addr1, sigaltstack_size);
}

void test_signal_usr2()
{
	setup_sigusr2();
	printf("PKRU(before):%x, pid:%d\n", __read_pkey_reg(), getpid());
	if (!sigsetjmp(buf,1)) {
		printf("sigsetjmp\n");

		printf("raising SIGUSR2\n");
		int ret = raise(SIGUSR2);
		assert(ret == 0);
	} else {
		printf("jmp from handler\n");
		sleep(5);
	}
	printf("PKRU(after):%x, pid:%d\n", __read_pkey_reg(), getpid());
	sleep(2);
}

int main(void)
{
	test_signal_usr1();
	//printf("PKRU(after)test_signal_usr1:%x\n", __read_pkey_reg());
	//test_signal_usr2();
	printf("PKRU(after) test_signal_usr2:%x\n", __read_pkey_reg());
	return 0;
}
