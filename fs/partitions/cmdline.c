/*
 * fs/partitions/cmdline.c
 *
 * Copyright (C) 2010 Google, Inc.
 * Author: Colin Cross <ccross@android.com>
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

/*#define DEBUG 1*/

#include <linux/init.h>
#include <linux/fs.h>
#include <linux/blkdev.h>
#include <linux/slab.h>

#include "check.h"
#include "cmdline.h"
#include "efi.h"

/*
 * Many architectures don't like unaligned accesses, while
 * the nr_sects and start_sect partition table entries are
 * at a 2 (mod 4) address.
 */
#include <asm/unaligned.h>

static inline sector_t nr_sects(struct partition *p)
{
	return (sector_t)get_unaligned_le32(&p->nr_sects);
}

static inline sector_t start_sect(struct partition *p)
{
	return (sector_t)get_unaligned_le32(&p->start_sect);
}

static char *cmdline;
static int cmdline_parsed;
static struct part_device *cmdline_device;

struct part {
	char *name;
	unsigned long from;
	unsigned long size;
	unsigned long sector_size;
	struct part *next_part;
};

struct part_device {
	char *name;
	struct part *first_part;
	struct part_device *next_device;
};


/* Passed a string like:
 * system:3600:10000:800
 */
static struct part *parse_partition(char *s, int alloc_size, void **alloc)
{
	char *p;
	struct part *this_part;
	pr_debug("%s: '%s', %d, %p\n", __func__, s, alloc_size, alloc);

	if (*alloc == NULL)
		*alloc = kzalloc(alloc_size, GFP_KERNEL);

	this_part = *alloc;
	*alloc += sizeof(*this_part);

	/* Name */
	p = strchr(s, ':');
	if (!p)
		return this_part;
	*p = 0;
	this_part->name = s;

	/* From */
	s = p+1;
	p = strchr(s, ':');
	if (!p)
		return this_part;
	*p = 0;
	if (strict_strtoul(s, 16, &this_part->from) < 0)
		return this_part;

	/* Size */
	s = p+1;
	p = strchr(s, ':');
	if (!p)
		return this_part;
	*p = 0;
	if (strict_strtoul(s, 16, &this_part->size) < 0)
		return this_part;

	/* Sector size */
	s = p+1;
	if (strict_strtoul(s, 16, &this_part->sector_size) < 0)
		return this_part;
	pr_debug("%s: Found %s %lu %lu %lu\n", __func__, this_part->name,
		this_part->from, this_part->size, this_part->sector_size);
	return this_part;
}

/* Passed a string like:
 * system:3600:10000:800,cache:13600:4000:800,userdata:17600:80000:800
 * Could be an empty string
 */
static struct part *parse_partition_list(char *s, int alloc_size, void **alloc)
{
	char *p;
	struct part *this_part;
	struct part *next_part = NULL;
	pr_debug("%s: '%s', %d, %p\n", __func__, s, alloc_size, alloc);

	alloc_size += sizeof(struct part);
	p = strchr(s, ',');
	if (p) {
		*p = 0;
		next_part = parse_partition_list(p+1, alloc_size, alloc);
		if (!next_part)
			BUG();
	}
	this_part = parse_partition(s, alloc_size, alloc);
	this_part->next_part = next_part;
	return this_part;
}
/* Passed a string like:
 * sdhci.0=system:3600:10000:800,cache:13600:4000:800,userdata:17600:80000:800
 */
static struct part_device *parse_device(char *s, int alloc_size, void **alloc)
{
	struct part *part;
	struct part_device *device = NULL;
	char *p;

	pr_debug("%s: '%s', %d, %p\n", __func__, s, alloc_size, alloc);
	p = strchr(s, '=');
	if (p) {
		*p = 0;
		alloc_size += sizeof(struct part_device);
		p++;
	} else {
		p = s;
	}
	part = parse_partition_list(p, alloc_size, alloc);
	if (part) {
		device = *alloc;
		*alloc += sizeof(struct part_device);
		device->name = s;
		device->first_part = part;
	}
	return device;
}


static void parse_cmdline(void)
{
	char *s = cmdline;
	void *alloc = 0;
	if (cmdline_parsed)
		return;
	if (!s)
		return;
	cmdline_device = parse_device(s, 0, &alloc);
	cmdline_parsed = 1;
}


int copy_partitions_to_state(struct part_device *device,
	struct parsed_partitions *state, unsigned int ssz)
{
	int i = 0;
	struct part *part = device->first_part;
	while (part) {
		sector_t from = part->from * (part->sector_size / ssz);
		sector_t size = part->size * (part->sector_size / ssz);
		put_partition(state, i+1, from, size);
		i++;
		part = part->next_part;
	}
	return i;
}

int cmdline_partition(struct parsed_partitions *state)
{
	struct block_device *bdev = state->bdev;
	unsigned int lsz = bdev_logical_block_size(bdev);
	unsigned int cfactor;
	unsigned int mbrlba;
	struct part *cmdpart;
	struct partition *p;
	unsigned char *data;
	Sector sect;
	int slot;

	/* 1. Parse cmdline, and get MBR offset.
	 */
	parse_cmdline();
	pr_debug("%s: %s\n", __func__, dev_name(disk_to_dev(bdev->bd_disk)));

	if (!cmdline_device)
		return 0;

	/* 2. Read in the MBR, and validate.
	 */
	cmdpart = cmdline_device->first_part;
	while (cmdpart) {
		if (!strncmp(cmdpart->name, "mbr", 3)) {
			cfactor = cmdpart->sector_size / lsz;
			mbrlba = cmdpart->from * cfactor;
			goto found;
		}
		cmdpart = cmdpart->next_part;
	}
	return 0;

found:
	data = read_part_sector(state, mbrlba, &sect);
	if (!data)
		return 0;
	if ((data[510] != 0x55) || (data[511] != 0xaa))
		return 0;

	/* 3. Handle Primary partitions.
	 */
	p = (struct partition *)(data + 0x1be);
	state->next = 5;
	for (slot = 1; slot <= 4; slot++, p++) {
		/* start = 512 byte block off set from mbr.
		 * size  = number of 512 byte blocks.
		 */
		sector_t start = mbrlba + start_sect(p);
		sector_t size = nr_sects(p);
		if (!size)
			continue;
		put_partition(state, slot, start, size);
	}

	/* 4. FIXME: Handle Extended partitions.
	 */

	return 1;
}


static int __init cmdline_partition_setup(char *s)
{
	cmdline = s;
	return 1;
}

__setup("tegrapart=", cmdline_partition_setup);


