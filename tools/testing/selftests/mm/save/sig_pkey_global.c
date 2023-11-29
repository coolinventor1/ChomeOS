// SPDX-License-Identifier: GPL-2.0
// cat /proc/$(pgrep pkey)/maps
#define _GNU_SOURCE
#include <sys/mman.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <stdbool.h>
#include "../kselftest.h"
#include <syscall.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "pkeyutil.h"

char str[4096] = "Hello world !";
void printstr()
{
	printf("str at (0x%p) is (%s)\n",str,str);
}

void modify_str()
{
	printf("str at (0x%p) is about to be modified\n",str);
	* (char *)(str) = 'h';
	printf("str at (0x%p) is modified \n",str);
}

void read_modify_read()
{
	printstr();
	modify_str();
	printstr();
}

void reserve_pkeys()
{
	int pkey;
	for (int i = 0; i < 2; i++)
	{
		pkey = sys_pkey_alloc(0, 0);
		assert(pkey > 0);
		set_pkey_no_access(pkey);
	}
}

void protect_str_with_pkey(int pkey)
{
        unsigned long long aligned = (unsigned long long) str;
        aligned &= ~0xfffull;
        int ret = sys_mprotect_pkey((void *)aligned,0x1000, PROT_READ|PROT_WRITE,pkey);
	assert(ret==0);
}

int g_pkey;

unsigned long long g_assumeStackBase; 
unsigned int g_assumeStackSize;

void segv_handler(int signum)
{
	printf("inside SEGV handler, signum=%d,(11==SEGV), pkru=%x\n", signum, read_pkru());
	// set PKEY as writeble so we can modify sigframe
	set_pkey_rw(g_pkey);
	printf("add rw to PKRU, pkru=%x\n", read_pkru());
	//modify sigframe so original thread can write to it.
	modify_sigframe_pkey_rw(g_assumeStackBase, g_assumeStackSize, g_pkey);
	//raise(SIGABRT);
	printf("leaving inside SEGV handler, pkru=%x\n", read_pkru());
}

void register_sigsegv()
{
	struct sigaction sa;
	sa.sa_handler = segv_handler;
	sigaction(SIGSEGV, &sa, NULL);
}

/* This works in existing kernel.
 * 1> allocate a normal PKEY.
 * 2> apply PKEY to protect a writable global 
 * 3> set current thread to disable write to pkey
 * 4> register sigsegv handling
 * 5> modify global
 * 6> SIGSIGV is raised, and handled.
 * 7> give RW to pkey, then modify PKRU in sigframe, because PKRU is modified,
 * 8> because sigframe is modified, now original thread cgets access.
 */
void protect_str_with_pkey_write_fail_catch_signal()
{
	get_stack_base_size(&g_assumeStackBase, &g_assumeStackSize);
	reserve_pkeys();
	g_pkey = sys_pkey_alloc(0, 0);
	assert(g_pkey > 0);
	protect_str_with_pkey(g_pkey);
	//set PKEY AS RO 
	set_pkey_ro(g_pkey);
	printstr();
	register_sigsegv();
	printf("(before SEGV) pkru=%x\n",read_pkru());
	//This will trigger SEGV because PKEY is RO.
	modify_str();
	printf("(after SEGV) pkru=%x\n",read_pkru());
	printstr();
}

int main(int argc, char **argv)
{
	//read_modify_read();
	protect_str_with_pkey_write_fail_catch_signal();
}
