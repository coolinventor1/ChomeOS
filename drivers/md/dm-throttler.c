/*
 * Copyright (C) 2001-2003 Sistina Software (UK) Limited.
 *
 * This file is released under the GPL.
 */

#include "dm.h"
#include "dm-core.h"
#include <linux/module.h>
#include <linux/init.h>
#include <linux/blkdev.h>
#include <linux/bio.h>
#include <linux/slab.h>
#include <linux/device-mapper.h>

#define DM_MSG_PREFIX "throttler"

/* Throttling is performed over 100ms slice and after that slice is renewed */
static unsigned long throttler_slice = HZ/10;	/* 100 ms */

static struct workqueue_struct *kthrottlerd_workqueue;

struct throttler_c {
	struct dm_dev *dev;
	sector_t start;

	struct request_queue *queue;

	/*
	 * Dispatch time in jiffies. This is the estimated time when IO
	 * will unthrottle and is ready to dispatch more bio.
	 */
	unsigned long disptime;

	/* Two lists for READ and WRITE */
	struct bio_list bio_lists[2];

	/* Number of queued bios on READ and WRITE lists */
	unsigned int nr_queued[2];

	/* bytes per second rate limits */
	uint64_t bps[2];

	/* IOPS limits */
	unsigned int iops[2];

	/* Number of bytes disptached in current slice */
	uint64_t bytes_disp[2];
	/* Number of bio's dispatched in current slice */
	unsigned int io_disp[2];

	/* When did we start a new slice */
	unsigned long slice_start[2];
	unsigned long slice_end[2];

	/* Work for dispatching throttled bios */
	struct delayed_work throttler_work;

	int limits_changed;
};

static int throttler_nr_queued(struct throttler_c *tc)
{
	return tc->nr_queued[READ] + tc->nr_queued[WRITE];
}

static bool throttler_no_throttle(struct throttler_c *tc, bool rw)
{
	if (tc->bps[rw] == -1 && tc->iops[rw] == -1)
		return 1;
	return 0;
}

static inline unsigned int throttler_bio_data_size(struct bio *bio)
{
	if (unlikely(bio_op(bio) == REQ_OP_DISCARD))
		return 512;
	return bio->bi_iter.bi_size;
}

static inline void
throttler_start_new_slice(struct throttler_c *tc, bool rw)
{
	tc->bytes_disp[rw] = 0;
	tc->io_disp[rw] = 0;
	tc->slice_start[rw] = jiffies;
	tc->slice_end[rw] = jiffies + throttler_slice;
}

static inline void throttler_set_slice_end(struct throttler_c *tc,
		bool rw, unsigned long jiffy_end)
{
	tc->slice_end[rw] = roundup(jiffy_end, throttler_slice);
}

static inline void throttler_extend_slice(struct throttler_c *tc,
		bool rw, unsigned long jiffy_end)
{
	tc->slice_end[rw] = roundup(jiffy_end, throttler_slice);
}

/* Determine if previously allocated or extended slice is complete or not */
static bool
throttler_slice_used(struct throttler_c *tc, bool rw)
{
	if (time_in_range(jiffies, tc->slice_start[rw], tc->slice_end[rw]))
		return 0;

	return 1;
}

/* Trim the used slices and adjust slice start accordingly */
static inline void
throttler_trim_slice(struct throttler_c *tc, bool rw)
{
	unsigned long nr_slices, time_elapsed, io_trim;
	u64 bytes_trim, tmp;

	BUG_ON(time_before(tc->slice_end[rw], tc->slice_start[rw]));

	/*
	 * If bps are unlimited (-1), then time slice don't get
	 * renewed. Don't try to trim the slice if slice is used. A new
	 * slice will start when appropriate.
	 */
	if (throttler_slice_used(tc, rw))
		return;

	/*
	 * A bio has been dispatched. Also adjust slice_end. It might happen
	 * that initially cgroup limit was very low resulting in high
	 * slice_end, but later limit was bumped up and bio was dispached
	 * sooner, then we need to reduce slice_end. A high bogus slice_end
	 * is bad because it does not allow new slice to start.
	 */

	throttler_set_slice_end(tc, rw, jiffies + throttler_slice);

	time_elapsed = jiffies - tc->slice_start[rw];

	nr_slices = time_elapsed / throttler_slice;

	if (!nr_slices)
		return;
	tmp = tc->bps[rw] * throttler_slice * nr_slices;
	do_div(tmp, HZ);
	bytes_trim = tmp;

	io_trim = (tc->iops[rw] * throttler_slice * nr_slices)/HZ;

	if (!bytes_trim && !io_trim)
		return;

	if (tc->bytes_disp[rw] >= bytes_trim)
		tc->bytes_disp[rw] -= bytes_trim;
	else
		tc->bytes_disp[rw] = 0;

	if (tc->io_disp[rw] >= io_trim)
		tc->io_disp[rw] -= io_trim;
	else
		tc->io_disp[rw] = 0;

	tc->slice_start[rw] += nr_slices * throttler_slice;
}

