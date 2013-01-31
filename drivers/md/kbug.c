/* Copyright (c) 2011 The Chromium OS Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

#if __KERNEL__
	#include <linux/kernel.h>
	#include <linux/module.h>
	#include <linux/highmem.h>
	#include <linux/string.h>
	#include <linux/sched.h>
	#include <linux/spinlock.h>
#else
	#include <stdarg.h>
	#include <stdio.h>
	#include <string.h>
#endif

#include "kbug.h"

enum {	PR_PAGE = 8960,
	MAX_PR = 5 * PR_PAGE,
	HALF_PR = MAX_PR / 2,
	MIN_FREE = HALF_PR / 2 };


static char Pr[MAX_PR];
static char *Next = Pr;
static char *BeginLine = Pr;

#if __KERNEL__
	static DEFINE_SPINLOCK(Pr_lock);
	static unsigned long	Flags;
	static void		*Current;
	static unsigned		Nesting;

	static void lock (void)
	{
		if (Current == current) {
			++Nesting;
			return;
		}
		spin_lock_irqsave( &Pr_lock, Flags);
		Current = current;
		Nesting = 1;
	}

	static void unlock (void)
	{
		--Nesting;
		if (!Nesting) {
			Current = 0;
			spin_unlock_irqrestore( &Pr_lock, Flags);
		}
	}
#else
	static void lock (void) {}
	static void unlock (void) {}
#endif

static void begin (void)
{
	lock();
	BeginLine = Next;
}

static void end (void)
{
	*Next = '\0';
#if __KERNEL__
	printk("<1>%s", BeginLine);
#else
	printf("K:%s", BeginLine);
#endif
	unlock();
}

static void vpr (const char *fmt, va_list args)
{
	long r;
	long n;

	r = &Pr[MAX_PR] - Next;
	if (r < MIN_FREE) {
		memmove(Pr, &Pr[HALF_PR], HALF_PR);
		memset( &Pr[HALF_PR], 0, HALF_PR);
		Next -= HALF_PR;
		if (BeginLine < &Pr[HALF_PR]) {
			BeginLine = Pr;
		} else {
			BeginLine -= HALF_PR;
		}
		r += HALF_PR;
	}
	n = vsnprintf(Next, r, fmt, args);
	if (n > 0) Next += n;
}

static void pr (const char *fmt, ...)
{
	va_list	args;

	va_start(args, fmt);
	vpr(fmt, args);
	va_end(args);
}

static void prlabel(const char *fn, unsigned line, const char *label)
{
	pr("TAYSOM: %s<%d> %s=", fn, line, label);
}

enum {	PAGE_SZ = 4096 / sizeof(unsigned long long),
	PER_LINE = 8,
	PER_PRINTK = 4,
	NUM_PRINTK = 1 // PAGE_SZ / PER_LINE / PER_PRINTK
};

#ifdef __KERNEL__
static int delay (void)
{
	int	i;
	int	sum = 0;

	for (i = 0; i < 1000000; i++) {
		sum += i;
	}
	return sum;
}

static void prpage (const unsigned long long *page)
{
	int 		i;
	int		j;
	int		k;
	unsigned	offset = 0;

	for (k = 0; k < NUM_PRINTK; k++) {
		begin();
		for (i = 0; i < PER_PRINTK; i++) {
			pr("%3x:", offset);
			for (j = 0; j < PER_LINE; j++) {
				pr(" %16llx", *page++);
				offset += sizeof(unsigned long long);
			}
			pr("\n");
		}
		end();
		if (0) delay();
	}
}
#else
static void prpage (const unsigned long long *page)
{
	int 		i;
	int		j;
	unsigned	offset = 0;

	for (i = 0; i < PAGE_SZ / PER_LINE; i++) {
		pr("%3x:", offset);
		for (j = 0; j < PER_LINE; j++) {
			pr(" %16llx", *page++);
			offset += sizeof(unsigned long long);
		}
		pr("\n");
	}
}
#endif

char *kprget (void)
{
	lock();
	*Next = '\0';
	unlock();
	return Pr;
}

int kfn (const char *fn)
{
	begin();
	pr("TAYSOM: %s\n", fn);
	end();
	return 1;
}

int khere (const char *fn, unsigned line)
{
	begin();
	pr("TAYSOM: %s<%d>\n", fn, line);
	end();
	return 1;
}

int kpr (const char *fn, unsigned line, const char *fmt, ...)
{
	va_list	args;

	begin();
	pr("TAYSOM: %s<%d> ", fn, line);
	va_start(args, fmt);
	vpr(fmt, args);
	va_end(args);
	end();
	return 1;
}

int kprs (const char *fn, unsigned line, const char *label, const void *s)
{
	begin();
	prlabel(fn, line, label);
	pr("%s\n", s);
	end();
	return 1;
}

int kprp (const char *fn, unsigned line, const char *label, const void *p)
{
	begin();
	prlabel(fn, line, label);
	pr("%p\n", p);
	end();
	return 1;
}

int kprd (const char *fn, unsigned line, const char *label, long long d)
{
	begin();
	prlabel(fn, line, label);
	pr("%lld\n", d);
	end();
	return 1;
}

int kpru (const char *fn, unsigned line, const char *label, unsigned long long u)
{
	begin();
	prlabel(fn, line, label);
	pr("%llu\n", u);
	end();
	return 1;
}

int kprx (const char *fn, unsigned line, const char *label, unsigned long long x)
{
	begin();
	prlabel(fn, line, label);
	pr("%llx\n", x);
	end();
	return 1;
}

int kprsha (const char *fn, unsigned line, const char *label, void *sha)
{
	unsigned char	*s = sha;
	int	i;

	begin();
	prlabel(fn, line, label);
	for (i = 0; i < 20; i++) {
		pr("%.2x", s[i]);
	}
	pr("\n");
	end();
	return 1;
}

#ifdef __KERNEL__
int kprpage(const char *fn, unsigned line, const char *label, struct page *pg)
{
	void	*buf;

	begin();
	prlabel(fn, line, label);
	pr("\n");
	end();
	buf = kmap_atomic(pg, KM_USER0);
	prpage(buf);
	kunmap_atomic(buf, KM_USER0);
	return 1;
}

#else

int kprpage (const char *fn, unsigned line, const char *label, const void *page)
{
	begin();
	prlabel(fn, line, label);
	pr("\n");
	prpage(page);
	end();
	return 1;
}
#endif

int kpr_ul (int index, int n, const unsigned long ul[n])
{
	int	i;

	begin();
	pr("TAYSOM %d:", index);
	for (i = 0; i < n; i++) {
		pr(" %lld", *ul++);
	}
	end();
	return 1;
}

#ifndef __KERNEL__
#include <stdio.h>
#include <stdlib.h>

#include <eprintf.h>
#include <style.h>

#include <kbug.h>

void testpage (void)
{
	enum { PAGE_SIZE = 4096 / sizeof(unsigned long long) };
	unsigned long long	page[PAGE_SIZE];
	int	i;
	int	j;
	int	x = 0;

	for (j = 0; j < 12; j++) {
		kPRd(j);
		for (i = 0; i < PAGE_SIZE; i++, x++) {
			page[i] = x;
		}
		kPRpage(page);
	}
}

int main (int argc, char *argv[])
{
	char	*string = "This is a string";
	unint	x = -17;
	unsigned long	v[5] = { 3, 77, 16, 12345, 2 };
	int	i;

	if (0) {
		kFN;
		kHERE;
		kPRs(string);
		kPRp(string);
		kPRd(x);
		kPRu(x);
		kPRx(x);
		printf("%s", kprget());
		testpage();
		kpr_ul(3, 5, v);
	} else {
		for (i = 0; i < 20; i++) {
			nFN;
			nHERE;
			nPRs("string");
			nPRx(x+i);
			nPRd(x+i);
			nPRp(&x+i);
		}
	}
	return 0;
}
#endif
