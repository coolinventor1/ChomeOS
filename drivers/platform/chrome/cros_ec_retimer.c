// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright(c) 2023, Analogix Semiconductor.
 *
 * This driver provides the ability to view and manage retimer through the
 * Chrome OS EC.
 */

#include <linux/acpi.h>
#include <linux/module.h>
#include <linux/miscdevice.h>
#include <linux/of.h>
#include <linux/platform_data/cros_ec_commands.h>
#include <linux/platform_data/cros_usbpd_notify.h>
#include <linux/platform_device.h>

#include "cros_ec_retimer.h"

static long cros_ec_retimer_get_retimer_num(struct cros_ec_retimer_data *cer,
					    void __user *arg)
{
	if (copy_to_user(arg, &cer->ec_retimer_cnt, sizeof(u32)))
		return -EFAULT;

	return 0;
}

static long cros_ec_retimer_get_retimer_para(struct cros_ec_retimer_data *cer,
					     void __user *arg)
{
	int len = sizeof(struct retimer_param) * cer->ec_retimer_cnt;

	if (copy_to_user(arg, cer->rp, len))
		return -EFAULT;

	return 0;
}

static long cros_ec_retimer_i2c_write(struct cros_ec_retimer_data *cer,
				      void __user *arg)
{
	int ret, size;
	struct cros_ec_dev *ec = cer->ec;
	struct cros_ec_command *ec_cmd;
	struct cros_retimer_cmd cr_cmd;
	struct ec_params_i2c_passthru *p;
	struct ec_response_i2c_passthru *r;
	struct ec_params_i2c_passthru_msg *msg;
	u8 *pdata;

	if (copy_from_user(&cr_cmd, arg, sizeof(cr_cmd)))
		return -EFAULT;

	if (cr_cmd.data_len > CROS_EC_DATA_LEN)
		return -EINVAL;

	ec_cmd = kzalloc(sizeof(*ec_cmd) + sizeof(*p) + CROS_EC_DATA_LEN,
			 GFP_KERNEL);
	if (!ec_cmd)
		return -ENOMEM;

	p = (struct ec_params_i2c_passthru *)ec_cmd->data;
	r = (struct ec_response_i2c_passthru *)ec_cmd->data;
	msg = p->msg;

	p->port = cr_cmd.port;
	p->num_msgs = 1;
	msg->addr_flags = cr_cmd.addr;
	msg->len = cr_cmd.data_len + 1;

	/* header length */
	size = sizeof(*p) + p->num_msgs * sizeof(*msg);
	pdata = (u8 *)p + size;
	/* set I2C offset */
	*pdata++ = cr_cmd.offset;
	/* copy I2C payload */
	memcpy(pdata, cr_cmd.data, cr_cmd.data_len);

	/* setup ec command */
	ec_cmd->command = EC_CMD_I2C_PASSTHRU + ec->cmd_offset;
	ec_cmd->version = 0;
	ec_cmd->result = 0xff;
	ec_cmd->outsize = size + cr_cmd.data_len + 1;
	ec_cmd->insize = sizeof(*r);
	ret = cros_ec_cmd_xfer(ec->ec_dev, ec_cmd);
	if (ret < 0)
		goto exit;

	cr_cmd.ack = CROS_EC_ACK_SUCC;
	if (ec_cmd->result != EC_RES_SUCCESS)
		cr_cmd.ack = CROS_EC_ACK_FAIL;

	if (r->i2c_status & EC_I2C_STATUS_NAK)
		cr_cmd.ack = CROS_EC_ACK_FAIL;

	if (r->i2c_status & EC_I2C_STATUS_TIMEOUT)
		cr_cmd.ack = CROS_EC_ACK_TIMEOUT;

	if (copy_to_user(arg, &cr_cmd, sizeof(cr_cmd)))
		ret = -EFAULT;

exit:
	kfree(ec_cmd);
	return ret;
}

