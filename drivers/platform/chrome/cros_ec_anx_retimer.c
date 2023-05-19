// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright(c) 2023, Analogix Semiconductor.
 *
 * This driver provides the ability to view and manage analogix anx7452
 * retimer through the Chrome OS EC.
 */

#include <linux/acpi.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/iopoll.h>
#include <linux/miscdevice.h>
#include <linux/platform_data/cros_ec_anx_retimer.h>
#include <linux/platform_device.h>

static int ec_retimer_open(struct inode *inode, struct file *fp)
{
	struct cdev *cdev = inode->i_cdev;
	struct retimer_private *rt = container_of(cdev,
						  struct retimer_private,
						  cdev);
	int index = MINOR(inode->i_rdev);

	if (index > EC_RETIMER_MAX_NUM)
		return -ENODEV;

	fp->private_data = rt;
	if (rt->used)
		return -EBUSY;

	rt->used = true;

	return 0;
}

static int ec_retimer_release(struct inode *inode, struct file *fp)
{
	struct retimer_private *rt = fp->private_data;

	rt->used = false;

	return 0;
}

static long ec_retimer_ioctl(struct file *fp,
			     unsigned int cmd, unsigned long arg)
{
	return 0;
}

/*
 * Retimer file operation structure
 */
static const struct file_operations retimer_fops = {
	.owner          = THIS_MODULE,
	.open           = ec_retimer_open,
	.unlocked_ioctl = ec_retimer_ioctl,
	.release        = ec_retimer_release,
};

int cros_ec_retimer_init(struct cros_ec_retimer_data *rt_data)
{
	struct device *dev = rt_data->dev;
	struct fwnode_handle *fwnode;
	const char *port_prop;
	int nports, i = 0;
	u32 val = 0;
	int ret;

	nports = device_get_child_node_count(dev);
	if (nports == 0) {
		dev_err(dev, "No retimer entries found.\n");
		return -ENODEV;
	}

	dev_dbg(dev, "found %d retimers\n", nports);

	if (nports > EC_RETIMER_MAX_NUM) {
		dev_err(dev, "More retimer than can be supported.\n");
		return -EINVAL;
	}

	rt_data->retimer_count = nports;

	port_prop = dev->of_node ? "reg" : "port-number";
	device_for_each_child_node(dev, fwnode) {
		ret = fwnode_property_read_u32(fwnode, port_prop, &val);
		if (ret) {
			dev_err(dev, "No port-number for port\n");
			return ret;
		}

		if (val >= EC_RETIMER_MAX_NUM) {
			dev_err(dev, "Invalid port number.\n");
			return -EINVAL;
		}

		rt_data->rt[i].retimer_on_usbc_port = val;
		dev_dbg(dev, "Find the %d retimer on port %d\n", i, val);

		ret = fwnode_property_read_u32(fwnode,
					       "retimer-slave-addr", &val);
		if (ret) {
			dev_err(dev, "No retimer slave address for port\n");
			return ret;
		}

		rt_data->rt[i].retimer_slave_addr = val;
		sprintf(rt_data->rt[i].retimer_node_name, "%s-%d", DRV_NAME, i);
		cdev_init(&rt_data->rt[i].cdev, &retimer_fops);
		rt_data->rt[i].cdev.owner = THIS_MODULE;
		ret = cdev_add(&rt_data->rt[i].cdev, MKDEV(rt_data->major_id, i), 1);
		if (ret) {
			dev_err(dev, "create char device fail\n");
			return ret;
		}
		rt_data->rt[i].ec = rt_data->ec;
		rt_data->rt[i].dev = rt_data->dev;
		rt_data->rt[i].registered = true;
		i++;
	}

	return 0;
}

static void cros_ec_retimer_free_chr_devices(struct cros_ec_retimer_data *rt_data)
{
	int i = 0;

	for (; i < rt_data->retimer_count; i++) {
		if (rt_data->rt[i].registered) {
			cdev_del(&rt_data->rt[i].cdev);
			rt_data->rt[i].registered = false;
		}
	}
}

static int cros_ec_retimer_remove(struct platform_device *pdev)
{
	struct cros_ec_retimer_data *rt_data = dev_get_drvdata(&pdev->dev);

	cros_ec_retimer_free_chr_devices(rt_data);
	unregister_chrdev_region(MKDEV(rt_data->major_id, 0), rt_data->retimer_count);

	kfree(rt_data);

	return 0;
}

static int cros_ec_retimer_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cros_ec_retimer_data *rt_data;
	int ret;

	rt_data = devm_kzalloc(dev, sizeof(*rt_data), GFP_KERNEL);
	if (!rt_data)
		return -ENOMEM;

	rt_data->dev = dev;
	rt_data->ec = dev_get_drvdata(dev->parent);

	ret = alloc_chrdev_region(&rt_data->dev_id, 0, EC_RETIMER_MAX_NUM, DRV_NAME);
	if (ret)
		return ret;

	rt_data->major_id = MAJOR(rt_data->dev_id);

	ret = cros_ec_retimer_init(rt_data);
	if (ret) {
		dev_err(dev, "failed to get retimer info: %d\n", ret);
		goto fail_init;
	}

	platform_set_drvdata(pdev, rt_data);

	return 0;

fail_init:
	cros_ec_retimer_free_chr_devices(rt_data);
	unregister_chrdev_region(rt_data->dev_id, EC_RETIMER_MAX_NUM);

	return ret;
}

#ifdef CONFIG_ACPI
static const struct acpi_device_id cros_ec_retimer_acpi_id[] = {
	{ "GOOG0015", 0 },
	{}
};
MODULE_DEVICE_TABLE(acpi, cros_ec_retimer_acpi_id);
#endif

static struct platform_driver cros_ec_anx_retimer_driver = {
	.driver	= {
		.name = DRV_NAME,
		.acpi_match_table = ACPI_PTR(cros_ec_retimer_acpi_id),
	},
	.probe = cros_ec_retimer_probe,
	.remove = cros_ec_retimer_remove,
};

module_platform_driver(cros_ec_anx_retimer_driver);

MODULE_AUTHOR("Xin Ji <xji@analogixsemi.com>");
MODULE_DESCRIPTION("Chrome OS EC ANX7452 Retimer control");
MODULE_LICENSE("GPL");
