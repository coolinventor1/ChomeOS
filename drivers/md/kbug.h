/* Copyright (c) 2011 The Chromium OS Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

#ifndef _KBUG_H_
#define _KBUG_H_

char *kprget(void);
int kfn(const char *fn);
int khere(const char *fn, unsigned line);
int kpr(const char *fn, unsigned line, const char *fmt, ...);
int kprs(const char *fn, unsigned line, const char *label, const void *s);
int kprp(const char *fn, unsigned line, const char *label, const void *p);
int kprd(const char *fn, unsigned line, const char *label, long long d);
int kpru(const char *fn, unsigned line, const char *label, unsigned long long u);
int kprx(const char *fn, unsigned line, const char *label, unsigned long long x);
#ifdef __KERNEL__
int kprpage(const char *fn, unsigned line, const char *label, struct page *x);
#else
int kprpage(const char *fn, unsigned line, const char *label, const void *x);
#endif
int kprsha(const char *fn, unsigned line, const char *label, void *s);
int kpr_ul(int index, int n, const unsigned long ul[n]);

#define kFN	kfn(__func__)
#define kHERE	khere(__func__, __LINE__)
#define kPR(fmt, arg...) xprintk("<2>", fmt, ## arg)
#define kPRs(_x) kprs(__func__, __LINE__, # _x, (_x))
#define kPRp(_x) kprp(__func__, __LINE__, # _x, (void *)(_x))
#define kPRd(_x) kprd(__func__, __LINE__, # _x, (_x))
#define kPRu(_x) kpru(__func__, __LINE__, # _x, (_x))
#define kPRx(_x) kprx(__func__, __LINE__, # _x, (_x))
#define kPRpage(_x) kprpage(__func__, __LINE__, # _x, (_x))
#define kPRsha(_x) kprsha(__func__, __LINE__, # _x, (_x))

#define nPRINT(_z) ({static int np = 0; if (np++ < 10) (_z); })
#define nFN	nPRINT(kFN)
#define nHERE	nPRINT(kHERE)
#define nPRs(_x) nPRINT(kPRs(_x))
#define nPRp(_x) nPRINT(kPRp(_x))
#define nPRd(_x) nPRINT(kPRd(_x))
#define nPRu(_x) nPRINT(kPRu(_x))
#define nPRx(_x) nPRINT(kPRx(_x))

#ifdef __KERNEL__

#define xprintk(L, fmt, arg...)				\
	printk(L "TAYSOM: " "%s<%d>: " fmt "\n",	\
		__FUNCTION__, __LINE__, ## arg)

#define fatal(fmt, arg...) {				\
	printk("<1>TAYSOM:fatal " "%s<%d>: " fmt "\n",	\
		__FUNCTION__, __LINE__, ## arg);	\
	BUG();						\
}

#endif

#ifdef __PJT__

#define HERE printk("<1>TAYSOM|%s<%d>\n", __FUNCTION__, __LINE__);

#define PRs(_x) printk("<1>TAYSOM|%s<%d> %s %s\n", __FUNCTION__, __LINE__, \
			# _x, _x);

#define PRd(_x) printk("<1>TAYSOM|%s<%d> %s %lld\n", __FUNCTION__, __LINE__, \
			# _x, (unsigned long long)(_x));

#define PRp(_x) printk("<1>TAYSOM|%s<%d> %s %p\n", __FUNCTION__, __LINE__, \
			# _x, (void *)(_x));

#define PRx(_x) printk("<1>TAYSOM|%s<%d> %s %llx\n", __FUNCTION__, __LINE__, \
			# _x, (unsigned long long)(_x));

#endif

#endif