static long cros_ec_retimer_i2c_read(struct cros_ec_retimer_data *cer,
				     void __user *arg)
{
	int ret, size;
	struct cros_ec_dev *ec = cer->ec;
	struct cros_ec_command *ec_cmd;
	struct cros_retimer_cmd cr_cmd;
	struct ec_params_i2c_passthru *p;
	struct ec_response_i2c_passthru *r;
	struct ec_params_i2c_passthru_msg *msg;
	u8 *pdata;

	if (copy_from_user(&cr_cmd, arg, sizeof(cr_cmd)))
		return -EFAULT;

	if (cr_cmd.data_len > CROS_EC_DATA_LEN)
		return -EINVAL;

	ec_cmd = kzalloc(sizeof(*ec_cmd) + sizeof(*p) + CROS_EC_DATA_LEN,
			 GFP_KERNEL);
	if (!ec_cmd)
		return -ENOMEM;

	p = (struct ec_params_i2c_passthru *)ec_cmd->data;
	r = (struct ec_response_i2c_passthru *)ec_cmd->data;
	msg = p->msg;

	p->port = cr_cmd.port;
	p->num_msgs = 2;
	msg->addr_flags = cr_cmd.addr;
	msg->len = 1;

	/* header length */
	size = sizeof(*p) + p->num_msgs * sizeof(*msg);
	pdata = (u8 *)p + size;
	/* set I2C offset */
	*pdata++ = cr_cmd.offset;

	msg++;
	msg->addr_flags = cr_cmd.addr | EC_I2C_FLAG_READ;
	msg->len = cr_cmd.data_len;

	/* setup ec command */
	ec_cmd->command = EC_CMD_I2C_PASSTHRU + ec->cmd_offset;
	ec_cmd->version = 0;
	ec_cmd->result = 0xff;
	ec_cmd->outsize = size + 1;
	ec_cmd->insize = sizeof(*r) + cr_cmd.data_len;
	ret = cros_ec_cmd_xfer(ec->ec_dev, ec_cmd);
	if (ret < 0)
		goto exit;

	cr_cmd.ack = CROS_EC_ACK_SUCC;
	if (ec_cmd->result != EC_RES_SUCCESS)
		cr_cmd.ack = CROS_EC_ACK_FAIL;

	if (r->i2c_status & EC_I2C_STATUS_NAK)
		cr_cmd.ack = CROS_EC_ACK_FAIL;

	if (r->i2c_status & EC_I2C_STATUS_TIMEOUT)
		cr_cmd.ack = CROS_EC_ACK_TIMEOUT;

	memcpy(cr_cmd.data, r->data, cr_cmd.data_len);
	if (copy_to_user(arg, &cr_cmd, sizeof(cr_cmd)))
		ret = -EFAULT;

exit:
	kfree(ec_cmd);
	return ret;
}

static int ec_retimer_open(struct inode *inode, struct file *fp)
{
	struct miscdevice *mdev = fp->private_data;
	struct device *dev = mdev->this_device;
	struct cros_ec_retimer_data *cer = dev_get_drvdata(mdev->parent);

	dev_dbg(dev, "open user[%d]\n", cer->user);

	if (cer->user)
		return -EBUSY;

	cer->user++;

	return 0;
}

static int ec_retimer_release(struct inode *inode, struct file *fp)
{
	struct miscdevice *mdev = fp->private_data;
	struct device *dev = mdev->this_device;
	struct cros_ec_retimer_data *cer = dev_get_drvdata(mdev->parent);

	dev_dbg(dev, "release user[%d]\n", cer->user);

	if (!cer->user)
		return -EBUSY;

	cer->user--;

	return 0;
}

static ssize_t ec_retimer_read(struct file *fp,
			       char __user *buf, size_t len, loff_t *off)
{
	return 0;
}

static ssize_t ec_retimer_write(struct file *fp,
				const char *buf, size_t len, loff_t *off)
{
	return 0;
}

static long ec_retimer_ioctl(struct file *fp,
			     unsigned int cmd, unsigned long arg)
{
	struct miscdevice *mdev = fp->private_data;
	struct cros_ec_retimer_data *cer = dev_get_drvdata(mdev->parent);

	if (_IOC_TYPE(cmd) != RETIMER_IOC)
		return -ENOTTY;

	switch (cmd) {
	case CMD_GET_RETIMER_NUM:
		return cros_ec_retimer_get_retimer_num(cer, (void __user *)arg);
	case CMD_GET_RETIMER_PARAM:
		return cros_ec_retimer_get_retimer_para(cer, (void __user *)arg);
	case CMD_I2C_RD:
		return cros_ec_retimer_i2c_read(cer, (void __user *)arg);
	case CMD_I2C_WR:
		return cros_ec_retimer_i2c_write(cer, (void __user *)arg);
	}

	return -ENOTTY;
}

