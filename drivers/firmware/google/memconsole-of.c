/*
 * memconsole-of.c
 *
 * Open Firmware / device tree specific parts of the memory based BIOS console.
 *
 * Copyright 2014 Google Inc.
 */

#include <linux/kernel.h>
#include <linux/of_address.h>
#include <linux/module.h>

#include "memconsole.h"

#define CB_TAG_CBMEM_CONSOLE	0x17

struct coreboot_table_header {
	char signature[4];
	u32 header_bytes;
	u32 header_checksum;
	u32 table_bytes;
	u32 table_checksum;
	u32 table_entries;
};

struct coreboot_table_entry {
	u32 tag;
	u32 size;
	u64 physaddr;
};

/*
 * This function parses the coreboot table for an entry that contains the base
 * address of the firmware console. The coreboot table consists of a header
 * directly followed by a number of small, variable-sized entries, which each
 * contain an identifying tag and their length as the first two fields.
 */
bool memconsole_find(void)
{
	bool ret = false;
	struct device_node *coreboot_node;
	struct coreboot_table_header __iomem header, *ptr_header;
	struct coreboot_table_entry __iomem entry, *ptr_entry;
	int i;

	coreboot_node = of_find_compatible_node(NULL, NULL, "coreboot");
	if (!coreboot_node)
		return false;

	ptr_header = of_iomap(coreboot_node, 0);
	if (!ptr_header)
		goto out_node;

	memcpy_fromio(&header, ptr_header, sizeof(header));

	if (strncmp(header.signature, "LBIO", sizeof(header.signature))) {
		pr_warn("memconsole: coreboot table missing or corrupt!\n");
		goto out_unmap;
	}

	ptr_entry = (void *)ptr_header + header.header_bytes;

	for (i = 0; i < header.table_entries; i++) {
		memcpy_fromio(&entry, ptr_entry, sizeof(entry));

		if (entry.tag == CB_TAG_CBMEM_CONSOLE) {
			ret = memconsole_coreboot_init(entry.physaddr);
			break;
		}

		ptr_entry = (void *)ptr_entry + entry.size;
	}

out_unmap:
	iounmap(ptr_header);
out_node:
	of_node_put(coreboot_node);
	return ret;
}

static struct of_device_id memconsole_of_table[] __initdata = {
	{ .compatible = "simple-bus" },
	{}
};

MODULE_DEVICE_TABLE(of, memconsole_of_table);

static int __init memconsole_init(void)
{
	if (!memconsole_find())
		return -ENODEV;

	return memconsole_add_bin_file();
}

static void __exit memconsole_exit(void)
{
	memconsole_coreboot_exit();
}

module_init(memconsole_init);
module_exit(memconsole_exit);

MODULE_AUTHOR("Google, Inc.");
MODULE_LICENSE("GPL");
