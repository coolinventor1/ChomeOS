/*
 * Copyright (c) 2011 The Chromium OS Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/moduleparam.h>
#include <linux/i2c.h>
#include <linux/slab.h>
#include <linux/time.h>
#include <linux/mutex.h>
#include <linux/rtmutex.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#define I2C_MONITOR_ROOT_DIR	"i2c_monitor"
#define LAST_DEVICE_PROCNAME	"last"
#define TRAFFIC_DUMP_PROCNAME	"log"
#define MAX_DUMP_LENGTH		15
#define SUCCESS			1
#define FAIL			0
#define MONITOR_CLOCK_CPU	0

static int log_size = 50;
module_param(log_size, int, S_IRUGO);


static DEFINE_RWLOCK(i2cmon_lock);
static LIST_HEAD(i2cmon_proxy_head);
static struct proc_dir_entry *i2cmon_root_dir;

struct i2c_msg_node {
	u64 time;
	struct list_head list;
	int xfer_ret;
	int nmsg;
	struct i2c_msg msgs[];
};

struct i2cmon_proxy {
	struct rt_mutex		lock;
	struct i2c_adapter	*adap;
	struct i2c_algorithm	proxy_algo;
	const struct i2c_algorithm	*adap_algo;
	char			proc_dirname[I2C_NAME_SIZE + 1];
	struct proc_dir_entry	*proc_dir;
	struct proc_dir_entry	*proc_dump_entry;
	struct proc_dir_entry	*proc_last_entry;
	struct list_head	proxy_list;
	size_t			log_count;
	struct list_head	log_head;
};

/* i2c message list */

static size_t i2cmsg_size(struct i2c_msg *msgs, int nmsg)
{
	size_t bytes = 0;

	if ((!msgs) || (nmsg <= 0))
		return 0;

	bytes = nmsg * sizeof(struct i2c_msg);
	while (nmsg--)
		bytes += msgs[nmsg].len;

	return bytes;
}

static struct i2c_msg_node *msglist_create_node(struct i2c_msg *msgs, int nmsg)
{
	size_t bytes;
	struct i2c_msg_node *node;
	u8 *raw_msg_buf;
	int i;

	bytes = i2cmsg_size(msgs, nmsg);
	if (!bytes)
		return NULL;

	bytes += sizeof(struct i2c_msg_node);
	node = kzalloc(bytes, GFP_KERNEL);
	if (!node)
		return NULL;

	node->time = cpu_clock(MONITOR_CLOCK_CPU);
	node->nmsg = nmsg;

	/* clone i2c_msg and data buffer */
	raw_msg_buf = (u8 *)node;
	raw_msg_buf += nmsg * sizeof(struct i2c_msg) +
			sizeof(struct i2c_msg_node);
	for (i = 0; i < nmsg; i++) {
		node->msgs[i] = msgs[i];
		node->msgs[i].buf = raw_msg_buf;
		memcpy(node->msgs[i].buf, msgs[i].buf, msgs[i].len);
		raw_msg_buf += msgs[i].len;
	}

	return node;
}

/* Remove and free all msgs */
static void msglist_removeall(struct i2cmon_proxy *proxy)
{
	struct i2c_msg_node *entry;
	while (!list_empty(&proxy->log_head)) {
		entry = list_first_entry(&proxy->log_head, struct i2c_msg_node,
					list);
		list_del(&entry->list);
		kfree(entry);
	}
	proxy->log_count = 0;
}

/* Append I2C transfer log */
static void msglist_pushback(struct i2cmon_proxy *proxy, struct i2c_msg *msgs,
	int nmsg, int xfer_ret)
{
	struct i2c_msg_node *new_node;
	struct i2c_msg_node *first_node;

	new_node = msglist_create_node(msgs, nmsg);
	if (!new_node)
		return;

	new_node->xfer_ret = xfer_ret;

	rt_mutex_lock(&proxy->lock);
	list_add_tail(&new_node->list, &proxy->log_head);
	proxy->log_count++;
	while (proxy->log_count > log_size) {
		first_node = list_first_entry(&proxy->log_head,
					struct i2c_msg_node, list);
		list_del(&first_node->list);
		kfree(first_node);
		proxy->log_count--;
	}
	rt_mutex_unlock(&proxy->lock);
}

/* I2C proxy master xfer */
static int proxy_xfer(struct i2c_adapter *adap, struct i2c_msg *msgs,
	int num)
{
	int ret;
	struct i2cmon_proxy *proxy;

	if (!(num && msgs))
		return 0;

	proxy = container_of(adap->algo, struct i2cmon_proxy, proxy_algo);

	/* call i2c xfer function directly */
	ret = proxy->adap_algo->master_xfer(adap, msgs, num);
	msglist_pushback(proxy, msgs, num, ret);

	return ret;
}

/* PROCFS */

static void traffic_seq_stop(struct seq_file *seq, void *v)
{
	read_unlock(&i2cmon_lock);
}

