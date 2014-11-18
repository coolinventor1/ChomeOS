#include <linux/fs.h>
#include <linux/debugfs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>

#include <linux/of.h>
#include <linux/of_device.h>

#include <linux/slab.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/platform_device.h>

#include <linux/clk.h>

#define DRIVER_NAME "clock_test"
#define plat_dev(pdev)  ((struct device *)(&pdev->dev))

struct clocks {
	struct platform_device * pdev;
	struct clk *hclk;
	struct clk *mclk;
};

static ssize_t mclk_write(struct file *file, const char __user *buf,
						 size_t count, loff_t *ppos)
{
	int ret;
	int mclk_rate;
	char kbuf[20];
	struct clocks * clks = ((struct seq_file *)file->private_data)->private;
	struct platform_device *pdev = clks->pdev;
	int a;

	if (copy_from_user(kbuf, buf, count))
		return -EFAULT;
	if (sscanf(kbuf, "%d,%d", &a, &mclk_rate) != 2)
		return -EINVAL;

	if (a == 1)
		ret = clk_set_rate(clks->mclk, mclk_rate);
	else
		ret = clk_set_rate(clks->hclk, mclk_rate);

	if (ret < 0)
		dev_err(plat_dev(pdev), "-----------[clock_rate] : set_rate failed %d.\n",
				ret);

	dev_info(plat_dev(pdev), "------------- [clock_rate] : set clk <%d>.\n", 
			 mclk_rate);
	clk_prepare_enable(clks->mclk);

	return count;
}

static ssize_t mclk_read(struct seq_file *s, void *v)
{
	int mclk_rate;
	struct clocks *clks = s->private;
	struct platform_device *pdev = clks->pdev;

	dev_info(plat_dev(pdev), "------------- [clock_rate] : read mclk <%d>.\n", mclk_rate);

	return 0;
}

static int mclk_open(struct inode *inode, struct file *file)
{
	struct clocks *clks = inode->i_private; 

	return single_open(file, mclk_read, clks);
}

static const struct file_operations mclock_fops = {
	.owner = THIS_MODULE,
	.open = mclk_open,
	.read = seq_read,
	.write = mclk_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static int clock_test_probe(struct platform_device *pdev)
{
	int ret;
	struct clocks * clks;
	struct dentry * debugfs_dir;

	clks = kmalloc(sizeof(struct clocks), GFP_KERNEL);
	if (IS_ERR(clks)) {
		dev_err(plat_dev(pdev), "no space for clocks.\n");
		return -EFAULT;
	}

	debugfs_dir = debugfs_create_dir("clock_test", NULL);
	if (IS_ERR(debugfs_dir)) {
		dev_err(plat_dev(pdev), "failed to create debugfs dir!\n");
	}
	platform_set_drvdata(pdev, debugfs_dir);

	/* hclk enable */
	clks->hclk = devm_clk_get(plat_dev(pdev), "hdmi_dclk");
	if (IS_ERR(clks->hclk)) {
		dev_err(plat_dev(pdev), "Can't retrieve i2s bus clock.\n");
		return PTR_ERR(clks->hclk);
	}
	
	ret = clk_prepare_enable(clks->hclk);
	if (ret) {
		dev_err(plat_dev(pdev), "hclk enable failed %d.\n", ret);
		return ret;
	}

	/* mclk test */
	clks->mclk = devm_clk_get(plat_dev(pdev), "edp_dclk");
	if (IS_ERR(clks->mclk)) {
		dev_err(plat_dev(pdev), "Can't retrieve i2s master clock.\n");
		return PTR_ERR(clks->mclk);
	}

	clks->pdev = pdev;
	debugfs_create_file("dclk_test", S_IRUSR, debugfs_dir,
						clks, &mclock_fops);

	

	dev_info(plat_dev(pdev), "probe success.\n");
	return 0;
}

static int clock_test_remove(struct platform_device *pdev)
{
	struct dentry *debugfs_dir;

	debugfs_dir = platform_get_drvdata(pdev);
	if (IS_ERR(debugfs_dir)) {
		dev_err(plat_dev(pdev), "no debugfs dir.\n");
		return 0;
	}

	debugfs_remove(debugfs_dir);
	return 0;
}

static void clock_test_shutdown(struct platform_device *pdev)
{
	
}

static const struct of_device_id clock_test_dt_ids[] = {
	{.compatible = "rockchip,clock_test",},
	{}
};

struct platform_driver clock_test_driver = {
	.probe = clock_test_probe,
	.remove = clock_test_remove,
	.driver = {
		.name = DRIVER_NAME,
		.owner = THIS_MODULE,
		.of_match_table = of_match_ptr(clock_test_dt_ids),
		},
	.shutdown = clock_test_shutdown,
};


static int clock_test_init(void)
{
	int ret;

	ret = platform_driver_register(&clock_test_driver);
	return ret;
}

static void clock_test_exit(void)
{
	platform_driver_unregister(&clock_test_driver);
}

device_initcall_sync(clock_test_init);
module_exit(clock_test_exit);

MODULE_AUTHOR("YangKuan <ykk@rock-chips.com>");
MODULE_DESCRIPTION("MClock Test Driver");
MODULE_LICENSE("GPL v2");
