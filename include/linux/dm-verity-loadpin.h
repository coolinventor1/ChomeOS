/* SPDX-License-Identifier: GPL-2.0 */

#ifndef __LINUX_DM_VERITY_LOADPIN_H
#define __LINUX_DM_VERITY_LOADPIN_H

#include <linux/list.h>

struct mapped_device;

struct trusted_root_digest {
	u8 *data;
	unsigned len;
	struct list_head node;
};

#if IS_ENABLED(CONFIG_SECURITY_LOADPIN) && IS_BUILTIN(CONFIG_DM_VERITY)
void dm_verity_loadpin_set_trusted_root_digests(struct list_head *digests);
bool dm_verity_loadpin_is_md_trusted(struct mapped_device *md);
#else
static inline void dm_verity_loadpin_set_trusted_root_digests(struct list_head *digests) {}
static inline bool dm_verity_loadpin_is_md_trusted(struct mapped_device *md)
{
	return false;
}
#endif

#endif /* __LINUX_DM_LOADPIN_H */
