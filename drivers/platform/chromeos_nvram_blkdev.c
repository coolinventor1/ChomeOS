/*
 *  Copyright (C) 2012 The Chromium OS Authors
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#define pr_fmt(fmt) "chromeos_nvram_blkdev: " fmt

#include <linux/chromeos_platform.h>
#include <linux/ide.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>


#include "chromeos.h"

/* TODO:
 * Do a proper search for the right mmc device to use
 */

#define BLKNV_MAJOR MMC_BLOCK_MAJOR
#define BLKNV_MINOR 0

/* location where the nvram data blends into the sector on the MMC device */
static u16 nv_offset, nv_size;
static u64 nv_lba;

/*
 * Functions to support nvram on block device. The actual device used is minor
 * 0 of MMC device class, the sector to use is as encoded in
 * firmware_shared_data->nvcxt_lba, the nvram buffer in the sector starts at
 * offset nv_offset and takes nv_size bytes.
 */
static void nvram_blkdev_endio(struct bio *bio, int err)
{
	struct completion *c = bio->bi_private;
	bio->bi_private = (void *)err;
	complete(c);
}

static void nvram_blkdev_submit_bio(struct bio *bio, int rq)
{
	DECLARE_COMPLETION_ONSTACK(wait);

	bio->bi_end_io	= nvram_blkdev_endio;
	bio->bi_private = &wait;
	submit_bio(rq, bio);
	wait_for_completion(&wait);
}

static int nvram_blkdev_access(struct page *page, sector_t sector, bool is_read)
{
	struct block_device *bdev;
	struct bio *bio = NULL;
	dev_t mdev;
	fmode_t devmode = is_read ? FMODE_READ : FMODE_WRITE;
	int rq, ret;

	mdev = MKDEV(BLKNV_MAJOR, BLKNV_MINOR);
	bdev = blkdev_get_by_dev(mdev, devmode, NULL);
	if (IS_ERR(bdev)) {
		pr_err("could not open dev=[%d:%d]\n",
		       BLKNV_MAJOR, BLKNV_MINOR);
		ret = -EFAULT;
		goto out;
	}

	/* map the sector to page */
	bio = bio_alloc(GFP_NOIO, 1);
	if (!bio) {
		ret = -ENOMEM;
		goto out;
	}
	bio->bi_bdev	= bdev;
	bio->bi_sector	= sector;
	bio->bi_vcnt	= 1;
	bio->bi_idx	= 0;
	bio->bi_size	= SECTOR_SIZE;
	bio->bi_io_vec[0].bv_page	= page;
	bio->bi_io_vec[0].bv_len	= SECTOR_SIZE;
	bio->bi_io_vec[0].bv_offset	= 0;

	/* submit bio */
	rq = REQ_SYNC | REQ_SOFTBARRIER | REQ_NOIDLE;
	if (!is_read)
		rq |= REQ_WRITE;

	nvram_blkdev_submit_bio(bio, rq);

	/* nvblk_endio passes up any error in bi_private */
	ret = (int)bio->bi_private;
out:
	if (bio)
		bio_put(bio);
	if (!is_read) {
		fsync_bdev(bdev);
		invalidate_bdev(bdev);
	}
	if (bdev)
		blkdev_put(bdev, devmode);
	return ret;
}

/*
 * This function accepts a buffer with exactly nv_size bytes. It reads the
 * appropriate mmc one sector block, extacts the nonvolatile data from there
 * and copies it to the provided buffer.
 */
static int nvram_blkdev_read(u8 *data)
{
	struct page *page;
	char *virtual_addr;
	int ret;

	page = alloc_page(GFP_NOIO);
	if (!page) {
		pr_err("page allocation failed\n");
		return -ENOMEM;
	}

	virtual_addr = page_address(page);
	if (!virtual_addr) {
		pr_err("page not mapped!\n");
		__free_page(page);
		return -EFAULT;
	}

	ret = nvram_blkdev_access(page, nv_lba, 1);
	if (ret)
		goto out;

	memcpy(data, virtual_addr + nv_offset, nv_size);
	ret = nv_size;

out:
	__free_page(page);
	return ret;
}

/*
 * This function accepts a buffer with exactly nv_size bytes. It reads the
 * appropriate mmc one sector block, blends in the new nvram contents and then
 * writes the sector back.
 */
static int nvram_blkdev_write(const u8 *data)
{
	struct page *page;
	char *virtual_addr;
	int ret;

	page = alloc_page(GFP_NOIO);
	if (!page) {
		pr_err("page allocation failed\n");
		return -ENOMEM;
	}

	virtual_addr = page_address(page);
	if (!virtual_addr) {
		pr_err("page not mapped!\n");
		__free_page(page);
		return -EFAULT;
	}

	ret = nvram_blkdev_access(page, nv_lba, 1);
	if (ret)
		goto out;

	/*
	 * Sector has been read, lets blend in nvram data and write the sector
	 * back.
	 */
	memcpy(virtual_addr + nv_offset, data, nv_size);

	ret = nvram_blkdev_access(page, nv_lba, 0);
	if (!ret)
		ret = nv_size;

out:
	__free_page(page);
	return ret;
}

