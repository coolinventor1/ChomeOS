/*
 * cros_ec_dev - expose the Chrome OS Embedded Controller to userspace
 *
 * Copyright (C) 2013 The Chromium OS Authors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include <linux/compat.h>
#include <linux/ctype.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/mfd/cros_ec.h>
#include <linux/mfd/cros_ec_commands.h>
#include <linux/mfd/cros_ec_dev.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/slab.h>
#include <linux/types.h>
#include <linux/uaccess.h>

#include "cros_ec_dev.h"

/* Device variables */
#define CROS_CLASS_NAME "chromeos"
#define CROS_MAX_DEV 128
static int ec_major;

/* Accessor functions */

static ssize_t show_ec_reboot(struct device *dev,
			      struct device_attribute *attr, char *buf)
{
	int count = 0;

	count += scnprintf(buf + count, PAGE_SIZE - count,
			   "ro|rw|cancel|cold|disable-jump|hibernate");
	count += scnprintf(buf + count, PAGE_SIZE - count,
			   " [at-shutdown]\n");
	return count;
}

static ssize_t store_ec_reboot(struct device *dev,
			       struct device_attribute *attr,
			       const char *buf, size_t count)
{
	static const struct {
		const char * const str;
		uint8_t cmd;
		uint8_t flags;
	} words[] = {
		{"cancel",       EC_REBOOT_CANCEL, 0},
		{"ro",           EC_REBOOT_JUMP_RO, 0},
		{"rw",           EC_REBOOT_JUMP_RW, 0},
		{"cold",         EC_REBOOT_COLD, 0},
		{"disable-jump", EC_REBOOT_DISABLE_JUMP, 0},
		{"hibernate",    EC_REBOOT_HIBERNATE, 0},
		{"at-shutdown",  -1, EC_REBOOT_FLAG_ON_AP_SHUTDOWN},
	};
	struct ec_params_reboot_ec param;
	struct cros_ec_command msg = { 0 };
	int got_cmd = 0, offset = 0;
	int i;
	int ret;
	struct cros_ec_dev *ec = container_of(
			dev, struct cros_ec_dev, class_dev);

	param.flags = 0;
	while (1) {
		/* Find word to start scanning */
		while (buf[offset] & isspace(buf[offset]))
			offset++;
		if (!buf[offset])
			break;

		for (i = 0; i < ARRAY_SIZE(words); i++) {
			if (!strncasecmp(words[i].str, buf+offset,
					 strlen(words[i].str))) {
				if (words[i].flags) {
					param.flags |= words[i].flags;
				} else {
					param.cmd = words[i].cmd;
					got_cmd = 1;
				}
				break;
			}
		}

		/* On to the next word, if any */
		while (buf[offset] && !isspace(buf[offset]))
			offset++;
	}

	if (!got_cmd)
		return -EINVAL;

	msg.command = EC_CMD_REBOOT_EC + ec->cmd_offset;
	msg.outdata = (uint8_t *)&param;
	msg.outsize = sizeof(param);
	ret = cros_ec_cmd_xfer(ec->ec_dev, &msg);
	if (ret < 0)
		return ret;
	if (msg.result != EC_RES_SUCCESS) {
		dev_dbg(&ec->class_dev, "EC result %d\n", msg.result);
		return -EINVAL;
	}

	return count;
}

static ssize_t show_ec_version(struct device *dev,
			       struct device_attribute *attr, char *buf)
{
	static const char * const image_names[] = {"unknown", "RO", "RW"};
	struct ec_response_get_version r_ver;
	struct ec_response_get_chip_info r_chip;
	struct ec_response_board_version r_board;
	struct cros_ec_command msg = { 0 };
	char r_build_string[EC_HOST_PARAM_SIZE];
	int ret;
	int count = 0;
	struct cros_ec_dev *ec = container_of(
			dev, struct cros_ec_dev, class_dev);

