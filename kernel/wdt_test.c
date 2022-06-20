#include <linux/debugfs.h>
#include <linux/delay.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/module.h>
#include <linux/random.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>

static uint64_t wdt_test_timer_count;
static uint64_t wdt_test_starter_count;
static uint64_t wdt_test_canceller_count;
static struct hrtimer wdt_test_timer;

spinlock_t lock;


static enum hrtimer_restart wdt_test_timer_func(struct hrtimer *timer)
{
	++wdt_test_timer_count;
	udelay(500 + get_random_u32() % 500);
	return HRTIMER_NORESTART;
}

static int wdt_test_starter(void *data)
{
	unsigned int d;

	while (1) {
		d = get_random_u32();

		if (!hrtimer_active(&wdt_test_timer)) {
			hrtimer_start(&wdt_test_timer, ktime_set(0, d / 10),
				      HRTIMER_MODE_REL);
			++wdt_test_starter_count;
		}

		usleep_range(5000, 10000);
	}

	return 0;
}

static int wdt_test_canceller(void *data)
{
	while (1) {
		hrtimer_cancel(&wdt_test_timer);
		++wdt_test_canceller_count;

		usleep_range(5000, 10000);
	}

	return 0;
}

static int wdt_test_open(struct inode *inode, struct file *file)
{
	return 0;
}

static ssize_t wdt_test_write(struct file *file, const char __user *buf,
			      size_t count, loff_t *offset)
{
	char input[1024], *tmp = input;
	char *c1, *c2;
	unsigned int i1, i2;
	struct task_struct *starter, *canceller;
	unsigned long flags;

	spin_lock_irqsave(&lock, flags);
	while (1) {
		smp_mb();
	}

	if (count >= ARRAY_SIZE(input))
		count = ARRAY_SIZE(input) - 1;

	(void)copy_from_user(input, buf, count);
	input[count] = 0;
	c1 = strsep(&tmp, " \t");
	c2 = strsep(&tmp, " \t");

	if (!c1 || !c2)
		goto exit;

	(void)kstrtouint(c1, 10, &i1);
	(void)kstrtouint(c2, 10, &i2);

	starter = kthread_create_on_cpu(wdt_test_starter, NULL,
					i1, "wdt_test_starter");
	canceller = kthread_create_on_cpu(wdt_test_canceller, NULL,
					  i2, "wdt_test_canceller");

	wake_up_process(starter);
	wake_up_process(canceller);

exit:
	return count;
}

static ssize_t wdt_test_read(struct file *file, char __user *buf,
			     size_t count, loff_t *pos)
{
	char output[1024];
	int n = 0;

	n += scnprintf(output + n, ARRAY_SIZE(output) - n,
		       "wdt_test_timer_count=%llu\n", wdt_test_timer_count);
	n += scnprintf(output + n, ARRAY_SIZE(output) - n,
		       "wdt_test_starter_count=%llu\n", wdt_test_starter_count);
	n += scnprintf(output + n, ARRAY_SIZE(output) - n,
		       "wdt_test_canceller_count=%llu\n",
		       wdt_test_canceller_count);
	return simple_read_from_buffer(buf, count, pos, output, n);
}

static const struct file_operations wdt_test_fops = {
	.open = wdt_test_open,
	.write = wdt_test_write,
	.read = wdt_test_read,
};

static int __init  wdt_test_init(void)
{
	hrtimer_init(&wdt_test_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
	wdt_test_timer.function = wdt_test_timer_func;
	spin_lock_init(&lock);

	debugfs_create_file("wdt_test", 0644, NULL, NULL, &wdt_test_fops);
	return 0;
}

module_init(wdt_test_init);