/*
 * Read the nvram buffer contents into the user provided space.
 *
 * returns number of bytes copied, or negative error.
 */
static int chromeos_nvram_blkdev_read(struct device *dev,
		void *nvram, size_t size)
{
	if (!nv_size) {
		pr_err("%s nonvolatile context not configured!\n", __func__);
		return -ENODEV;
	}

	if (size < nv_size) {
		pr_err("not enough room to read nvram (%d < %d)\n",
		       size, nv_size);
		return -ENOSPC;
	}

	return nvram_blkdev_read(nvram);
}

static int chromeos_nvram_blkdev_write(struct device *dev,
		const void *nvram, size_t size)
{
	if (!nv_size) {
		pr_err("%s nonvolatile context not configured!\n", __func__);
		return -ENODEV;
	}

	if (size != nv_size) {
		pr_err("wrong write buffer size (%d != %d)\n", size, nv_size);
		return -ENOSPC;
	}

	return nvram_blkdev_write(nvram);
}

static int __devinit chromeos_nvram_blkdev_probe(struct platform_device *pdev)
{
	return 0;
}

static struct chromeos_nvram_driver chromeos_nvram_blkdev_driver = {
	.read = chromeos_nvram_blkdev_read,
	.write = chromeos_nvram_blkdev_write,
	.pdrv = {
		.probe = chromeos_nvram_blkdev_probe,
		.driver = {
			.name = "chromeos_nvram_blkdev",
		},
	},
};

static int __init _setup_driver(struct device_node *of_node)
{
	const int *prop;
	int len;

	prop = of_get_property(of_node, "nonvolatile-context-offset", &len);
	if (!prop || len != 4) {
		pr_err("missing nonvolatile memory offset\n");
		return -ENODEV;
	}
	nv_offset = be32_to_cpup(prop);

	prop = of_get_property(of_node, "nonvolatile-context-size", &len);
	if (!prop || len != 4) {
		pr_err("missing size of nonvolatile memory\n");
		return -ENODEV;
	}
	nv_size = be32_to_cpup(prop);

	if ((nv_offset + nv_size > SECTOR_SIZE) ||
	    (nv_size > MAX_NVRAM_BUFFER_SIZE)) {
		/* nvram block won't fit into a sector */
		pr_err("bad nvram location: %d:%d!\n", nv_offset, nv_size);
		return -EINVAL;
	}

	prop = of_get_property(of_node, "nonvolatile-context-lba", &len);
	if (!prop) {
		pr_err("missing nvcontext lba\n");
		return -ENODEV;
	}
	switch (len) {
	case 4:
		nv_lba = be32_to_cpup(prop);
		break;
	case 8:
		nv_lba = be64_to_cpup((const __be64 *)prop);
		break;
	default:
		pr_err("invalid nvcontext lba\n");
		return -EINVAL;
	}

	/* XXXOJN FIXME: There should be a search for the right block device to
	 * use for volatile storage here, not just assume mmcblk0. This should
	 * include comparing the cached context passed in through a property.
	 */

	return 0;
}

static int __init chromeos_nvram_blkdev_init(void)
{
	struct platform_device *pdev = NULL;
	struct device_node *of_node;
	const char *prop;
	int err, len;

	of_node = of_find_compatible_node(NULL, NULL, "chromeos-firmware");
	if (!of_node) {
		pr_err("couldn't find chromeos-firmware device node\n");
		return -ENODEV;
	}

	/*
	 * Use blkdev nvram driver only if the property is missing (this
	 * indicates that system has older firmware) or the property equals
	 * to "disk".
	 */
	prop = of_get_property(of_node, "nonvolatile-context-storage", &len);
	if (!prop || !strcmp(prop, "disk")) {
		err = _setup_driver(of_node);
		if (err) {
			pr_debug("couldn't set up driver");
			goto unwind_of_node;
		}

		/*
		 * It is safe to use chromeos_nvram_class here as it has been
		 * initialized in subsys_initcall, which predates module_init.
		 */
		pdev = platform_device_alloc("chromeos_nvram_blkdev", -1);
		if (!pdev) {
			err = -ENOMEM;
			goto unwind_of_node;
		}
		pdev->dev.class = &chromeos_nvram_class;
		err = platform_device_add(pdev);
		if (err)
			goto unwind_device;
	}

	err = platform_driver_register(&chromeos_nvram_blkdev_driver.pdrv);
	if (err) {
		pr_debug("couldn't register driver");
		goto unwind_device;
	}

	of_node_put(of_node);
	return 0;

unwind_device:
	if (pdev)
		platform_device_put(pdev);
unwind_of_node:
	of_node_put(of_node);
	return err;
}

static void __exit chromeos_nvram_blkdev_exit(void)
{
	platform_driver_unregister(&chromeos_nvram_blkdev_driver.pdrv);
}

module_init(chromeos_nvram_blkdev_init);
module_exit(chromeos_nvram_blkdev_exit);

MODULE_DESCRIPTION("ChromeOS NVRAM block device driver");
MODULE_AUTHOR("Che-Liang Chiou <clchiou@chromium.org>");
MODULE_LICENSE("GPL");