static void seq_print_msgs(struct seq_file *seq, u64 time,
			struct i2c_msg *msgs, int nmsg, int success_count)
{
	int byte, len;
	int is_read, success;
	unsigned long time_rem  = do_div(time, 1000000000);
	int msg;

	for (msg = 0; msg < nmsg; msg++, success_count--) {
		is_read = msgs[msg].flags & I2C_M_RD;
		success = (success_count > 0) ? SUCCESS : FAIL;
		seq_printf(seq, "%c %c %04x T[%5lu.%03lu] L[%u] ",
			success ? 'S' : 'f', is_read ? 'R' : 'W',
			msgs[msg].addr, (unsigned long)time, time_rem / 1000000,
			msgs[msg].len);
		len = msgs[msg].len > MAX_DUMP_LENGTH ?
			MAX_DUMP_LENGTH : msgs[msg].len;
		if (is_read && (!success)) {
			seq_printf(seq, "x");
		} else {
			for (byte = 0; byte < len; byte++)
				seq_printf(seq, "%02X ", msgs[msg].buf[byte]);
			if (len < msgs[msg].len)
				seq_printf(seq, "...");
		}
		seq_printf(seq, "\n");
	}
}

static int traffic_dump(struct seq_file *seq, void *offset)
{
	struct i2cmon_proxy *proxy = (struct i2cmon_proxy *)seq->private;
	struct i2c_msg_node *node;

	if (!&proxy->log_count)
		return 0;

	rt_mutex_lock(&proxy->lock);
	list_for_each_entry(node, &proxy->log_head, list) {
		seq_print_msgs(seq, node->time, node->msgs, node->nmsg,
				node->xfer_ret);
	}
	rt_mutex_unlock(&proxy->lock);

	return 0;
}

static int traffic_last(struct seq_file *seq, void *offset)
{
	struct i2cmon_proxy *proxy = (struct i2cmon_proxy *)seq->private;
	struct i2c_msg_node *last_node;

	rt_mutex_lock(&proxy->lock);
	if (!&proxy->log_count || list_empty(&proxy->log_head))
		goto out;

	last_node = list_entry(proxy->log_head.prev, struct i2c_msg_node,
				list);
	seq_print_msgs(seq, last_node->time,
		&last_node->msgs[last_node->nmsg - 1],
		1, (last_node->xfer_ret >= last_node->nmsg) ?
			SUCCESS : FAIL);
out:
	rt_mutex_unlock(&proxy->lock);
	return 0;
}

static int traffic_dump_open(struct inode *inode, struct file *file)
{
	struct seq_file *seq;
	struct proc_dir_entry *proc;
	int res;

	res = single_open(file, traffic_dump, NULL);
	if (!res) {
		/* Recover the pointer buried in proc_dir_entry data */
		seq = (struct seq_file *)file->private_data;
		proc = PDE(inode);
		seq->private = proc->data;
	}

	return res;
}

static int traffic_last_open(struct inode *inode, struct file *file)
{
	struct seq_file *seq;
	struct proc_dir_entry *proc;
	int res;

	res = single_open(file, traffic_last, NULL);
	if (!res) {
		/* Recover the pointer buried in proc_dir_entry data */
		seq = file->private_data;
		proc = PDE(inode);
		seq->private = proc->data;
	}

	return res;
}

static const struct file_operations i2cmon_dump_fops = {
	.owner		= THIS_MODULE,
	.open		= traffic_dump_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.release	= single_release,
};

static const struct file_operations i2cmon_last_fops = {
	.owner		= THIS_MODULE,
	.open		= traffic_last_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.release	= single_release,
};

/*
 * Using legacy i2c_driver primarily to get notifacations
 * when I2C adapters are added or removed. Each adapter gets
 * an i2cmon_proxy hook to export traffic to userspace
 */

static struct i2cmon_proxy *i2cmon_create_proxy(struct i2c_adapter *adap)
{
	struct i2cmon_proxy *proxy;

	proxy = kzalloc(sizeof(struct i2cmon_proxy), GFP_KERNEL);
	if (!proxy)
		return NULL;
	INIT_LIST_HEAD(&proxy->log_head);
	rt_mutex_init(&proxy->lock);
	proxy->adap = adap;

	if (!adap->algo || !adap->algo->master_xfer) {
		printk(KERN_ERR "%s: Can not hook adapter without master_xfer\n",
			__func__);
		goto out_free;
	}
	/* keep original adapter algorithm */
	proxy->adap_algo = adap->algo;
	/* clone it, and modify the master_xfer function */
	memcpy(&proxy->proxy_algo, adap->algo,
		sizeof(struct i2c_algorithm));
	proxy->proxy_algo.master_xfer = proxy_xfer;
	/* assign new algo */
	adap->algo = &proxy->proxy_algo;
	return proxy;
out_free:
	kfree(proxy);
	return NULL;
}