	/* Get versions. RW may change. */
	msg.command = EC_CMD_GET_VERSION + ec->cmd_offset;
	msg.indata = (uint8_t *)&r_ver;
	msg.insize = sizeof(r_ver);
	ret = cros_ec_cmd_xfer(ec->ec_dev, &msg);
	if (ret < 0)
		return ret;
	if (msg.result != EC_RES_SUCCESS)
		return scnprintf(buf, PAGE_SIZE,
				 "ERROR: EC returned %d\n", msg.result);

	/* Strings should be null-terminated, but let's be sure. */
	r_ver.version_string_ro[sizeof(r_ver.version_string_ro) - 1] = '\0';
	r_ver.version_string_rw[sizeof(r_ver.version_string_rw) - 1] = '\0';
	count += scnprintf(buf + count, PAGE_SIZE - count,
			   "RO version:    %s\n", r_ver.version_string_ro);
	count += scnprintf(buf + count, PAGE_SIZE - count,
			   "RW version:    %s\n", r_ver.version_string_rw);
	count += scnprintf(buf + count, PAGE_SIZE - count,
			   "Firmware copy: %s\n",
			   (r_ver.current_image < ARRAY_SIZE(image_names) ?
			    image_names[r_ver.current_image] : "?"));

	/* Get build info. */
	msg.command = EC_CMD_GET_BUILD_INFO + ec->cmd_offset;
	msg.indata = (uint8_t *)r_build_string;
	msg.insize = sizeof(r_build_string);
	ret = cros_ec_cmd_xfer(ec->ec_dev, &msg);
	if (ret < 0)
		count += scnprintf(buf + count, PAGE_SIZE - count,
				   "Build info:    XFER ERROR %d\n", ret);
	else if (msg.result != EC_RES_SUCCESS)
		count += scnprintf(buf + count, PAGE_SIZE - count,
				   "Build info:    EC error %d\n", msg.result);
	else {
		r_build_string[sizeof(r_build_string) - 1] = '\0';
		count += scnprintf(buf + count, PAGE_SIZE - count,
				   "Build info:    %s\n", r_build_string);
	}

	/* Get chip info. */
	msg.command = EC_CMD_GET_CHIP_INFO + ec->cmd_offset;
	msg.indata = (uint8_t *)&r_chip;
	msg.insize = sizeof(r_chip);
	ret = cros_ec_cmd_xfer(ec->ec_dev, &msg);
	if (ret < 0)
		count += scnprintf(buf + count, PAGE_SIZE - count,
				   "Chip info:     XFER ERROR %d\n", ret);
	else if (msg.result != EC_RES_SUCCESS)
		count += scnprintf(buf + count, PAGE_SIZE - count,
				   "Chip info:     EC error %d\n", msg.result);
	else {
		r_chip.vendor[sizeof(r_chip.vendor) - 1] = '\0';
		r_chip.name[sizeof(r_chip.name) - 1] = '\0';
		r_chip.revision[sizeof(r_chip.revision) - 1] = '\0';
		count += scnprintf(buf + count, PAGE_SIZE - count,
				   "Chip vendor:   %s\n", r_chip.vendor);
		count += scnprintf(buf + count, PAGE_SIZE - count,
				   "Chip name:     %s\n", r_chip.name);
		count += scnprintf(buf + count, PAGE_SIZE - count,
				   "Chip revision: %s\n", r_chip.revision);
	}

	/* Get board version */
	msg.command = EC_CMD_GET_BOARD_VERSION + ec->cmd_offset;
	msg.indata = (uint8_t *)&r_board;
	msg.insize = sizeof(r_board);
	ret = cros_ec_cmd_xfer(ec->ec_dev, &msg);
	if (ret < 0)
		count += scnprintf(buf + count, PAGE_SIZE - count,
				   "Board version: XFER ERROR %d\n", ret);
	else if (msg.result != EC_RES_SUCCESS)
		count += scnprintf(buf + count, PAGE_SIZE - count,
				   "Board version: EC error %d\n", msg.result);
	else {
		count += scnprintf(buf + count, PAGE_SIZE - count,
				   "Board version: %d\n",
				   r_board.board_version);
	}

