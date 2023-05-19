// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright(c) 2023, Analogix Semiconductor.
 *
 * This driver provides the ability to view and manage analogix anx7452
 * retimer through the Chrome OS EC.
 */

#include <linux/acpi.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/ioctl.h>
#include <linux/iopoll.h>
#include <linux/kdev_t.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/platform_data/cros_ec_commands.h>
#include <linux/platform_data/cros_ec_proto.h>
#include <linux/platform_data/cros_usbpd_notify.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

#define DRV_NAME "cros-ec-anx-update"

#define RETIMER_IOC		'r'
#define CMD_RETIMER_GET_VER	_IOR(RETIMER_IOC,  100, unsigned char *)
#define CMD_RETIMER_INIT	_IOW(RETIMER_IOC,  101, int)
#define CMD_RETIMER_INIT	_IOW(RETIMER_IOC,  101, int)
#define CMD_RETIMER_WRITE	_IOW(RETIMER_IOC,  102, unsigned char *)
#define CMD_RETIMER_WRITE_DONE	_IOW(RETIMER_IOC,  103, int)

#define EC_RETIMER_MAX_NUM	4
#define RETIMER_NAME_MAX	64
#define RETIMER_DATA_LEN	64

#define BUFFER_SLICE_NUM	4
#define BUFFER_LENGTH		16

#define ANX7452_FLASH_MODE      0x1F
#define DISABLE_FW_VER_CHK      0x10

#define ANX7452_FLASH_OCM_VER	0x40

#define ANX7452_UPDATE_ADDR_L   0x4B
#define ANX7452_UPDATE_ADDR_M   0x4C
#define ANX7452_UPDATE_ADDR_H   0x4D

#define ANX7452_UPDATE_OP       0x49
#define FLASH_UPDATE_DONE       0x01

#define ANX7452_UPDATE_STATUS   0x4A
#define FLASH_UPDATE_SUCC       0x07

#define ANX7452_UPDATE_MODE     0x4E
#define FLASH_WRITE_DONE        0x10
#define FLASH_UPDATE_EN         0x80

#define FLASH_BUFFER            0x60

#define ANX7452_UPDATE_ERR      0xD8

struct retimer_param {
	u32 retimer_on_usbc_port; /* USBC port */
	u32 retimer_slave_addr;   /* retimer I2C slave 7bit address */
};

struct retimer_private {
	struct cros_ec_dev *ec;
	struct device *dev;
	struct cdev r_cdev;
	struct retimer_param param;
	u16 current_chunks;
	u8 retimer_node_name[RETIMER_NAME_MAX];
	u8 init_start;
	u8 registered;
	u8 user;
};

#define CROS_EC_ACK_SUCC	0
#define CROS_EC_ACK_FAIL	1
#define CROS_EC_ACK_TIMEOUT	2

struct anx_retimer_firmware {
	u16 current_chunks;
	u8 data[RETIMER_DATA_LEN];
} __packed;

/* Platform-specific data for the Chrome OS EC EC Retimer controller */
struct cros_ec_retimer_data {
	struct device *dev;
	struct cros_ec_dev *ec;
	dev_t dev_id;
	int major_id;
	struct class *cls;
	u8 user;
	dev_t d;
	struct class *dev_class;
	u32 retimer_count;
	struct retimer_private rp[EC_RETIMER_MAX_NUM];
};

static long cros_ec_retimer_i2c_write(struct retimer_private *rp,
				      u8 offset,
				      u8 len,
				      u8 *data)
{
	long ret, size;
	struct cros_ec_dev *ec = rp->ec;
	struct cros_ec_command *ec_cmd;
	struct ec_params_i2c_passthru *p;
	struct ec_response_i2c_passthru *r;
	struct ec_params_i2c_passthru_msg *msg;
	u8 *pdata;

	ec_cmd = kzalloc(sizeof(*ec_cmd) + sizeof(*p) + RETIMER_DATA_LEN,
			 GFP_KERNEL);
	if (!ec_cmd)
		return -ENOMEM;

	p = (struct ec_params_i2c_passthru *)ec_cmd->data;
	r = (struct ec_response_i2c_passthru *)ec_cmd->data;
	msg = p->msg;

	p->port = rp->param.retimer_on_usbc_port;
	p->num_msgs = 1;
	msg->addr_flags = rp->param.retimer_slave_addr;
	msg->len = len + 1;

	/* header length */
	size = sizeof(*p) + p->num_msgs * sizeof(*msg);
	pdata = (u8 *)p + size;
	/* set I2C offset */
	*pdata++ = offset;
	/* copy I2C payload */
	memcpy(pdata, data, len);

	/* setup ec command */
	ec_cmd->command = EC_CMD_I2C_PASSTHRU + ec->cmd_offset;
	ec_cmd->version = 0;
	ec_cmd->result = 0xff;
	ec_cmd->outsize = size + len + 1;
	ec_cmd->insize = sizeof(*r);
	ret = cros_ec_cmd_xfer(ec->ec_dev, ec_cmd);
	if (ret < 0)
		goto exit;

	ret = CROS_EC_ACK_SUCC;
	if (ec_cmd->result != EC_RES_SUCCESS)
		ret = CROS_EC_ACK_FAIL;

	if (r->i2c_status & EC_I2C_STATUS_NAK)
		ret = CROS_EC_ACK_FAIL;

	if (r->i2c_status & EC_I2C_STATUS_TIMEOUT)
		ret = CROS_EC_ACK_TIMEOUT;

exit:
	kfree(ec_cmd);
	return ret;
}

