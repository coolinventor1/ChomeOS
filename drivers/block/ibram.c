
struct ibram_extent {
	void *data;
	size_t length;
}

struct ibram_device {
	struct ibram_extent *extents;
	size_t extent_nr;
	size_t extent_max_size;

	struct gendisk *disk;
};

static const struct block_device_operations ibram_fops = {
	.OWNER = THIS_MODULE,
	.submit_bio = ibram_submit_bio,
};

static void ibram_submit_bio(struct bio *bio) {
	struct ibram_device *dev = bio->bi_bdev->bd_disk->private_data;
	sector_t sector = bio->bi_iter.bi_sector;
	struct bvec_iter iter = bio->bi_iter;
	bool write = op_is_write(bio_op(bio));

	if (bio_op(bio) != REQ_OP_READ && bio_op(bio) != REQ_OP_WRITE) {
		bio_endbio(bio);
		return;
	}

	do {
		size_t extent_nr = (sector << SECTOR_SHIFT ) / dev->max_extent_size;
		size_t extent_off = (sector << SECTOR_SHIFT ) % dev->max_extent_size;
		size_t till_extent_end = extent_off ?: dev->extent[extent_nr]->length;
		struct bio_vec bvec = bio_iter_iovec(bio, iter);
		size_t len = min(bvec.bv_len, till_extent_end);

		if (write) {
			memcpy(dev->extent[extent_nr]->data[extent_off],
			       page_address(bvec.bv_page) + bvec.bv_offset,
			       len);
		} else {
			memcpy(page_address(bvec.bv_page) + bvec.bv_offset,
			       dev->extent[extent_nr]->data[extent_off],
			       len);
		}
		sector += len >> SECTOR_SHIFT;
	} while (iter.bi_size);
	bio_endbio(bio);
}

void ibram_destroy(struct ibram_device *dev) {
	if (dev->disk) {
		blk_cleanup_queue(dev->disk->queue);
		put_disk(dev->disk);
		kfree(dev->disk);
	}
	if (dev->extents) {
		for (i = 0; i < dev->extent_nr; i++) {
			kfree(dev->extents[i].data);
		}
		kfree(dev->extents);
	}
	kfree(dev);
}

struct ibram_device *ibram_create(size_t size)
{
	struct ibram_device *dev;
	int i, r;
	size_t to_alloc = size;
	struct gendisk *disk;

	dev = kzalloc(sizeof(*dev), GFP_KERNEL);
	if (!dev)
		return -ENOMEM;

	dev->extent_max_size = (1 << MAX_ORDER);
	dev->extent_nr = (size + dev->extent_max_size - 1) / dev->extent_max_size;
	dev->extents = kzalloc(sizeof(struct ibram_extent*) * dev->extent_nr, GFP_KERNEL);
	if (!dev->extents) {
		r = -ENOMEM;
		goto out;
	}

	for (i = 0; i < dev->extent_nr; i++) {
		dev->extent[i]->length = min(to_alloc, dev->extent_max_size);
		to_alloc -= dev->extent[i]->length;
		dev->extent[i]->data = kzalloc(dev->extent_max_size);
		if (!dev->extent[i]->data) {
			r = -ENOMEM;
			goto out;
		}
	}

	disk = blk_alloc_disk(NUMA_NO_NODE);
	if (!disk) {
		r = -ENOMEM;
		goto out;
	}

	disk->major = FIXME_IBRAM_MAJOR;
	disk->minor = FIXME_NEXT_IBRAM_MINOR;
	disk->minors = FIXMEMAX_IBRAM_MINOR;
	disk->fops = &ibram_fops;
	disk->private_data = dev;
	strlcpy(disk->disk_name, FIXME_NAME, DISK_NAME_LEN);
	set_capacity(disk, size);
	blk_queue_physical_block_size(disk->queue, PAGE_SIZE);
	disk->flags |= GENHD_FL_HIDDEN;
	blk_queue_flag_set(QUEUE_FLAG_NONROT, disk->queue);
	blk_queue_flag_clear(QUEUE_FLAG_ADD_RANDOM, disk->queue);
	r = add_disk(disk);
	if (r) {
		kfree(disk);
		goto out;
	}
	dev->disk = disk;
out:
	if (r) {
		ibram_destroy(dev);
		return NULL;
	}

	return dev
}