	return count;
}

static ssize_t show_ec_flashinfo(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
	struct ec_response_flash_info resp;
	struct cros_ec_command msg = { 0 };
	int ret;
	struct cros_ec_dev *ec = container_of(
			dev, struct cros_ec_dev, class_dev);

	/* The flash info shouldn't ever change, but ask each time anyway. */
	msg.command = EC_CMD_FLASH_INFO + ec->cmd_offset;
	msg.indata = (uint8_t *)&resp;
	msg.insize = sizeof(resp);
	ret = cros_ec_cmd_xfer(ec->ec_dev, &msg);
	if (ret < 0)
		return ret;
	if (msg.result != EC_RES_SUCCESS)
		return scnprintf(buf, PAGE_SIZE,
				 "ERROR: EC returned %d\n", msg.result);

	return scnprintf(buf, PAGE_SIZE,
			 "FlashSize %d\nWriteSize %d\n"
			 "EraseSize %d\nProtectSize %d\n",
			 resp.flash_size, resp.write_block_size,
			 resp.erase_block_size, resp.protect_block_size);
}

/* Module initialization */

static DEVICE_ATTR(reboot, S_IWUSR | S_IRUGO, show_ec_reboot, store_ec_reboot);
static DEVICE_ATTR(version, S_IRUGO, show_ec_version, NULL);
static DEVICE_ATTR(flashinfo, S_IRUGO, show_ec_flashinfo, NULL);

static struct attribute *cros_ec_attrs[] = {
	&dev_attr_reboot.attr,
	&dev_attr_version.attr,
	&dev_attr_flashinfo.attr,
	NULL,
};

ATTRIBUTE_GROUPS(cros_ec);

static struct class cros_class = {
	.owner          = THIS_MODULE,
	.name           = CROS_CLASS_NAME,
	.dev_groups     = cros_ec_groups,
};


/* Basic communication */
static int ec_get_version(struct cros_ec_dev *ec, char *str, int maxlen)
{
	struct ec_response_get_version resp;
	static const char * const current_image_name[] = {
		"unknown", "read-only", "read-write", "invalid",
	};
	struct cros_ec_command msg = {
		.version = 0,
		.command = EC_CMD_GET_VERSION,
		.outdata = NULL,
		.outsize = 0,
		.indata = (uint8_t *)&resp,
		.insize = sizeof(resp),
	};
	int ret;

	ret = cros_ec_cmd_xfer(ec->ec_dev, &msg);
	if (ret < 0)
		return ret;
	if (msg.result != EC_RES_SUCCESS) {
		snprintf(str, maxlen,
			 "%s\nUnknown EC version: EC returned %d\n",
			 CROS_EC_DEV_VERSION, msg.result);
		return 0;
	}
	if (resp.current_image >= ARRAY_SIZE(current_image_name))
		resp.current_image = 3; /* invalid */
	snprintf(str, maxlen, "%s\n%s\n%s\n\%s\n", CROS_EC_DEV_VERSION,
		 resp.version_string_ro, resp.version_string_rw,
		 current_image_name[resp.current_image]);

	return 0;
}

/* Device file ops */
static int ec_device_open(struct inode *inode, struct file *filp)
{

	struct cros_ec_dev *ec = container_of(inode->i_cdev,
			struct cros_ec_dev, cdev);
	filp->private_data = ec;
	get_device(&ec->class_dev);
	return 0;
}

static int ec_device_release(struct inode *inode, struct file *filp)
{
	struct cros_ec_dev *ec = filp->private_data;
	put_device(&ec->class_dev);
	return 0;
}

