// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright(c) 2023, Analogix Semiconductor.
 *
 * This driver provides the ability to perform firmware updates for
 * the analogix anx7452 retimer through the Chrome OS EC.
 */

#include <linux/acpi.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>

#define EC_USB_PD_MAX_PORTS	8
#define RETIMER_NAME_MAX	64

#define DRV_NAME "cros-ec-anx-update"

struct retimer_private {
	struct cros_ec_dev *ec;
	struct cdev cdev;
	u32 port_num; /* USBC port */
	u32 slave_addr; /* retimer I2C slave 7bit address */
	u8 name[RETIMER_NAME_MAX];
	bool used;
};

/* Platform-specific data for the Chrome OS EC Retimer firmware update */
struct cros_ec_anx_data {
	struct device *dev;
	struct cros_ec_dev *ec;
	dev_t dev_id;
	int major_id;
	u8 count;
	struct retimer_private rt[EC_USB_PD_MAX_PORTS];
};

static int cros_ec_anx_open(struct inode *inode, struct file *fp)
{
	struct cdev *cdev = inode->i_cdev;
	struct retimer_private *rt = container_of(cdev,
						  struct retimer_private,
						  cdev);

	fp->private_data = rt;
	if (rt->used)
		return -EBUSY;

	rt->used = true;

	return 0;
}

static int cros_ec_anx_release(struct inode *inode, struct file *fp)
{
	struct retimer_private *rt = fp->private_data;

	rt->used = false;

	return 0;
}

static long cros_ec_anx_ioctl(struct file *fp,
			      unsigned int cmd, unsigned long arg)
{
	return 0;
}

/*
 * Retimer file operation structure
 */
static const struct file_operations retimer_fops = {
	.owner          = THIS_MODULE,
	.open           = cros_ec_anx_open,
	.unlocked_ioctl = cros_ec_anx_ioctl,
	.release        = cros_ec_anx_release,
};

int cros_ec_anx_init(struct cros_ec_anx_data *rt_data)
{
	struct device *dev = rt_data->dev;
	struct fwnode_handle *fwnode;
	const char *port_prop;
	int port_num, i = 0;
	u32 val = 0;
	int ret;

	port_num = device_get_child_node_count(dev);
	if (port_num == 0) {
		dev_err(dev, "No retimer entries found.\n");
		return -ENODEV;
	}

	dev_dbg(dev, "Found %d retimers\n", port_num);

	if (port_num > EC_USB_PD_MAX_PORTS) {
		dev_err(dev, "More retimer than can be supported.\n");
		return -EINVAL;
	}

	rt_data->count = port_num;

	port_prop = dev->of_node ? "reg" : "port-number";
	device_for_each_child_node(dev, fwnode) {
		ret = fwnode_property_read_u32(fwnode, port_prop, &val);
		if (ret) {
			dev_err(dev, "No port-number for port\n");
			return ret;
		}

		if (val >= EC_USB_PD_MAX_PORTS) {
			dev_err(dev, "Invalid port number.\n");
			return -EINVAL;
		}

		rt_data->rt[i].port_num = val;
		ret = fwnode_property_read_u32(fwnode,
					       "retimer-slave-addr", &val);
		if (ret) {
			dev_err(dev, "No retimer slave address for port\n");
			return ret;
		}

		rt_data->rt[i].slave_addr = val;
		sprintf(rt_data->rt[i].name, "%s-%d", DRV_NAME, i);
		cdev_init(&rt_data->rt[i].cdev, &retimer_fops);
		cdev_set_parent(&rt_data->rt[i].cdev, &dev->kobj);
		rt_data->rt[i].cdev.owner = THIS_MODULE;
		ret = cdev_add(&rt_data->rt[i].cdev, MKDEV(rt_data->major_id, i), 1);
		if (ret) {
			dev_err(dev, "Create char device failed\n");
			return ret;
		}
		rt_data->rt[i].ec = rt_data->ec;
		i++;
	}

	return 0;
}

static void cros_ec_anx_free_chr_devices(struct cros_ec_anx_data *rt_data)
{
	int i = 0;

	for (; i < rt_data->count; i++) {
		if (rt_data->rt[i].ec) {
			cdev_del(&rt_data->rt[i].cdev);
			memset(&rt_data->rt[i],
			       0, sizeof(struct retimer_private));
		}
	}
}

static int cros_ec_anx_remove(struct platform_device *pdev)
{
	struct cros_ec_anx_data *rt_data = dev_get_drvdata(&pdev->dev);

	cros_ec_anx_free_chr_devices(rt_data);
	unregister_chrdev_region(rt_data->dev_id, EC_USB_PD_MAX_PORTS);

	return 0;
}

static int cros_ec_anx_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cros_ec_anx_data *rt_data;
	int ret;

	rt_data = devm_kzalloc(dev, sizeof(*rt_data), GFP_KERNEL);
	if (!rt_data)
		return -ENOMEM;

	rt_data->dev = dev;
	rt_data->ec = dev_get_drvdata(dev->parent);

	ret = alloc_chrdev_region(&rt_data->dev_id, 0,
				  EC_USB_PD_MAX_PORTS, DRV_NAME);
	if (ret)
		return ret;

	rt_data->major_id = MAJOR(rt_data->dev_id);
	ret = cros_ec_anx_init(rt_data);
	if (ret) {
		dev_err(dev, "Failed to get retimer info: %d\n", ret);
		goto fail_init;
	}

	platform_set_drvdata(pdev, rt_data);

	return 0;

fail_init:
	cros_ec_anx_free_chr_devices(rt_data);
	unregister_chrdev_region(rt_data->dev_id, EC_USB_PD_MAX_PORTS);

	return ret;
}

#ifdef CONFIG_ACPI
static const struct acpi_device_id cros_ec_anx_acpi_id[] = {
	{ "GOOG0015", 0 },
	{}
};
MODULE_DEVICE_TABLE(acpi, cros_ec_anx_acpi_id);
#endif

static struct platform_driver cros_ec_anx_retimer_driver = {
	.driver	= {
		.name = DRV_NAME,
		.acpi_match_table = ACPI_PTR(cros_ec_anx_acpi_id),
	},
	.probe = cros_ec_anx_probe,
	.remove = cros_ec_anx_remove,
};

module_platform_driver(cros_ec_anx_retimer_driver);

MODULE_AUTHOR("Xin Ji <xji@analogixsemi.com>");
MODULE_DESCRIPTION("Chrome OS EC ANX7452 Retimer firmware update");
MODULE_LICENSE("GPL");