static long cros_ec_retimer_i2c_read(struct retimer_private *rp,
				     u8 offset,
				     u8 len,
				     u8 *data)
{
	long ret, size;
	struct cros_ec_dev *ec = rp->ec;
	struct cros_ec_command *ec_cmd;
	struct ec_params_i2c_passthru *p;
	struct ec_response_i2c_passthru *r;
	struct ec_params_i2c_passthru_msg *msg;
	u8 *pdata;

	ec_cmd = kzalloc(sizeof(*ec_cmd) + sizeof(*p) + RETIMER_DATA_LEN,
			 GFP_KERNEL);
	if (!ec_cmd)
		return -ENOMEM;

	p = (struct ec_params_i2c_passthru *)ec_cmd->data;
	r = (struct ec_response_i2c_passthru *)ec_cmd->data;
	msg = p->msg;

	p->port = rp->param.retimer_on_usbc_port;
	p->num_msgs = 2;
	msg->addr_flags = rp->param.retimer_slave_addr;
	msg->len = 1;

	/* header length */
	size = sizeof(*p) + p->num_msgs * sizeof(*msg);
	pdata = (u8 *)p + size;
	/* set I2C offset */
	*pdata++ = offset;

	msg++;
	msg->addr_flags = rp->param.retimer_slave_addr | EC_I2C_FLAG_READ;
	msg->len = len;

	/* setup ec command */
	ec_cmd->command = EC_CMD_I2C_PASSTHRU + ec->cmd_offset;
	ec_cmd->version = 0;
	ec_cmd->result = 0xff;
	ec_cmd->outsize = size + 1;
	ec_cmd->insize = sizeof(*r) + len;
	ret = cros_ec_cmd_xfer(ec->ec_dev, ec_cmd);
	if (ret < 0)
		goto exit;

	ret = CROS_EC_ACK_SUCC;
	if (ec_cmd->result != EC_RES_SUCCESS)
		ret = CROS_EC_ACK_FAIL;

	if (r->i2c_status & EC_I2C_STATUS_NAK)
		ret = CROS_EC_ACK_FAIL;

	if (r->i2c_status & EC_I2C_STATUS_TIMEOUT)
		ret = CROS_EC_ACK_TIMEOUT;

	memcpy(data, r->data, len);

exit:
	kfree(ec_cmd);
	return ret;
}

static int ec_retimer_open(struct inode *inode, struct file *fp)
{
	struct cdev *cdev = inode->i_cdev;
	struct retimer_private *rp = container_of(cdev,
						  struct retimer_private,
						  r_cdev);
	int index = MINOR(inode->i_rdev);

	if (index > EC_RETIMER_MAX_NUM)
		return -ENODEV;

	fp->private_data = rp;
	if (rp->user)
		return -EBUSY;

	rp->user++;

	return 0;
}