static ssize_t ec_device_read(struct file *filp, char __user *buffer,
			      size_t length, loff_t *offset)
{
	struct cros_ec_dev *ec = filp->private_data;
	char msg[sizeof(struct ec_response_get_version) +
		 sizeof(CROS_EC_DEV_VERSION)];
	size_t count;
	int ret;

	if (*offset != 0)
		return 0;

	ret = ec_get_version(ec, msg, sizeof(msg));
	if (ret)
		return ret;
	count = min(length, strlen(msg));

	if (copy_to_user(buffer, msg, count))
		return -EFAULT;

	*offset += count;
	return count;
}


/* Ioctls */
static long ec_device_ioctl_xcmd(struct cros_ec_dev *ec, void __user *argp)
{
	long ret;
	struct cros_ec_command s_cmd;
	uint8_t *user_indata;
	uint8_t buf[EC_PROTO2_MAX_PARAM_SIZE]; /* FIXME: crbug.com/399057 */

	if (copy_from_user(&s_cmd, argp, sizeof(s_cmd)))
		return -EFAULT;
	if (s_cmd.outsize &&
	    copy_from_user(&buf, (void __user *)s_cmd.outdata, sizeof(buf)))
		return -EFAULT;

	user_indata = s_cmd.indata;
	s_cmd.command += ec->cmd_offset;
	s_cmd.indata = buf;
	s_cmd.outdata = buf;
	ret = cros_ec_cmd_xfer(ec->ec_dev, &s_cmd);
	s_cmd.indata = user_indata;

	/* Only copy data to userland if data was received. */
	if (ret > 0 && s_cmd.insize) {
		unsigned size = ret;

		size = min(size, s_cmd.insize);
		if (copy_to_user((void __user *)s_cmd.indata, buf, size))
			return -EFAULT;
	}
	if (copy_to_user(argp, &s_cmd, sizeof(s_cmd)))
		return -EFAULT;

	return ret;
}

static long ec_device_ioctl_readmem(struct cros_ec_dev *ec,
				    void __user *argp)
{
	struct cros_ec_device *ec_dev = ec->ec_dev;
	struct cros_ec_readmem s_mem;
	char buf[EC_MEMMAP_SIZE];
	long num;

	/* Not every platform supports direct reads */
	if (!ec_dev->cmd_readmem)
		return -ENOTTY;

	if (copy_from_user(&s_mem, argp, sizeof(s_mem)))
		return -EFAULT;
	num = ec_dev->cmd_readmem(ec_dev, s_mem.offset, s_mem.bytes, buf);
	if (num <= 0)
		return num;
	if (copy_to_user((void __user *)s_mem.buffer, buf, num))
		return -EFAULT;
	return num;
}

static long ec_device_ioctl(struct file *filp, unsigned int cmd,
			    unsigned long arg)
{
	void __user *argp = (void __user *)arg;
	struct cros_ec_dev *ec = filp->private_data;

	if (_IOC_TYPE(cmd) != CROS_EC_DEV_IOC)
		return -ENOTTY;

	switch (cmd) {
	case CROS_EC_DEV_IOCXCMD:
		return ec_device_ioctl_xcmd(ec, argp);
		break;
	case CROS_EC_DEV_IOCRDMEM:
		return ec_device_ioctl_readmem(ec, argp);
		break;
	}

	return -ENOTTY;
}

#ifdef CONFIG_COMPAT
struct compat_cros_ec_command {
	uint32_t version;
	uint32_t command;
	compat_uptr_t outdata;
	uint32_t outsize;
	compat_uptr_t indata;
	uint32_t insize;
	uint32_t result;
};

struct compat_cros_ec_readmem {
	uint32_t offset;
	uint32_t bytes;
	compat_uptr_t buffer;
};

#define CROS_EC_DEV_COMPAT_IOCXCMD  _IOWR(':', 0, struct compat_cros_ec_command)
#define CROS_EC_DEV_COMPAT_IOCRDMEM _IOWR(':', 1, struct compat_cros_ec_readmem)

