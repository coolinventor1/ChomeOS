/*
 * CLOCK_BOOTTIME Adjustment Interface Driver
 */

#include <linux/module.h>
//#include <linux/printk.h>
#include <linux/kobject.h>
#include <linux/timekeeping.h>
//#include <linux/sysfs.h>
//#include <linux/init.h>
//#include <linux/fs.h>
//#include <linux/string.h>

static struct kobject *kobj_boottime_adj;

static ssize_t boottime_adj_read(struct kobject *kobj,
				 struct kobj_attribute *attr, char *buf)
{
	printk("boottime_adj_read called\n");
	return 0;
}
static ssize_t boottime_adj_write(struct kobject *kobj,
				  struct kobj_attribute *attr, const char *buf,
				  size_t count)
{
	int error;
	struct timespec64 delta;

	printk("boottime_adj_write called\n");
	error = kstrtoll(buf, 10, &delta.tv_sec);
	if (error) {
		printk("boottime_adj_write: invalid format\n");
		return error;
	}
	delta.tv_nsec = 0;
	error = timekeeping_adjust_boottime(&delta);
	if (error) {
		printk("boottime_adj_write: failed\n");
		return error;
	}
	printk("boottime_adj_write: adjusted %+lld\n", delta.tv_sec);
	return count;
}

static struct kobj_attribute boottime_adj_attr =
	__ATTR(boottime_adj, 0600, boottime_adj_read, boottime_adj_write);

static int __init boottime_adj_init(void)
{
	int error;

	printk("boottime_adj module init\n");
	error = sysfs_create_file(kernel_kobj, &boottime_adj_attr.attr);
	if (error) {
		printk("boottime_adj failed to init\n");
		return error;
	}
	return 0;
}
static void __exit boottime_adj_cleanup(void)
{
	printk("boottime_adj module cleanup\n");
	kobject_put(kobj_boottime_adj);
	return;
}

module_init(boottime_adj_init);
module_exit(boottime_adj_cleanup);
MODULE_LICENSE("GPL");
