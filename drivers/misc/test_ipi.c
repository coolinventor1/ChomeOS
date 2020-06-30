#include <linux/debugfs.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/of_platform.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

#include <linux/remoteproc/mtk_scp.h>

struct mtk_scp *scp;
struct dentry *debugfs;

static int test_ipi_debugfs_open(struct inode *inode, struct file *file)
{
	file->private_data = inode->i_private;
	return 0;
}

static ssize_t test_ipi_debugfs_read(struct file *file, char __user *buf,
				    size_t count, loff_t *pos)
{
	return 0;
}

static ssize_t test_ipi_debugfs_write(struct file *file, const char __user *buf,
				     size_t count, loff_t *pos)
{
	char input[256];
	uint32_t ipi_id;
	struct {
		int32_t id;
	} msg;

	if (count > sizeof(input))
		count = sizeof(input);

	memset(input, 0, sizeof(input));

	if (copy_from_user(input, buf, count)) {
		printk(KERN_ERR "failed to copy_from_user\n", __func__);
		return -EFAULT;
	}

	(void)kstrtouint(input, 16, &ipi_id);

	printk(KERN_ERR "IPI ID=%d\n", ipi_id);

	msg.id = ipi_id;
	scp_ipi_send(scp, ipi_id, &msg, sizeof(msg), 0);

	return count;
}

static const struct file_operations test_ipi_debugfs_ops = {
	.open = test_ipi_debugfs_open,
	.read = test_ipi_debugfs_read,
	.write = test_ipi_debugfs_write,
};

static int test_ipi_probe(struct platform_device *pdev)
{
	scp = scp_get(pdev);
	if (!scp) {
		printk(KERN_ERR "failed to get scp device\n");
		return -ENODEV;
	}

	debugfs = debugfs_create_file("test_ipi", 0666, NULL,
				      NULL, &test_ipi_debugfs_ops);
	if (!debugfs) {
		printk(KERN_ERR "failed to debugfs_create_file\n");
		return -EPERM;
	}

	return 0;
}

static int test_ipi_remove(struct platform_device *pdev)
{
	debugfs_remove(debugfs);

	return 0;
}

static const struct of_device_id test_ipi_of_ids[] = {
	{ .compatible = "mediatek,test-ipi", },
	{}
};
MODULE_DEVICE_TABLE(of, test_ipi_of_ids);

static struct platform_driver test_ipi_driver = {
	.probe = test_ipi_probe,
	.remove = test_ipi_remove,
	.driver = {
		.name = "test_ipi",
		.of_match_table = of_match_ptr(test_ipi_of_ids),
	},
};
module_platform_driver(test_ipi_driver);

MODULE_VERSION("0.0.1");
MODULE_LICENSE("GPL v2");

