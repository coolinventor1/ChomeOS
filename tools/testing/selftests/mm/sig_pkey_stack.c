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


unsigned long long g_assumeStackBase; 
unsigned int g_assumeStackSize;

void protect_stack_with_pkey(int pkey)
{
	get_stack_base_size(&g_assumeStackBase, &g_assumeStackSize);
        int ret = sys_mprotect_pkey((void *)g_assumeStackBase, g_assumeStackSize, PROT_READ|PROT_WRITE,pkey);
	printf("add pkey to stack(%llx), size(%x),  ret=%d\n", g_assumeStackBase, g_assumeStackSize, ret);
}

int g_pkey;
void protect_stack_with_pkey_rw()
{
	g_pkey = sys_pkey_alloc(0, 0);
	assert(g_pkey > 0);
	printf("use pkey=%d\n",g_pkey);
	protect_stack_with_pkey(g_pkey);
	set_pkey_rw(g_pkey);
	printf("add rw to pkey(%d), pkru=%x\n",g_pkey, read_pkru());

	printstr();
}

void segv_handler(int signum)
{
	printf("inside SEGV handler, signum=%d,(11==SEGV), pkru=%x\n", signum, read_pkru());
	printf("raise SIGABRT, pkru=%x\n", read_pkru());
	raise(SIGABRT);
}

void register_sigsegv()
{
	struct sigaction sa;
	sa.sa_handler = segv_handler;
	sigaction(SIGSEGV, &sa, NULL);
}

unsigned long long g_assumeStackBase; 
unsigned int g_assumeStackSize;

void usr1_handler(int signum)
{
	printf("inside usr1 sig signum=%d, pkru=%x\n", signum, read_pkru());
	//print_sigframe_pkru(g_assumeStackBase, g_assumeStackSize);
}

void register_usr1()
{
	struct sigaction sa;
	sa.sa_handler = usr1_handler;
	sigaction(SIGUSR1, &sa, NULL);
}

/*
 * This requires a min change: restore PKRU before pass signal to user space
 * otherwise, kernel will set default PKRU 555555540, which doesn't have access stack
 * That will cause an exception inside libc, before reaching user regisered sig handler.
 * 1> allocate a normal PKEY
 * 2> protect stack with this PKEY
 * 3> set thread PKRU to writable to PKEY
 * 4> register sigsegv and user1
 * 5> raise usr1.
 */
void protect_stack_with_pkey_rw_with_sig()
{
	protect_stack_with_pkey_rw();
	register_sigsegv();
	register_usr1();
	int pkru = read_pkru();
	printf("(before) raise SIGUSR1, pkru=%x\n", read_pkru());
	raise(SIGUSR1);
	printf("(after) raise SIGUSR1, pkru=%x\n", read_pkru());
	printf("pid:%d\n", getpid());
	assert(pkru == read_pkru());
}

int main(int argc, char **argv)
{
	printf("pid:%d\n", getpid());
	reserve_pkeys();
	//protect_stack_with_pkey_rw();
	protect_stack_with_pkey_rw_with_sig();
}