static int i2cmon_attach_adapter(struct i2c_adapter *adap)
{
	struct i2cmon_proxy *proxy;
	int res;

	/* Sanity check */
	if (!adap || adap->algo->master_xfer == proxy_xfer)
		return 0;

	printk(KERN_INFO "Attach %s %d\n", adap->name, adap->nr);

	proxy = i2cmon_create_proxy(adap);
	if (!proxy)
		return -ENOMEM;

	/* Create proc entries */
	snprintf(proxy->proc_dirname, I2C_NAME_SIZE, "%d", adap->nr);
	proxy->proc_dir = proc_mkdir(proxy->proc_dirname, i2cmon_root_dir);
	if (!proxy->proc_dir) {
		printk(KERN_ERR "Create adapter proc dir %s failed\n",
			proxy->proc_dirname);
		res = -ENOENT;
		goto out_free;
	}

	proxy->proc_dump_entry = proc_create_data(TRAFFIC_DUMP_PROCNAME,
				S_IRUGO, proxy->proc_dir, &i2cmon_dump_fops,
				proxy);
	if (!proxy->proc_dump_entry) {
		printk(KERN_ERR "Create proc entry '%s' failed\n",
			TRAFFIC_DUMP_PROCNAME);
		res = -ENOENT;
		goto out_remove_dir;
	}

	proxy->proc_last_entry = proc_create_data(LAST_DEVICE_PROCNAME,
				S_IRUGO, proxy->proc_dir, &i2cmon_last_fops,
				proxy);
	if (!proxy->proc_last_entry) {
		printk(KERN_ERR "Create procy entry '%s' failed\n",
			LAST_DEVICE_PROCNAME);
		res = -ENOENT;
		goto out_remove_entry;
	}

	/* Add to proxy list */
	write_lock(&i2cmon_lock);
	list_add(&proxy->proxy_list, &i2cmon_proxy_head);
	write_unlock(&i2cmon_lock);

	return 0;

out_remove_entry:
	remove_proc_entry(TRAFFIC_DUMP_PROCNAME, i2cmon_root_dir);
out_remove_dir:
	remove_proc_entry(proxy->proc_dirname, i2cmon_root_dir);
out_free:
	kfree(proxy);
	return res;
}

static int i2cmon_detach_adapter(struct i2c_adapter *adap)
{
	struct i2cmon_proxy *proxy;
	struct i2cmon_proxy *entry, *n;

	/* Sanity check */
	if (adap->algo->master_xfer != proxy_xfer)
		return 0;

	printk(KERN_INFO "Detach %s %d\n", adap->name, adap->nr);
	proxy = container_of(adap->algo, struct i2cmon_proxy, proxy_algo);
	if (proxy->adap != adap)
		return 0;

	/* Restore I2C algorithm */
	rt_mutex_lock(&proxy->lock);
	adap->algo = proxy->adap_algo;
	msglist_removeall(proxy);
	rt_mutex_unlock(&proxy->lock);

	/* Remove proc entries */
	remove_proc_entry(LAST_DEVICE_PROCNAME, proxy->proc_dir);
	remove_proc_entry(TRAFFIC_DUMP_PROCNAME, proxy->proc_dir);
	remove_proc_entry(proxy->proc_dirname, i2cmon_root_dir);

	/* Remove from proxy list */
	write_lock(&i2cmon_lock);
	list_for_each_entry_safe(entry, n, &i2cmon_proxy_head, proxy_list) {
		if (entry == proxy) {
			list_del(&proxy->proxy_list);
			break;
		}
	}
	write_unlock(&i2cmon_lock);

	return 0;
}

static struct i2c_driver i2cmon_driver = {
	.driver = {
		.name = "i2c_monitor",
	},
	.attach_adapter = i2cmon_attach_adapter,
	.detach_adapter = i2cmon_detach_adapter,
};

/*
 * module load/unload record keeping
 */

static int __init i2cmon_init(void)
{
	int res;

	printk(KERN_INFO "I2C bus monitor init\n");

	i2cmon_root_dir = proc_mkdir(I2C_MONITOR_ROOT_DIR, NULL);
	if (!i2cmon_root_dir) {
		res = -ENOENT;
		printk(KERN_ERR "Can not create proc dir /proc/"
			I2C_MONITOR_ROOT_DIR "\n");
		goto out_err;
	}

	res = i2c_add_driver(&i2cmon_driver);
	if (res) {
		printk(KERN_ERR "Can not add I2C monitor driver\n");
		goto out_remove_entry;
	}

	return 0;

out_remove_entry:
	remove_proc_entry(I2C_MONITOR_ROOT_DIR, NULL);
out_err:
	printk(KERN_ERR "Driver initialisation failed\n");
	return res;
}
module_init(i2cmon_init);

static void __exit i2cmon_exit(void)
{
	i2c_del_driver(&i2cmon_driver);
	remove_proc_entry(I2C_MONITOR_ROOT_DIR, NULL);
}
module_exit(i2cmon_exit);

MODULE_DESCRIPTION("Chromium OS I2C bus monitor");
MODULE_LICENSE("GPL");