/*
 * Retimer file operation structure
 */
static const struct file_operations retimer_fops = {
	.owner          = THIS_MODULE,
	.read           = ec_retimer_read,
	.write          = ec_retimer_write,
	.open           = ec_retimer_open,
	.unlocked_ioctl = ec_retimer_ioctl,
	.release        = ec_retimer_release,
};

int cros_ec_retimer_init(struct cros_ec_retimer_data *cer)
{
	struct device *dev = cer->dev;
	struct fwnode_handle *fwnode;
	const char *port_prop;
	int nports, len, i = 0;
	u32 val = 0;
	const char *retimer_names;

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

	cer->ec_retimer_cnt = nports;

	port_prop = dev->of_node ? "reg" : "port-number";
	device_for_each_child_node(dev, fwnode) {
		if (fwnode_property_read_u32(fwnode, port_prop, &val)) {
			dev_err(dev, "No port-number for port\n");
			return -EINVAL;
		}

		if (val >= EC_RETIMER_MAX_NUM) {
			dev_err(dev, "Invalid port number.\n");
			return -EINVAL;
		}

		cer->rp[i].retimer_on_usbc_port = val;
		dev_dbg(dev, "Find the %d retimer on port %d\n", i, val);

		if (fwnode_property_read_string(fwnode,
						"retimer-names", &retimer_names)) {
			dev_err(dev, "No retimer name for port\n");
			return -EINVAL;
		}
		len = strlen(retimer_names);
		memcpy(cer->rp[i].retimer_names, retimer_names,
		       len > RETIMER_NAME_MAX ? RETIMER_NAME_MAX : len);

		if (fwnode_property_read_u32(fwnode,
					     "retimer-slave-addr", &val)) {
			dev_err(dev, "No retimer slave address for port\n");
			return -EINVAL;
		}

		cer->rp[i].retimer_slave_addr = val;
		i++;
	}

	return 0;
}

static int cros_ec_retimer_remove(struct platform_device *pdev)
{
	struct cros_ec_retimer_data *cer = dev_get_drvdata(&pdev->dev);

	misc_deregister(&cer->misc);
	kfree(cer);

	return 0;
}

static int cros_ec_retimer_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cros_ec_platform *ec_platform;
	struct cros_ec_retimer_data *cer;
	int ret;

	cer = devm_kzalloc(dev, sizeof(*cer), GFP_KERNEL);
	if (!cer)
		return -ENOMEM;

	cer->dev = dev;

	cer->ec = dev_get_drvdata(dev->parent);
	ec_platform = dev_get_platdata(cer->ec->dev);

	ret = cros_ec_retimer_init(cer);
	if (ret < 0) {
		dev_err(dev, "failed to get retimer info\n");
		return ret;
	}

	cer->misc.minor = MISC_DYNAMIC_MINOR;
	cer->misc.fops = &retimer_fops;
	cer->misc.name = ec_platform->ec_name;
	cer->misc.parent = dev;

	platform_set_drvdata(pdev, cer);

	return misc_register(&cer->misc);
}

#ifdef CONFIG_ACPI
static const struct acpi_device_id cros_ec_retimer_acpi_id[] = {
	{ "GOOG0015", 0 },
	{}
};
MODULE_DEVICE_TABLE(acpi, cros_ec_retimer_acpi_id);
#endif

#ifdef CONFIG_OF
static const struct of_device_id cros_ec_retimer_of_match[] = {
	{ .compatible = "google,cros-ec-retimer", },
	{}
};
MODULE_DEVICE_TABLE(of, cros_ec_retimer_of_match);
#endif

static struct platform_driver cros_ec_retimer_driver = {
	.driver	= {
		.name = DRV_NAME,
		.acpi_match_table = ACPI_PTR(cros_ec_retimer_acpi_id),
		.of_match_table = of_match_ptr(cros_ec_retimer_of_match),
	},
	.probe = cros_ec_retimer_probe,
	.remove = cros_ec_retimer_remove,
};

module_platform_driver(cros_ec_retimer_driver);

MODULE_AUTHOR("Xin Ji <xji@analogixsemi.com>");
MODULE_DESCRIPTION("Chrome OS EC Retimer control");
MODULE_LICENSE("GPL");
