// SPDX-License-Identifier: GPL-2.0-only

#include <linux/export.h>
#include <asm/mktme.h>

/* Number of KeyIDs available for MKTME as reported by BIOS */
int __ro_after_init __mktme_nr_keyids;
int mktme_nr_keyids(void)
{
	return __mktme_nr_keyids;
}

unsigned int mktme_algs;
unsigned int tme_policy;

/*
 * Create the mask and shift helpers out-of-line
 * and EXPORT for use by IOMMU and KVM modules.
 */

/* Mask to extract KeyID from a physical address */
phys_addr_t __ro_after_init __mktme_keyid_mask;
phys_addr_t mktme_keyid_mask(void)
{
	return __mktme_keyid_mask;
}
EXPORT_SYMBOL_GPL(mktme_keyid_mask);

/* Shift of KeyID within a physical address */
int __ro_after_init __mktme_keyid_shift;
int mktme_keyid_shift(void)
{
	return __mktme_keyid_shift;
}
EXPORT_SYMBOL_GPL(mktme_keyid_shift);
