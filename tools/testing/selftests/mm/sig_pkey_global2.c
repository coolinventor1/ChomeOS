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

void usr1_handler(int signum)
{
	printf("inside usr1 sig signum=%d, pkru=%x\n", signum, read_pkru());
	print_sigframe_pkru(g_assumeStackBase, g_assumeStackSize);
}

void register_usr1()
{
	struct sigaction sa;
	sa.sa_handler = usr1_handler;
	sigaction(SIGUSR1, &sa, NULL);
}

/* This works in existing kernel.
 * 1> allocate a normal PKEY.
 * 2> apply PKEY to protect a writable global 
 * 3> set current thread to enable all access to pkey
 * 4> register usr1 handling
 * 5> modify global
 * 6> RAISE USR1.
 * 7> verify USR1 is handled and PKRU unchanged after signal
 */

void protect_str_with_pkey_send_usr1()
{
	reserve_pkeys();
	g_pkey = sys_pkey_alloc(0, 0);
	assert(g_pkey > 0);
	protect_str_with_pkey(g_pkey);
	set_pkey_rw(g_pkey);
	modify_str();
	register_usr1();
	int pkru_before = read_pkru();
	printf("(before USR1) pkru=%x\n",pkru_before);
	for (int i=0; i < 100; i++) 
	{
		raise(SIGUSR1);
		int pkru_after = read_pkru();
		//printf("(after USR1) pkru=%x\n",pkru_after);
		assert(pkru_before== pkru_after);
	}
}

int main(int argc, char **argv)
{
	protect_str_with_pkey_send_usr1();
}