static bool throttler_with_in_iops_limit(struct throttler_c *tc,
		struct bio *bio, unsigned long *wait)
{
	bool rw = bio_data_dir(bio);
	unsigned int io_allowed;
	unsigned long jiffy_elapsed, jiffy_wait, jiffy_elapsed_rnd;
	u64 tmp;

	jiffy_elapsed = jiffy_elapsed_rnd = jiffies - tc->slice_start[rw];

	/* Slice has just started. Consider one slice interval */
	if (!jiffy_elapsed)
		jiffy_elapsed_rnd = throttler_slice;

	jiffy_elapsed_rnd = roundup(jiffy_elapsed_rnd, throttler_slice);

	/*
	 * jiffy_elapsed_rnd should not be a big value as minimum iops can be
	 * 1 then at max jiffy elapsed should be equivalent of 1 second as we
	 * will allow dispatch after 1 second and after that slice should
	 * have been trimmed.
	 */

	tmp = (u64)tc->iops[rw] * jiffy_elapsed_rnd;
	do_div(tmp, HZ);

	if (tmp > UINT_MAX)
		io_allowed = UINT_MAX;
	else
		io_allowed = tmp;

	if (tc->io_disp[rw] + 1 <= io_allowed) {
		if (wait)
			*wait = 0;
		return 1;
	}

	/* Calc approx time to dispatch */
	jiffy_wait = ((tc->io_disp[rw] + 1) * HZ)/tc->iops[rw] + 1;

	if (jiffy_wait > jiffy_elapsed)
		jiffy_wait = jiffy_wait - jiffy_elapsed;
	else
		jiffy_wait = 1;

	if (wait)
		*wait = jiffy_wait;
	return 0;
}

static bool throttler_with_in_bps_limit(struct throttler_c *tc,
		struct bio *bio, unsigned long *wait)
{
	bool rw = bio_data_dir(bio);
	u64 bytes_allowed, extra_bytes, tmp;
	unsigned long jiffy_elapsed, jiffy_wait, jiffy_elapsed_rnd;
	unsigned int bi_size = throttler_bio_data_size(bio);

	jiffy_elapsed = jiffy_elapsed_rnd = jiffies - tc->slice_start[rw];

	/* Slice has just started. Consider one slice interval */
	if (!jiffy_elapsed)
		jiffy_elapsed_rnd = throttler_slice;

	jiffy_elapsed_rnd = roundup(jiffy_elapsed_rnd, throttler_slice);

	tmp = tc->bps[rw] * jiffy_elapsed_rnd;
	do_div(tmp, HZ);
	bytes_allowed = tmp;

	if (tc->bytes_disp[rw] + bi_size <= bytes_allowed) {
		if (wait)
			*wait = 0;
		return 1;
	}

	/* Calc approx time to dispatch */
	extra_bytes = tc->bytes_disp[rw] + bi_size - bytes_allowed;
	jiffy_wait = div64_u64(extra_bytes * HZ, tc->bps[rw]);

	if (!jiffy_wait)
		jiffy_wait = 1;

	/*
	 * This wait time is without taking into consideration the rounding
	 * up we did. Add that time also.
	 */
	jiffy_wait = jiffy_wait + (jiffy_elapsed_rnd - jiffy_elapsed);
	if (wait)
		*wait = jiffy_wait;
	return 0;
}

/*
 * Returns whether one can dispatch a bio or not. Also returns approx number
 * of jiffies to wait before this bio is with-in IO rate and can be dispatched
 */
static bool throttler_may_dispatch(struct throttler_c *tc,
				struct bio *bio, unsigned long *wait)
{
	bool rw = bio_data_dir(bio);
	unsigned long bps_wait = 0, iops_wait = 0, max_wait = 0;

	/*
	 * Currently whole state machine of group depends on first bio
	 * queued in the group bio list. So one should not be calling
	 * this function with a different bio if there are other bios
	 * queued.
	 */
	BUG_ON(tc->nr_queued[rw] && bio != bio_list_peek(&tc->bio_lists[rw]));

