/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef	_ASM_X86_MKTME_H
#define	_ASM_X86_MKTME_H

#include <linux/cpufeature.h>
#include <linux/types.h>
#include <asm/pgtable_types.h>

#ifdef CONFIG_X86_MKTME
extern int __mktme_nr_keyids;
extern int mktme_nr_keyids(void);
extern int __mktme_keyid_shift;
extern int mktme_keyid_shift(void);
extern phys_addr_t __mktme_keyid_mask;
extern phys_addr_t mktme_keyid_mask(void);
extern unsigned int mktme_algs;
extern unsigned int tme_policy;
extern bool no_hmat;
#define MSR_IA32_TME_ACTIVATE           0x982

/* Helpers to access TME_ACTIVATE MSR */
#define TME_ACTIVATE_LOCKED(x)          (x & 0x1)
#define TME_ACTIVATE_ENABLED(x)         (x & 0x2)

#define TME_BYPASS_POLICY(x)            ((x >> 31) & 0x1)

#define TME_ACTIVATE_POLICY(x)          ((x >> 4) & 0xf)        /* Bits 7:4 */
#define TME_ACTIVATE_POLICY_AES_XTS_128 0
#define TME_ACTIVATE_POLICY_AES_XTS_256 1

#define TME_ACTIVATE_KEYID_BITS(x)      ((x >> 32) & 0xf)       /* Bits 35:32 */

#define TME_ACTIVATE_CRYPTO_ALGS(x)     ((x >> 48) & 0xffff)    /* Bits 63:48 */
#define TME_ACTIVATE_CRYPTO_AES_XTS_128 1
#define TME_ACTIVATE_CRYPTO_AES_XTS_256 4
#else
#define mktme_nr_keyids()      0
#define mktme_keyid_shift()    0
#define mktme_keyid_mask()     ((phys_addr_t)0)
#endif

/* Extract and return the keyid encoded in a pgprot */
static inline int pgprot_keyid(pgprot_t prot)
{
	if (!cpu_feature_enabled(X86_FEATURE_MKTME))
		return 0;

	return (pgprot_val(prot) & mktme_keyid_mask()) >> mktme_keyid_shift();
}

/* Apply keyid to prot. Return the updated prot. */
static inline pgprot_t pgprot_encrypt_keyid(pgprot_t prot, int keyid)
{
	pgprotval_t protval;

	if (!cpu_feature_enabled(X86_FEATURE_MKTME))
		return prot;

	protval = pgprot_val(prot) & ~mktme_keyid_mask();
	protval |= (unsigned long)keyid << mktme_keyid_shift();
	return __pgprot(protval);
}

/* Apply keyid of enc_prot to prot. Return the updated prot. */
static inline pgprot_t pgprot_encrypt_pgprot(pgprot_t prot, pgprot_t enc_prot)
{
	unsigned long keyid;

	if (!cpu_feature_enabled(X86_FEATURE_MKTME))
		return prot;

	keyid = pgprot_keyid(enc_prot);
	return pgprot_encrypt_keyid(prot, keyid);
}

#endif