static int ec_retimer_release(struct inode *inode, struct file *fp)
{
	struct retimer_private *rp = fp->private_data;

	if (!rp->user)
		return -EBUSY;

	rp->user--;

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

static long cros_ec_retimer_ioctl_get_ver(struct retimer_private *rp,
					  void __user *arg)
{
	struct device *dev = rp->dev;
	long ret;
	u8 data[4];

	ret = cros_ec_retimer_i2c_read(rp, ANX7452_FLASH_OCM_VER, 2, data);
	if (ret) {
		dev_dbg(dev, "I2C read 1 byte from 0x%x fail: %ld\n",
			ANX7452_FLASH_OCM_VER, ret);
		return -EIO;
	}

	if (copy_to_user(arg, data, 2))
		return -EFAULT;

	return 0;
}

static long cros_ec_retimer_ioctl_init(struct retimer_private *rp)
{
	struct device *dev = rp->dev;
	u8 data[4];
	long ret;

	rp->init_start = 1;
	rp->current_chunks = 0;

	/* Enable firmware update */
	data[0] = FLASH_UPDATE_EN;
	ret = cros_ec_retimer_i2c_write(rp, ANX7452_UPDATE_MODE, 1, data);
	if (ret) {
		dev_dbg(dev, "I2C write 1 byte to 0x%x fail: %ld\n",
			ANX7452_UPDATE_MODE, ret);
		return -EIO;
	}

	memset(data, 0, sizeof(data));
	/* Set flash address */
	ret = cros_ec_retimer_i2c_write(rp, ANX7452_UPDATE_ADDR_L, 3, data);
	if (ret) {
		dev_dbg(dev, "I2C write 3 bytes to 0x%x fail: %ld\n",
			ANX7452_UPDATE_ADDR_L, ret);
		return -EIO;
	}

	data[0] = DISABLE_FW_VER_CHK;
	ret = cros_ec_retimer_i2c_write(rp, ANX7452_FLASH_MODE, 1, data);
	if (ret) {
		dev_dbg(dev, "I2C write 1 byte to 0x%x fail: %ld\n",
			ANX7452_FLASH_MODE, ret);
		return -EIO;
	}

	dev_dbg(dev, "retimer firmware update initial finish\n");

	return 0;
}

static long cros_ec_retimer_get_update_mode(struct retimer_private *rp)
{
	long ret;
	u8 data;
	struct device *dev = rp->dev;

	ret = cros_ec_retimer_i2c_read(rp, ANX7452_UPDATE_MODE, 1, &data);
	if (ret) {
		dev_dbg(dev, "I2C read 1 byte from 0x%x fail: %ld\n",
			ANX7452_UPDATE_MODE, ret);
		return -EIO;
	}

	return data;
}

static long cros_ec_retimer_ioctl_write(struct retimer_private *rp,
					void __user *arg)
{
	struct device *dev = rp->dev;
	struct anx_retimer_firmware arf;
	long ret, val;

	if (copy_from_user(&arf, arg, sizeof(arf)))
		return -EFAULT;

	if (arf.current_chunks != rp->current_chunks)
		return -EINVAL;

	for (int i = 0; i < BUFFER_SLICE_NUM; i++) {
		ret = cros_ec_retimer_i2c_write(rp, FLASH_BUFFER,
						BUFFER_LENGTH,
						arf.data[i * BUFFER_LENGTH]);
		if (ret) {
			dev_dbg(dev, "I2C write 16 bytes to 0x%x fail: %ld\n",
				FLASH_BUFFER, ret);
			return ret;
		}
	}

	ret = readx_poll_timeout(cros_ec_retimer_get_update_mode, rp, val,
				 ((val == -EIO) || (val & FLASH_WRITE_DONE)),
				 2000, 2000 * 100);
	if (ret) {
		dev_dbg(dev, "I2C read 1 byte from 0x%x fail: %ld\n",
			ANX7452_UPDATE_MODE, ret);
		return ret;
	}

	dev_dbg(dev, "chunks: %d \tretimer write finish\n", arf.current_chunks);
	arf.current_chunks++;

	return 0;
}

static long cros_ec_retimer_get_update_status(struct retimer_private *rp)
{
	long ret;
	u8 data;
	struct device *dev = rp->dev;

	ret = cros_ec_retimer_i2c_read(rp, ANX7452_UPDATE_STATUS, 1, &data);
	if (ret) {
		dev_dbg(dev, "I2C read 1 byte from 0x%x fail: %ld\n",
			ANX7452_UPDATE_STATUS, ret);
		return -EIO;
	}

	return data;
}

static long cros_ec_retimer_ioctl_write_done(struct retimer_private *rp)
{
	struct device *dev = rp->dev;
	u8 data;
	long ret, val;

	data = FLASH_UPDATE_DONE;
	ret = cros_ec_retimer_i2c_write(rp, ANX7452_UPDATE_OP, 1, &data);
	if (ret) {
		dev_dbg(dev, "I2C write 1 byte to 0x%x fail: %ld\n",
			ANX7452_UPDATE_OP, ret);
		return -EIO;
	}

	ret = readx_poll_timeout(cros_ec_retimer_get_update_status, rp, val,
				 ((val == -EIO) ||
				  ((val & FLASH_UPDATE_SUCC) ==
				   FLASH_UPDATE_SUCC)),
				 2000, 2000 * 100);
	if (ret) {
		dev_dbg(dev, "I2C read 1 byte from 0x%x fail: %ld\n",
			ANX7452_UPDATE_STATUS, ret);
		return ret;
	}

	ret = cros_ec_retimer_i2c_read(rp, ANX7452_UPDATE_ERR, 1, &data);
	if (ret) {
		dev_dbg(dev, "I2C read 1 byte from 0x%x fail: %ld\n",
			ANX7452_UPDATE_ERR, ret);
		return ret;
	}

	if (data & 0xF0) {
		dev_dbg(dev, "firmware update fail: 0x%x\n", data & 0xF0);
		return -EFAULT;
	}

	rp->init_start = 0;
	rp->current_chunks = 0;

	dev_dbg(dev, "retimer firmware update finish\n");

	return 0;
}

static long ec_retimer_ioctl(struct file *fp,
			     unsigned int cmd, unsigned long arg)
{
	struct retimer_private *rp = fp->private_data;

	if (_IOC_TYPE(cmd) != RETIMER_IOC)
		return -ENOTTY;

	switch (cmd) {
	case CMD_RETIMER_GET_VER:
		return cros_ec_retimer_ioctl_get_ver(rp, (void __user *)arg);
	case CMD_RETIMER_INIT:
		return cros_ec_retimer_ioctl_init(rp);
	case CMD_RETIMER_WRITE:
		return cros_ec_retimer_ioctl_write(rp, (void __user *)arg);
	case CMD_RETIMER_WRITE_DONE:
		return cros_ec_retimer_ioctl_write_done(rp);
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
	int nports, i = 0;
	u32 val = 0;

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

	cer->retimer_count = nports;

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

		cer->rp[i].param.retimer_on_usbc_port = val;
		dev_dbg(dev, "Find the %d retimer on port %d\n", i, val);

		if (fwnode_property_read_u32(fwnode,
					     "retimer-slave-addr", &val)) {
			dev_err(dev, "No retimer slave address for port\n");
			return -EINVAL;
		}

		cer->rp[i].param.retimer_slave_addr = val;
		sprintf(cer->rp[i].retimer_node_name, "%s-%d", DRV_NAME, i);
		cdev_init(&cer->rp[i].r_cdev, &retimer_fops);
		cer->rp[i].r_cdev.owner = THIS_MODULE;
		if (cdev_add(&cer->rp[i].r_cdev, MKDEV(cer->major_id, i), 1)) {
			dev_err(dev, "create char device fail\n");
			return -EINVAL;
		}
		cer->rp[i].ec = cer->ec;
		cer->rp[i].dev = cer->dev;
		cer->rp[i].registered = 1;
		i++;
	}

	return 0;
}

static void free_chr_device(struct cros_ec_retimer_data *cer)
{
	int i = 0;

	for (; i < cer->retimer_count; i++) {
		if (cer->rp[i].registered) {
			device_destroy(cer->cls, MKDEV(cer->major_id, i));
			cdev_del(&cer->rp[i].r_cdev);
		}
	}
}

static int cros_ec_retimer_remove(struct platform_device *pdev)
{
	struct cros_ec_retimer_data *cer = dev_get_drvdata(&pdev->dev);

	free_chr_device(cer);
	class_destroy(cer->cls);
	unregister_chrdev_region(MKDEV(cer->major_id, 0), cer->retimer_count);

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

	ret = alloc_chrdev_region(&cer->dev_id, 0, EC_RETIMER_MAX_NUM, DRV_NAME);
	if (ret)
		return ret;

	cer->major_id = MAJOR(cer->dev_id);
	cer->cls = class_create(THIS_MODULE, DRV_NAME);
	if (IS_ERR(cer->cls)) {
		ret = PTR_ERR(cer->cls);
		goto fail_class;
	}

	ret = cros_ec_retimer_init(cer);
	if (ret < 0) {
		dev_err(dev, "failed to get retimer info\n");
		goto fail_init;
	}

	platform_set_drvdata(pdev, cer);

	return 0;

fail_init:
	free_chr_device(cer);
	class_destroy(cer->cls);

fail_class:
	unregister_chrdev_region(cer->dev_id, EC_RETIMER_MAX_NUM);
	return ret;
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
MODULE_DESCRIPTION("Chrome OS EC ANX7452 Retimer control");
MODULE_LICENSE("GPL");