	if (throttler_no_throttle(tc, rw)) {
		if (wait)
			*wait = 0;
		return 1;
	}

	/*
	 * If previous slice expired, start a new one otherwise renew/extend
	 * existing slice to make sure it is at least throttler_slice interval
	 * long since now.
	 */
	if (throttler_slice_used(tc, rw))
		throttler_start_new_slice(tc, rw);
	else {
		if (time_before(tc->slice_end[rw], jiffies + throttler_slice))
			throttler_extend_slice(tc, rw, jiffies + throttler_slice);
	}

	if (throttler_with_in_bps_limit(tc, bio, &bps_wait)
	    && throttler_with_in_iops_limit(tc, bio, &iops_wait)) {
		if (wait)
			*wait = 0;
		return 1;
	}

	max_wait = max(bps_wait, iops_wait);

	if (wait)
		*wait = max_wait;

	if (time_before(tc->slice_end[rw], jiffies + max_wait))
		throttler_extend_slice(tc, rw, jiffies + max_wait);

	return 0;
}

static void throttler_charge_bio(struct throttler_c *tc, struct bio *bio)
{
	bool rw = bio_data_dir(bio);
	unsigned int bi_size = throttler_bio_data_size(bio);

	/* Charge the bio to the group */
	tc->bytes_disp[rw] += bi_size;
	tc->io_disp[rw]++;

	throttler_trim_slice(tc, rw);
}

static void throttler_add_bio(struct throttler_c *tc, struct bio *bio)
{
	bool rw = bio_data_dir(bio);

	bio_list_add(&tc->bio_lists[rw], bio);
	tc->nr_queued[rw]++;
}

static void throttler_update_disptime(struct throttler_c *tc)
{
	unsigned long read_wait = -1, write_wait = -1, min_wait = -1, disptime;
	struct bio *bio;

	bio = bio_list_peek(&tc->bio_lists[READ]);
	if (bio)
		throttler_may_dispatch(tc, bio, &read_wait);

	bio = bio_list_peek(&tc->bio_lists[WRITE]);
	if (bio)
		throttler_may_dispatch(tc, bio, &write_wait);

	min_wait = min(read_wait, write_wait);
	disptime = jiffies + min_wait;
	tc->disptime = disptime;
}

static void throttler_dispatch_one_bio(struct throttler_c *tc,
				bool rw, struct bio_list *bl)
{
	struct bio *bio;

	bio = bio_list_pop(&tc->bio_lists[rw]);
	tc->nr_queued[rw]--;

	throttler_charge_bio(tc, bio);
	bio_list_add(bl, bio);
}

static void throttler_check_limits_change(struct throttler_c *tc)
{
	if (!tc->limits_changed)
		return;

	xchg(&tc->limits_changed, false);

	throttler_start_new_slice(tc, READ);
	throttler_start_new_slice(tc, WRITE);
	throttler_update_disptime(tc);
}

static int __throttler_dispatch(struct throttler_c *tc, struct bio_list *bl)
{
	struct bio *bio;
	unsigned int nr_disp = 0;

	if (time_before(jiffies, tc->disptime))
		return nr_disp;

	while ((bio = bio_list_peek(&tc->bio_lists[READ]))
		&& throttler_may_dispatch(tc, bio, NULL)) {

		throttler_dispatch_one_bio(tc, bio_data_dir(bio), bl);
		nr_disp++;
	}

	while ((bio = bio_list_peek(&tc->bio_lists[WRITE]))
		&& throttler_may_dispatch(tc, bio, NULL)) {

		throttler_dispatch_one_bio(tc, bio_data_dir(bio), bl);
		nr_disp++;
	}

	if (throttler_nr_queued(tc))
		throttler_update_disptime(tc);

	return nr_disp;
}

static void throttler_schedule_next_dispatch(struct throttler_c *tc);

static int throttler_dispatch(struct throttler_c *tc)
{
	unsigned int nr_disp = 0;
	struct bio_list bio_list_on_stack;
	struct bio *bio;
	struct blk_plug plug;

	spin_lock_irq(&tc->queue->queue_lock);

	throttler_check_limits_change(tc);

	if (!throttler_nr_queued(tc))
		goto unlock;

	bio_list_init(&bio_list_on_stack);

	nr_disp = __throttler_dispatch(tc, &bio_list_on_stack);

	throttler_schedule_next_dispatch(tc);

unlock:
	spin_unlock_irq(&tc->queue->queue_lock);

	if (nr_disp) {
		blk_start_plug(&plug);
		while ((bio = bio_list_pop(&bio_list_on_stack)))
			submit_bio(bio);
		blk_finish_plug(&plug);
	}
	return nr_disp;
}