static long ec_device_compat_ioctl_readmem(struct cros_ec_dev *ec,
					   void __user *argp)
{
	struct compat_cros_ec_readmem compat_s_mem;
	struct cros_ec_device *ec_dev = ec->ec_dev;
	char buf[EC_MEMMAP_SIZE];
	long num;

	/* Not every platform supports direct reads */
	if (!ec_dev->cmd_readmem)
		return -ENOTTY;

	if (copy_from_user(&compat_s_mem, argp, sizeof(compat_s_mem)))
		return -EFAULT;

	num = ec_dev->cmd_readmem(ec_dev, compat_s_mem.offset,
				  compat_s_mem.bytes, buf);
	if (num <= 0)
		return num;

	if (copy_to_user(compat_ptr(compat_s_mem.buffer), buf, num))
		return -EFAULT;
	return num;
}

static long ec_device_compat_ioctl_xcmd(struct cros_ec_dev *ec,
					void __user *argp)
{
	long ret;
	struct cros_ec_command s_cmd;
	struct compat_cros_ec_command compat_s_cmd;
	uint8_t buf[EC_PROTO2_MAX_PARAM_SIZE]; /* FIXME: crbug.com/399057 */

	if (copy_from_user(&compat_s_cmd, argp, sizeof(compat_s_cmd)))
		return -EFAULT;

	s_cmd.version = compat_s_cmd.version;
	s_cmd.command = compat_s_cmd.command + ec->cmd_offset;
	s_cmd.insize = compat_s_cmd.insize;
	s_cmd.outsize = compat_s_cmd.outsize;

	if (s_cmd.outsize &&
	    copy_from_user(&buf, compat_ptr(compat_s_cmd.outdata), sizeof(buf)))
		return -EFAULT;

	s_cmd.indata = buf;
	s_cmd.outdata = buf;
	ret = cros_ec_cmd_xfer(ec->ec_dev, &s_cmd);

	compat_s_cmd.result = s_cmd.result;

	/* Only copy data to userland if data was received. */
	if (ret > 0 && s_cmd.insize) {
		unsigned size = ret;
		size = min(size, s_cmd.insize);
		if (copy_to_user(compat_ptr(compat_s_cmd.indata), buf, size))
			return -EFAULT;
	}

	if (copy_to_user(argp, &compat_s_cmd, sizeof(compat_s_cmd)))
		return -EFAULT;

	return ret;
}

static long ec_device_compat_ioctl(struct file *filp, unsigned int cmd,
				   unsigned long arg)
{
	struct cros_ec_dev *ec = filp->private_data;
	void __user
	*argp = (void __user *)arg;
	switch (cmd) {
	case CROS_EC_DEV_COMPAT_IOCXCMD:
		return ec_device_compat_ioctl_xcmd(ec, argp);
		break;
	case CROS_EC_DEV_COMPAT_IOCRDMEM:
		return ec_device_compat_ioctl_readmem(ec, argp);
		break;
	}
	return -ENOTTY;
}
#endif /* CONFIG_COMPAT */

/* Module initialization */
static const struct file_operations fops = {
	.open = ec_device_open,
	.release = ec_device_release,
	.read = ec_device_read,
	.unlocked_ioctl = ec_device_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = ec_device_compat_ioctl,
#endif
};

static void __remove(struct device *dev)
{
	struct cros_ec_dev *ec = container_of(
			dev, struct cros_ec_dev, class_dev);
	if (ec->cdev.owner)
		cdev_del(&ec->cdev);

	ec_dev_lightbar_remove(ec);

	kfree(ec);
}

