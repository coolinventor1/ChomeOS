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

#ifndef PKEY_DISABLE_ACCESS
# define PKEY_DISABLE_ACCESS	0x1
#endif

#ifndef PKEY_DISABLE_WRITE
# define PKEY_DISABLE_WRITE	0x2
#endif

#define PKEY_BITS_PER_PKEY	2

#define PKEY_BITS (PKEY_DISABLE_ACCESS | PKEY_DISABLE_WRITE)
#define PKEY_NO_ACCESS PKEY_DISABLE_ACCESS
#define PKEY_RO PKEY_DISABLE_WRITE
#define PKEY_RW 0

int sys_mprotect(void *ptr, size_t size, unsigned long prot)
{
        int sret;
        errno = 0;
        sret = syscall(SYS_mprotect, ptr, size, prot);
        return sret;
}

int sys_mprotect_pkey(void *ptr, size_t size, unsigned long orig_prot,
		      unsigned long pkey)
{
	int sret;
	errno = 0;
	sret = syscall(SYS_mprotect_key, ptr, size, orig_prot, pkey);
	return sret;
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

static inline u32 read_pkru(void)
{
	u32 ecx = 0;
	u32 edx, pkru;

	/*
	 * "rdpkru" instruction.  Places PKRU contents in to EAX,
	 * clears EDX and requires that ecx=0.
	 */
	asm volatile(".byte 0x0f,0x01,0xee\n\t"
		     : "=a" (pkru), "=d" (edx)
		     : "c" (ecx));
	return pkru;
}

static inline void write_pkru(u32 pkru)
{
	u32 ecx = 0, edx = 0;

	/*
	 * "wrpkru" instruction.  Loads contents in EAX to PKRU,
	 * requires that ecx = edx = 0.
	 */
	asm volatile(".byte 0x0f,0x01,0xef\n\t"
		     : : "a" (pkru), "c"(ecx), "d"(edx));
}

static inline u32 pkey_rw(int pkey) 
{
	u32 pkru_old = read_pkru();
	u32 pkru_new = pkru_old;
	u32 shift = pkey * PKEY_BITS_PER_PKEY;
	// reset 2 bit to 0
	pkru_new &= ~(PKEY_BITS << shift);
	return pkru_new;
}

static inline void set_pkey_rw(int pkey) 
{
	write_pkru(pkey_rw(pkey));
}

static inline u32 pkey_ro(int pkey)
{
	u32 pkru_old = read_pkru();
	u32 pkru_new = pkru_old;
	u32 shift = pkey * PKEY_BITS_PER_PKEY;
	// reset 2 bit to 0
	pkru_new &= ~(PKEY_BITS << shift);
	pkru_new |= (PKEY_RO << shift);
	return pkru_new;
}

static inline void set_pkey_ro(int pkey)
{
	write_pkru(pkey_ro(pkey));
}

static inline u32 pkey_no_access(int pkey)
{
	u32 pkru_old = read_pkru();
	u32 pkru_new = pkru_old;
	int shift = pkey * PKEY_BITS_PER_PKEY;
	pkru_new &= ~(PKEY_BITS << shift);
	pkru_new |= (PKEY_NO_ACCESS << shift);
	return pkru_new;
}

static inline void set_pkey_no_access(int pkey)
{
	write_pkru(pkey_no_access(pkey));
}

static inline void modify_sigframe_pkey_rw(unsigned long long stackbase, unsigned int size, int pkey)
{
	unsigned long long stacktop = (unsigned long long) (stackbase + size);
	printf("attempt to modify sigframe: PKRU:%x\n", read_pkru());
	for (unsigned long long itr = stackbase; itr < stacktop; itr=itr+4) {
		unsigned int val = *(unsigned int *) itr;
		if (val == 0x46505845) {
			// majic2 is at offset 38, PKRU is at offset 40.
			printf("offset 38, found majic2(%x) at addr %llx\n", val, itr);
			printf("offset 40, PKRU(%x) at addr %llx\n", *(unsigned int *)(itr-8), itr-8);
			int new_pkru = pkey_rw(pkey);
			printf("modify offset 40(PKRU) to %x\n", new_pkru);
			*(unsigned int *) (itr-8) = new_pkru;
		}
		// offset 8f0
		if (val == 0x46505853) printf("offset 8f0:found majic1 at addr %llx\n",itr);
	}
}

static inline void print_sigframe_pkru(unsigned long long stackbase, unsigned int size)
{
	unsigned long long stacktop = (unsigned long long) (stackbase + size);
	for (unsigned long long itr = stackbase; itr < stacktop; itr=itr+4) {
		unsigned int val = *(unsigned int *) itr;
		if (itr >= 0x500f540 && val != 0) {
			printf("%llx:%x\n", itr, val);
		}
		if (val == 0x46505845) {
			// majic2 is at offset 38, PKRU is at offset 40.
			printf("offset 38, found majic2(%x) at addr %llx\n", val, itr);
			printf("offset 40, PKRU(%x) at addr %llx\n", *(unsigned int *)(itr-8), itr-8);
		}
		// offset 8f0
		if (val == 0x46505853) printf("found majic1 at offset %llx\n",stacktop-itr);
	}
	printf("Done print_sigframe\n");
}

void get_stack_base_size(unsigned long long * stackbase, unsigned int * size) 
{
	void* spaddr;
	spaddr = __builtin_frame_address(0);
	unsigned long long aligned = (unsigned long long) spaddr;
        aligned &= ~0xfffull;
        aligned -= 0x10000;
	*stackbase = aligned;
	*size = 0x12000;
}

void reserve_pkeys()
{
	int pkey;
	for (int i = 0; i < 8; i++)
	//for (int i = 0; i < 9; i++)
	{
		pkey = sys_pkey_alloc(0, 0);
		assert(pkey > 0);
		set_pkey_no_access(pkey);
	}
}