static void
throttler_schedule_delayed_work(struct throttler_c *tc, unsigned long delay)
{
	struct delayed_work *dwork = &tc->throttler_work;

	/* schedule work if limits changed even if no bio is queued */
	if (throttler_nr_queued(tc) || tc->limits_changed)
		mod_delayed_work(kthrottlerd_workqueue, dwork, delay);
}

static void throttler_schedule_next_dispatch(struct throttler_c *tc)
{
	/*
	 * If there are more bios pending, schedule more work.
	 */
	if (tc->nr_queued[READ] == 0 && tc->nr_queued[WRITE] == 0)
		return;

	if (time_before_eq(tc->disptime, jiffies))
		throttler_schedule_delayed_work(tc, 0);
	else
		throttler_schedule_delayed_work(tc, (tc->disptime - jiffies));
}

void throttler_work(struct work_struct *work)
{
	struct throttler_c *tc = container_of(work, struct throttler_c,
					throttler_work.work);
	throttler_dispatch(tc);
}

/*
static void throttler_set_limits(struct throttler_c *tc)
{
	// XXX Actually set limits
	xchg(&tc->limits_changed, true);
	throttler_schedule_delayed_work(tc, 0);
}
*/

static void throttler_shutdown_wq(struct throttler_c *tc)
{
	cancel_delayed_work_sync(&tc->throttler_work);
}

static int throttler_maybe_throttle(struct throttler_c *tc, struct bio *bio)
{
	bool rw = bio_data_dir(bio);
	bool update_disptime = true;
	int ret = DM_MAPIO_REMAPPED;

	if (throttler_no_throttle(tc, rw))
		return DM_MAPIO_REMAPPED;

	spin_lock_irq(&tc->queue->queue_lock);

	if (tc->nr_queued[rw]) {
		/*
		 * There is already another bio queued. No need to update
		 * dispatch time.
		 */
		update_disptime = false;
		goto queue_bio;
	}

	/* Bio is with-in rate limit of group */
	if (throttler_may_dispatch(tc, bio, NULL)) {
		throttler_charge_bio(tc, bio);
		goto unlock;
	}

queue_bio:
	throttler_add_bio(tc, bio);
	ret = DM_MAPIO_SUBMITTED;

	if (update_disptime) {
		throttler_update_disptime(tc);
		throttler_schedule_next_dispatch(tc);
	}

unlock:
	spin_unlock_irq(&tc->queue->queue_lock);

	return ret;
}

void throttler_drain(struct throttler_c *tc)
{
	struct bio *bio;
	struct bio_list bl;

	spin_lock_irq(&tc->queue->queue_lock);

	bio_list_init(&bl);

	while ((bio = bio_list_peek(&tc->bio_lists[READ])))
		throttler_dispatch_one_bio(tc, bio_data_dir(bio), &bl);

	while ((bio = bio_list_peek(&tc->bio_lists[WRITE])))
		throttler_dispatch_one_bio(tc, bio_data_dir(bio), &bl);

	spin_unlock_irq(&tc->queue->queue_lock);

	while ((bio = bio_list_pop(&bl)))
		submit_bio(bio);

}

/*
 * Construct a throttler mapping:
 * <dev_path> <offset> <read_iops> <write_iops> <read_bps> <write_bps>
 */
