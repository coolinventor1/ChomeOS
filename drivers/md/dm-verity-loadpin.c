// SPDX-License-Identifier: GPL-2.0-only

#include <linux/list.h>
#include <linux/kernel.h>
#include <linux/dm-verity-loadpin.h>

#include "dm.h"
#include "dm-verity.h"

static struct list_head *trusted_root_digests = NULL;

void dm_verity_loadpin_set_trusted_root_digests(struct list_head *digests)
{
	trusted_root_digests = digests;
}

static bool is_trusted_verity_target(struct dm_target *ti)
{
	u8 *root_digest;
	unsigned digest_size;
	struct trusted_root_digest *trd;
	bool trusted = false;

	if (!dm_is_verity_target(ti))
		return false;

	if (dm_verity_get_root_digest(ti, &root_digest, &digest_size))
		return false;

	list_for_each_entry(trd, trusted_root_digests, node) {
		if ((trd->len == digest_size) &&
		    !memcmp(trd->data, root_digest, digest_size)) {
			trusted = true;
			break;
		}
	}

	kfree(root_digest);

	return trusted;
}

bool dm_verity_loadpin_is_md_trusted(struct mapped_device *md)
{
	int srcu_idx;
	struct dm_table *table;
	unsigned int num_targets;
	bool trusted = false;
	int i;

	if (!trusted_root_digests || list_empty(trusted_root_digests))
		return false;

	table = dm_get_live_table(md, &srcu_idx);
	num_targets = dm_table_get_num_targets(table);
	for (i = 0; i < num_targets; i++) {
		struct dm_target *ti = dm_table_get_target(table, i);

		if (is_trusted_verity_target(ti)) {
			trusted = true;
			break;
		}
	}

	dm_put_live_table(md, srcu_idx);

	return trusted;
}
