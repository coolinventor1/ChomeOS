/*
 * "hello world" kernel module
 */

#define pr_fmt(fmt) "test-hello: " fmt

#include <linux/module.h>

static int __init hello_init(void)
{
	pr_info("Hello, world\n");

	return 0;
}

module_init(hello_init);

static void __exit hello_exit(void)
{
	pr_info("Goodbye\n");
}

module_exit(hello_exit);

MODULE_AUTHOR("Kees Cook <keescook@chromium.org>");
MODULE_LICENSE("GPL");
