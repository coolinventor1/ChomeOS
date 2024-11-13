// SPDX-License-Identifier: GPL-2.0
/*
 * hello_module kernel module
 * A chardev driver as per the Semihalf Linux Training Script
 * Daniel Balint <dbalint@google.com>
 */

#include <linux/kernel.h>
#include <linux/module.h>

static int hello_init(void)
{
	printk(KERN_INFO "Hello, Kernel!\n");

	return 0;
}

static void hello_exit(void)
{
	printk(KERN_INFO "Hello Module exit\n");
}

module_init(hello_init);
module_exit(hello_exit);

MODULE_DESCRIPTION("Hello char device driver for a training exercise");
MODULE_AUTHOR("Daniel Balint <dbalint@google.com>");
MODULE_LICENSE("GPL");