static int ec_device_probe(struct platform_device *pdev)
{
	int retval = -ENOMEM;
	struct device *dev = &pdev->dev;
	struct cros_ec_platform *ec_platform = dev_get_platdata(dev);
	dev_t devno = MKDEV(ec_major, pdev->id);

	struct cros_ec_dev *ec = kzalloc(sizeof(*ec), GFP_KERNEL);
	if (ec == NULL) {
		dev_err(&pdev->dev, ": failed to allocate memory\n");
		return retval;
	}

	dev_set_drvdata(dev, ec);
	ec->ec_dev = dev_get_drvdata(dev->parent);
	ec->cmd_offset = ec_platform->cmd_offset;
	/* Instantiate it (and remember the EC) */
	cdev_init(&ec->cdev, &fops);
	ec->cdev.owner = THIS_MODULE;

	retval = cdev_add(&ec->cdev, devno, 1);
	if (retval) {
		dev_err(dev, ": failed to add character device\n");
		goto cdev_add_failed;
	}
	/* class device member */
	ec->class_dev.devt = ec->cdev.dev;
	ec->class_dev.class = &cros_class;
	ec->class_dev.parent = dev;
	ec->class_dev.release = __remove;
	retval = dev_set_name(&ec->class_dev, "%s", ec_platform->ec_name);
	if (retval) {
		dev_err(dev, "dev_set_name failed => %d\n", retval);
		goto set_named_failed;
	}

	retval = device_register(&ec->class_dev);
	if (retval) {
		dev_err(dev, "device_register failed => %d\n", retval);
		goto dev_reg_failed;
	}

	get_device(&ec->class_dev);


	/* Initialize extra interfaces */
	/* TODO(gwendal): Workaround for crbug/412434 */
	if (pdev->id == 0)
		ec_dev_lightbar_init(ec);

	return 0;
dev_reg_failed:
set_named_failed:
	dev_set_drvdata(dev, NULL);
	cdev_del(&ec->cdev);
cdev_add_failed:
	kfree(ec);
	return retval;

}

static int ec_device_remove(struct platform_device *pdev)
{
	struct cros_ec_dev *ec = dev_get_drvdata(&pdev->dev);
	device_unregister(&ec->class_dev);
	put_device(&ec->class_dev);
	return 0;
}

static struct platform_driver cros_ec_dev_driver = {
	.driver = {
		.name = "cros-ec-dev",
		.owner = THIS_MODULE,
	},
	.probe = ec_device_probe,
	.remove = ec_device_remove,
};

static int __init cros_ec_dev_init(void)
{
	int ret;
	dev_t dev = 0;

	ret  = class_register(&cros_class);
	if (ret) {
		pr_err(CROS_EC_DEV_NAME ": failed to register device class\n");
		goto failed_class;
	}

	/* Get a range of minor numbers (starting with 0) to work with */
	ret = alloc_chrdev_region(&dev, 0, CROS_MAX_DEV, CROS_EC_DEV_NAME);
	if (ret < 0) {
		pr_err(CROS_EC_DEV_NAME ": alloc_chrdev_region() failed\n");
		goto failed_chrdevreg;
	}
	ec_major = MAJOR(dev);

	/* Register the driver */
	ret = platform_driver_register(&cros_ec_dev_driver);
	if (ret < 0) {
		pr_warn(CROS_EC_DEV_NAME ": can't register driver: %d\n", ret);
		goto failed_devreg;
	}
	return 0;

failed_devreg:
	unregister_chrdev_region(MKDEV(ec_major, 0), CROS_MAX_DEV);
failed_chrdevreg:
	class_unregister(&cros_class);
failed_class:
	return ret;
}

static void __exit cros_ec_dev_exit(void)
{
	platform_driver_unregister(&cros_ec_dev_driver);
	unregister_chrdev_region(MKDEV(ec_major, 0), CROS_MAX_DEV);
	class_unregister(&cros_class);
}

module_init(cros_ec_dev_init);
module_exit(cros_ec_dev_exit);

MODULE_AUTHOR("Bill Richardson <wfrichar@chromium.org>");
MODULE_DESCRIPTION("Userspace interface to the Chrome OS Embedded Controller");
MODULE_VERSION("1.0");
MODULE_LICENSE("GPL");