static int throttler_ctr(struct dm_target *ti, unsigned int argc, char **argv)
{
	struct throttler_c *tc;
	unsigned long long tmp;
	long long stmp;
	char dummy;
	int ret;

	if (argc != 2) {
		ti->error = "Invalid argument count";
		return -EINVAL;
	}

	tc = kmalloc(sizeof(*tc), GFP_KERNEL);
	if (tc == NULL) {
		ti->error = "Cannot allocate throttler context";
		return -ENOMEM;
	}

	ret = -EINVAL;
	if (sscanf(argv[1], "%llu%c", &tmp, &dummy) != 1 || tmp != (sector_t)tmp) {
		ti->error = "Invalid device sector";
		goto bad;
	}
	tc->start = tmp;

	ret = dm_get_device(ti, argv[0], dm_table_get_mode(ti->table), &tc->dev);
	if (ret) {
		ti->error = "Device lookup failed";
		goto bad;
	}

	if (sscanf(argv[2], "%lld%c", &stmp, &dummy) != 1) {
		ti->error = "Invalid read iops limit";
		goto bad;
	}
	tc->iops[READ] = stmp;

	if (sscanf(argv[3], "%lld%c", &stmp, &dummy) != 1) {
		ti->error = "Invalid write iops limit";
		goto bad;
	}
	tc->iops[WRITE] = stmp;

	if (sscanf(argv[4], "%lld%c", &stmp, &dummy) != 1) {
		ti->error = "Invalid read bytes limit";
		goto bad;
	}
	tc->bps[READ] = stmp;

	if (sscanf(argv[5], "%lld%c", &stmp, &dummy) != 1) {
		ti->error = "Invalid write bytes limit";
		goto bad;
	}
	tc->bps[WRITE] = stmp;

	bio_list_init(&tc->bio_lists[READ]);
	bio_list_init(&tc->bio_lists[WRITE]);
	tc->limits_changed = false;
	tc->queue = ti->table->md->queue;
	INIT_DELAYED_WORK(&tc->throttler_work, throttler_work);

	ti->num_flush_bios = 1;
	ti->num_discard_bios = 1;
	ti->num_secure_erase_bios = 1;
	ti->num_write_same_bios = 1;
	ti->num_write_zeroes_bios = 1;
	ti->private = tc;
	return 0;

bad:
	kfree(tc);
	return ret;
}

static void throttler_dtr(struct dm_target *ti)
{
	struct throttler_c *tc = (struct throttler_c *) ti->private;

	throttler_drain(tc);
	throttler_shutdown_wq(tc);
	dm_put_device(ti, tc->dev);
	kfree(tc);
}

static int throttler_map(struct dm_target *ti, struct bio *bio)
{
	struct throttler_c *tc = ti->private;

	bio_set_dev(bio, tc->dev->bdev);
	if (bio_sectors(bio)) {
		sector_t offset = dm_target_offset(ti, bio->bi_iter.bi_sector);

		bio->bi_iter.bi_sector = tc->start + offset;
	}

	return throttler_maybe_throttle(tc, bio);
}

static void throttler_status(struct dm_target *ti, status_type_t type,
			  unsigned int status_flags, char *result, unsigned int maxlen)
{
	struct throttler_c *tc = (struct throttler_c *) ti->private;
	size_t sz = 0;

	switch (type) {
	case STATUSTYPE_INFO:
		result[0] = '\0';
		break;

	case STATUSTYPE_TABLE:
		snprintf(result, maxlen, "%s %llu", tc->dev->name,
				(unsigned long long)tc->start);
		break;
	case STATUSTYPE_IMA:
		DMEMIT_TARGET_NAME_VERSION(ti->type);
		DMEMIT(",device_name=%s,start=%llu;", tc->dev->name,
		       (unsigned long long)tc->start);
		break;
	}
}

static int throttler_prepare_ioctl(struct dm_target *ti, struct block_device **bdev)
{
	struct throttler_c *tc = (struct throttler_c *) ti->private;
	struct dm_dev *dev = tc->dev;

	*bdev = dev->bdev;

	/*
	 * Only pass ioctls through if the device sizes match exactly.
	 */
	if (tc->start ||
	    ti->len != i_size_read(dev->bdev->bd_inode) >> SECTOR_SHIFT)
		return 1;
	return 0;
}

static int throttler_iterate_devices(struct dm_target *ti,
				  iterate_devices_callout_fn fn, void *data)
{
	struct throttler_c *tc = ti->private;

	return fn(ti, tc->dev, tc->start, ti->len, data);
}

static struct target_type throttler_target = {
	.name   = "throttler",
	.version = {1, 0, 0},
	//.features = DM_TARGET_NOWAIT,
	.module = THIS_MODULE,
	.ctr    = throttler_ctr,
	.dtr    = throttler_dtr,
	.map    = throttler_map,
	.status = throttler_status,
	.prepare_ioctl = throttler_prepare_ioctl,
	.iterate_devices = throttler_iterate_devices,
};

int __init dm_throttler_init(void)
{
	int r = dm_register_target(&throttler_target);

	if (r < 0)
		DMERR("register failed %d", r);

	kthrottlerd_workqueue = alloc_workqueue("kthrottlerd", WQ_MEM_RECLAIM, 0);
	if (!kthrottlerd_workqueue)
		panic("Failed to create kthrottlerd\n");

	return r;
}

void dm_throttler_exit(void)
{
	dm_unregister_target(&throttler_target);
}
