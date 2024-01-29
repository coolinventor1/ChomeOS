// SPDX-License-Identifier: GPL-2.0
/*
 * UCSI driver for usermode implementations (for testing).
 *
 * Copyright 2023 Google LLC.
 * Author: Abhishek Pandit-Subedi <abhishekpandit@google.com>
 */

#include <linux/acpi.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_data/cros_ec_commands.h>
#include <linux/platform_data/cros_usbpd_notify.h>
#include <linux/platform_data/cros_ec_proto.h>
#include <linux/cdev.h>
#include <linux/container_of.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/mod_devicetable.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/poll.h>
#include <linux/wait.h>

#include "ucsi.h"

#define DRV_NAME "ucsi-cros"

struct um_message_skeleton {
	uint8_t type;
	uint32_t offset;
	uint32_t data_length;
	uint8_t data[];
} __packed;

struct um_message_list_entry {
	struct list_head list;
	uint32_t message_length;
	struct um_message_skeleton message;
} __packed;

#define MAX_DATA_SIZE 256
#define MAX_MESSAGE_DATA_SIZE                                                  \
	(MAX_DATA_SIZE + sizeof(struct um_message_skeleton))

struct ucsi_cros_data {
	struct device *dev;
	struct ucsi *ucsi;
	struct completion complete;
	unsigned long flags;

	// Lock access between device and driver access.
	// Always hold this when modifying lists and responses.
	struct mutex lock;
/*
	struct class *c;
	struct device *d;
	struct cdev cdev;
	struct file *fd;

	// Data waiting to be read (from userspace).
	struct wait_queue_head read_q;
	struct list_head read_list;

	// Data waiting to be written (from userspace).
	struct completion wait_rsp;
	struct um_message_list_entry *rsp;
*/
	struct work_struct work;
	uint8_t work_type;

// Platform-specific data for the Chrome OS EC Type C controller. */
	struct cros_ec_device *ec;
	struct notifier_block nb;

	bool ucsi_cmd_supported;
	unsigned int pd_ctrl_ver;
};
/*
#define UM_TEST_MESSAGE_NOTIFY 0x1
#define UM_TEST_MESSAGE_READ 0x2
#define UM_TEST_MESSAGE_READ_RSP 0x3
#define UM_TEST_MESSAGE_WRITE 0x4
#define UM_TEST_MESSAGE_USERSPACE_READY 0x5
#define UM_TEST_MESSAGE_USERSPACE_CLOSING 0x6
*/

static int ucsi_cros_read(struct ucsi *ucsi, unsigned int offset, void *val,
			     size_t val_len)
{
	struct ucsi_cros_data *udata = ucsi_get_drvdata(ucsi);
	struct um_message_list_entry *msg;
	struct ec_response_usb_pd_mux_info resp;
	struct ec_params_usb_pd_mux_info req = {
		.port = 0,
	};
	int ret = 0;
	// TODO: populate EC cmd
	ret = cros_ec_cmd(udata->ec, 0, EC_CMD_USB_PD_MUX_INFO,
			  &req, sizeof(req), &resp, sizeof(resp));
	if (ret < 0) {
		dev_warn(udata->dev, "Failed to send EC message");
		return ret;
	}
	memcpy(val, &resp, val_len);

/*
	// Send message to userspace and wait for response.
	mutex_lock(&udata->lock);
	list_add_tail(&msg->list, &udata->read_list);
	mutex_unlock(&udata->lock);
	wake_up_interruptible(&udata->read_q);
	if (!wait_for_completion_timeout(&udata->wait_rsp, 60 * HZ))
		return -ETIMEDOUT;

	// If we got a response, validate it.
	mutex_lock(&udata->lock);
	msg = udata->rsp;
	udata->rsp = NULL;
	mutex_unlock(&udata->lock);

	if (msg && msg->message.type == UM_TEST_MESSAGE_READ_RSP &&
	    msg->message.offset == offset) {
		memcpy(val, msg->message.data, msg->message.data_length);
	} else {
		pr_err("Read response but with invalid data\n");
		ret = -EFAULT;
	}*/

	devm_kfree(udata->dev, msg);

	return ret;
}

static int ucsi_cros_async_write(struct ucsi *ucsi, unsigned int offset,
				    const void *val, size_t val_len)
{
	struct ucsi_cros_data *udata = ucsi_get_drvdata(ucsi);
	struct ec_response_usb_pd_mux_info resp;
	struct ec_params_usb_pd_mux_info req;
	int ret;

	if (val_len > MAX_DATA_SIZE) {
		pr_err("Can't write %d bytes. Too big.\n", (int)val_len);
		return -EINVAL;
	}

	ret = cros_ec_cmd(udata->ec, 0, EC_CMD_USB_PD_MUX_INFO,
			  &req, sizeof(req), &resp, sizeof(resp));
	if (ret < 0) {
		dev_warn(udata->dev, "Failed to send EC message");
		return ret;
	}

	/*
	msg = devm_kzalloc(udata->dev,
			   (val_len + sizeof(struct um_message_list_entry)) * 2,
			   GFP_KERNEL);
	if (!msg)
		return -ENOMEM;

	msg->message_length = val_len + sizeof(struct um_message_skeleton);
	msg->message.type = UM_TEST_MESSAGE_WRITE;
	msg->message.offset = offset;
	msg->message.data_length = val_len;
	memcpy(msg->message.data, val, val_len);

	// Send message to userspace and complete.
	mutex_lock(&udata->lock);
	list_add_tail(&msg->list, &udata->read_list);
	mutex_unlock(&udata->lock);

	wake_up_interruptible(&udata->read_q);*/

	return 0;
}

static int ucsi_cros_sync_write(struct ucsi *ucsi, unsigned int offset,
				   const void *val, size_t val_len)
{
	struct ucsi_cros_data *udata = ucsi_get_drvdata(ucsi);
	int ret;

	set_bit(COMMAND_PENDING, &udata->flags);

	ret = ucsi_cros_async_write(ucsi, offset, val, val_len);
	if (ret)
		goto out;

	if (!wait_for_completion_timeout(&udata->complete, 60 * HZ))
		ret = -ETIMEDOUT;

out:
	clear_bit(COMMAND_PENDING, &udata->flags);
	return ret;
}

static void ucsi_cros_notify(struct ucsi_cros_data *udata)
{
	u32 cci;
	int ret;

	ret = ucsi_cros_read(udata->ucsi, UCSI_CCI, &cci, sizeof(cci));
	if (ret)
		return;

	if (UCSI_CCI_CONNECTOR(cci))
		ucsi_connector_change(udata->ucsi, UCSI_CCI_CONNECTOR(cci));

	if (test_bit(COMMAND_PENDING, &udata->flags) &&
	    cci & (UCSI_CCI_ACK_COMPLETE | UCSI_CCI_COMMAND_COMPLETE))
		complete(&udata->complete);
}

struct ucsi_operations ucsi_cros_ops = {
	.read = ucsi_cros_read,
	.async_write = ucsi_cros_async_write,
	.sync_write = ucsi_cros_sync_write,
};

/*

ssize_t ucsi_cros_device_read(struct file *fd, char __user *ubuf,
				 size_t buf_len, loff_t *offset)
{
	struct um_message_list_entry *msg;
	struct ucsi_cros_data *udata = fd->private_data;
	ssize_t bytes_read;

	if (udata == NULL)
		return -ENOENT;

	if (buf_len < sizeof(struct um_message_skeleton))
		return -ENOMEM;

	mutex_lock(&udata->lock);

	// Check if we need to block.
	if (list_empty(&udata->read_list)) {
		// Non-blocking should exit right here.
		if (fd->f_flags & O_NONBLOCK) {
			mutex_unlock(&udata->lock);
			return -EWOULDBLOCK;
		}

		mutex_unlock(&udata->lock);

		// Otherwise, wait on the read_q.
		wait_event_interruptible(udata->read_q,
					 !list_empty(&udata->read_list));

		mutex_lock(&udata->lock);
	}

	if (!list_empty(&udata->read_list)) {
		// Grab the message
		msg = list_first_entry(&udata->read_list,
				       struct um_message_list_entry, list);
		list_del(&msg->list);
		mutex_unlock(&udata->lock);

		bytes_read = msg->message_length;
		if (bytes_read > buf_len)
			bytes_read = buf_len;

		if (bytes_read > MAX_MESSAGE_DATA_SIZE ||
		    copy_to_user(ubuf, &(msg->message), bytes_read) != 0) {
			pr_err("Failed to copy %d bytes to userspace\n",
			       (int)bytes_read);
			bytes_read = -EFAULT;
		}

		// Free message and return bytes read.
		devm_kfree(udata->dev, msg);
		return bytes_read;
	}
	mutex_unlock(&udata->lock);

	return 0;
}
ssize_t ucsi_cros_device_write(struct file *fd, const char __user *ubuf,
				  size_t buf_len, loff_t *offset)
{
	struct ucsi_cros_data *udata = fd->private_data;
	ssize_t bytes_written;
	struct um_message_list_entry *msg;

	if (udata == NULL)
		return -ENOENT;

	if (buf_len > MAX_MESSAGE_DATA_SIZE) {
		pr_err("Input buffer is too large %d\n", (int)buf_len);
		return -EINVAL;
	}

	if (buf_len <= sizeof(struct um_message_skeleton)) {
		bytes_written = sizeof(struct um_message_list_entry);
	} else {
		// Difference between message skeleton and list entry.
		bytes_written = buf_len + sizeof(struct um_message_list_entry) -
				sizeof(struct um_message_skeleton);
	}

	msg = devm_kzalloc(udata->dev, bytes_written * 2, GFP_KERNEL);
	if (!msg)
		return -ENOMEM;

	if (copy_from_user(&(msg->message), ubuf, buf_len) != 0) {
		pr_err("Failed to copy %d bytes from user\n", (int)buf_len);
		return -EFAULT;
	}

	// Validate the input data. We only expect notify + read_rsp so
	// data_length must match allocated buffer.
	if (buf_len !=
	    msg->message.data_length + sizeof(struct um_message_skeleton)) {
		pr_err("Message from userspace bad: Want %u vs actual %d\n",
		       (msg->message.data_length +
			sizeof(struct um_message_skeleton)),
		       (int)bytes_written);
		devm_kfree(udata->dev, msg);
		return -EINVAL;
	}

	msg->message_length = buf_len;

	// Handle messages
	switch (msg->message.type) {
	case UM_TEST_MESSAGE_NOTIFY:
		mutex_lock(&udata->lock);
		udata->work_type = msg->message.type;
		mutex_unlock(&udata->lock);

		devm_kfree(udata->dev, msg);
		schedule_work(&udata->work);
		break;
	case UM_TEST_MESSAGE_READ_RSP:
		mutex_lock(&udata->lock);
		udata->rsp = msg;
		mutex_unlock(&udata->lock);

		complete(&udata->wait_rsp);
		break;
	case UM_TEST_MESSAGE_USERSPACE_READY:
		mutex_lock(&udata->lock);
		udata->work_type = msg->message.type;
		mutex_unlock(&udata->lock);

		devm_kfree(udata->dev, msg);
		schedule_work(&udata->work);
		break;
	case UM_TEST_MESSAGE_USERSPACE_CLOSING:
		mutex_lock(&udata->lock);
		udata->work_type = msg->message.type;
		mutex_unlock(&udata->lock);

		devm_kfree(udata->dev, msg);
		schedule_work(&udata->work);
	default:
		pr_err("Not expecting a write of type %d", msg->message.type);
		devm_kfree(udata->dev, msg);
		break;
	}

	return bytes_written;
}

__poll_t ucsi_cros_device_poll(struct file *fd,
				  struct poll_table_struct *pts)
{
	struct ucsi_cros_data *udata = fd->private_data;
	__poll_t mask = 0;

	if (udata) {
		poll_wait(fd, &udata->read_q, pts);
		mask |= POLLIN | POLLOUT;
	}

	return mask;
}

static int ucsi_cros_device_open(struct inode *inode, struct file *fd)
{
	int ret = 0;

	struct ucsi_cros_data *udata =
		container_of(inode->i_cdev, struct ucsi_cros_data, cdev);

	if (!udata) {
		pr_err("Couldn't access private data from inode.\n");
		return -EINVAL;
	}

	if (udata->ucsi) {
		pr_err("Tried to re-register UCSI without disconnecting\n");
		return -EALREADY;
	}

	// Save file + assign private data.
	udata->fd = fd;
	fd->private_data = udata;

	return ret;
}

static int ucsi_cros_ec_ready(struct ucsi_cros_data *udata)
{
	int ret;

	udata->ucsi = ucsi_create(udata->dev, &ucsi_cros_ops);
	if (IS_ERR(udata->ucsi))
		return PTR_ERR(udata->ucsi);

	ucsi_set_drvdata(udata->ucsi, udata);

	ret = ucsi_register(udata->ucsi);
	if (ret) {
		ucsi_destroy(udata->ucsi);
		udata->ucsi = NULL;
	}

	return ret;
}

static int ucsi_cros_device_closing(struct ucsi_cros_data *udata)
{
	ucsi_unregister(udata->ucsi);
	ucsi_destroy(udata->ucsi);
	udata->ucsi = NULL;

	return 0;
}
static int ucsi_cros_device_release(struct inode *inode, struct file *fd)
{
	struct ucsi_cros_data *udata =
		container_of(inode->i_cdev, struct ucsi_cros_data, cdev);

	if (!udata) {
		pr_err("Couldn't access private data from inode.");
		return -EINVAL;
	}

	// Clear fd first since it's no longer valid for traffic.
	udata->fd = NULL;

	if (udata->ucsi)
		ucsi_cros_device_closing(udata);

	return 0;
}

static void ucsi_cros_work(struct work_struct *work)
{
	struct ucsi_cros_data *udata =
		container_of(work, struct ucsi_cros_data, work);
	uint8_t work_type;

	mutex_lock(&udata->lock);
	work_type = udata->work_type;
	udata->work_type = 0;
	mutex_unlock(&udata->lock);

	switch (work_type) {
	case UM_TEST_MESSAGE_NOTIFY:
		ucsi_cros_notify(udata);
		break;
	case UM_TEST_MESSAGE_USERSPACE_READY:
		ucsi_cros_device_ready(udata);
		break;
	case UM_TEST_MESSAGE_USERSPACE_CLOSING:
		ucsi_cros_device_closing(udata);
		break;

	// Do nothing
	default:
		break;
	}
}


const struct file_operations ucsi_cros_fops = {
	.read = ucsi_cros_device_read,
	.write = ucsi_cros_device_write,
	.poll = ucsi_cros_device_poll,
	.open = ucsi_cros_device_open,
	.release = ucsi_cros_device_release,
};

static int ucsi_cros_probe(struct platform_device *pdev)
{
	struct ucsi_cros_data *udata;
	dev_t dev_num;
	int ret;

	pr_info("Probed ucsi_cros");

	// Allocate and init our data.
	udata = devm_kzalloc(&pdev->dev, sizeof(*udata), GFP_KERNEL);
	if (!udata)
		return -ENOMEM;

	init_completion(&udata->complete);
	init_completion(&udata->wait_rsp);
	init_waitqueue_head(&udata->read_q);
	INIT_WORK(&udata->work, ucsi_cros_work);
	INIT_LIST_HEAD(&udata->read_list);
	mutex_init(&udata->lock);

	udata->dev = &pdev->dev;
	platform_set_drvdata(pdev, udata);

	// Initialize character device.
	cdev_init(&udata->cdev, &ucsi_cros_fops);

	// Dynamic major allocation.
	ret = alloc_chrdev_region(&dev_num, 0, 1, CHARDEV_NAME);
	if (ret) {
		pr_err("Failed to allocate chrdev region\n");
		return ret;
	}

	udata->c = class_create(THIS_MODULE, "um_test");
	if (!udata->c)
		return -ENOMEM;

	// Add a new character device.
	ret = cdev_add(&udata->cdev, dev_num, 1);
	if (ret) {
		pr_err("Failed to add cdev\n");
		return ret;
	}

	udata->d = device_create(udata->c, udata->dev, dev_num, udata,
				 "ucsi_cros-%d", 0);
	if (!udata->d) {
		pr_err("Failed to create device\n");
		return ERR_PTR(udata->d);
	}

	return 0;
}

static int ucsi_cros_remove(struct platform_device *pdev)
{
	pr_err("Removed ucsi_cros");

	// struct ucsi_cros_data *udata = platform_get_drvdata(pdev);
	// TODO - clean up
	// if (udata) {
	// }
	return 0;
}
static struct platform_device_id ucsi_cros_id_table[] = {
	{ .name = "ucsi_cros_device", .driver_data = NULL },
	{},
};

static struct platform_driver ucsi_cros_driver = {
	.driver = {
		.name = "ucsi_cros",
	},
	.probe = ucsi_cros_probe,
	.remove = ucsi_cros_remove,
	.id_table = ucsi_cros_id_table,
};

static struct platform_device fixed_pdev = {
	.name = "ucsi_cros_device",
};

static int ucsi_cros_init(void)
{
	int ret = platform_device_register(&fixed_pdev);

	if (ret)
		return ret;

	// Register platform driver which will probe the fixed device.
	return platform_driver_probe(&ucsi_cros_driver, ucsi_cros_probe);
}

module_init(ucsi_cros_init);*/

MODULE_AUTHOR("Pavan Holla <pholla@google.com>");
MODULE_DESCRIPTION("UCSI ChromeOS EC Interface Driver");
MODULE_LICENSE("GPL v2");

#ifdef CONFIG_ACPI
static const struct acpi_device_id ucsi_cros_acpi_id[] = {
	{ "GOOG0014", 0 },
	{}
};
MODULE_DEVICE_TABLE(acpi, ucsi_cros_acpi_id);
#endif

#ifdef CONFIG_OF
static const struct of_device_id ucsi_cros_of_match[] = {
	{ .compatible = "google,cros-ec-ucsi", },
	{}
};
MODULE_DEVICE_TABLE(of, ucsi_cros_of_match);
#endif

static int ucsi_cros_get_cmd_version(struct ucsi_cros_data *udata)
{
	struct ec_params_get_cmd_versions_v1 req_v1;
	struct ec_response_get_cmd_versions resp;
	int ret;

	/* We're interested in the PD control command version. */
	req_v1.cmd = EC_CMD_USB_PD_CONTROL;
	ret = cros_ec_cmd(udata->ec, 1, EC_CMD_GET_CMD_VERSIONS,
			  &req_v1, sizeof(req_v1), &resp, sizeof(resp));
	if (ret < 0)
		return ret;

	if (resp.version_mask & EC_VER_MASK(2))
		udata->pd_ctrl_ver = 2;
	else if (resp.version_mask & EC_VER_MASK(1))
		udata->pd_ctrl_ver = 1;
	else
		udata->pd_ctrl_ver = 0;

	dev_dbg(udata->dev, "PD Control has version mask 0x%02x\n",
		udata->pd_ctrl_ver & 0xff);

	return 0;
}

static void ucsi_cros_work(struct work_struct *work)
{
	struct ucsi_cros_data *udata= container_of(work, struct ucsi_cros_data, work);
	dev_warn(udata->dev, __func__);
	ucsi_cros_notify(udata);
}

static int ucsi_cros_event(struct notifier_block *nb,
			       unsigned long host_event, void *_notify)
{
	struct ucsi_cros_data *udata= container_of(nb, struct ucsi_cros_data, nb);

	dev_info(udata->dev, __func__);
	flush_work(&udata->work);
	schedule_work(&udata->work);

	return NOTIFY_OK;
}

static int ucsi_cros_probe(struct platform_device *pdev)
{
	struct cros_ec_dev *ec_dev = NULL;
	struct device *dev = &pdev->dev;
	struct ucsi_cros_data *udata;
	int ret;

	pr_info("Probed ucsi_cros");
	udata = devm_kzalloc(dev, sizeof(*udata), GFP_KERNEL);
	if (!udata)
		return -ENOMEM;

	udata->dev = dev;

	udata->ec = dev_get_drvdata(pdev->dev.parent);
	if (!udata->ec) {
		dev_err(dev, "couldn't find parent EC device\n");
		return -ENODEV;
	}

	platform_set_drvdata(pdev, udata);

	ret = ucsi_cros_get_cmd_version(udata);
	if (ret < 0) {
		dev_err(dev, "failed to get PD command version info\n");
		return ret;
	}

	ec_dev = dev_get_drvdata(&udata->ec->ec->dev);
	udata->ucsi_cmd_supported = !!cros_ec_check_features(ec_dev, EC_FEATURE_TYPEC_CMD);

	INIT_WORK(&udata->work, ucsi_cros_work);

	udata->nb.notifier_call = ucsi_cros_event;
	ret = cros_usbpd_register_notify(&udata->nb);
	// TODO: maybe a new driver is needed here?
	if (ret < 0)
		goto unregister_ports;

	udata->ucsi = ucsi_create(udata->dev, &ucsi_cros_ops);
	if (IS_ERR(udata->ucsi))
		goto unregister_ports;

	ucsi_set_drvdata(udata->ucsi, udata);

	ret = ucsi_register(udata->ucsi);
	if (ret) {
		ucsi_destroy(udata->ucsi);
		udata->ucsi = NULL;
		goto unregister_ports;
	}

	return 0;

unregister_ports:
	// handle error
	return ret;
}

static int __maybe_unused ucsi_cros_suspend(struct device *dev)
{
	struct ucsi_cros_data *udata= dev_get_drvdata(dev);

	cancel_work_sync(&udata->work);

	if (udata->ucsi) {
		ucsi_unregister(udata->ucsi);
		ucsi_destroy(udata->ucsi);
		udata->ucsi = NULL;
	}

	return 0;
}

static int __maybe_unused ucsi_cros_resume(struct device *dev)
{
	struct ucsi_cros_data *udata= dev_get_drvdata(dev);

	/* Refresh port state. */
	
	schedule_work(&udata->work);

	return 0;
}

static const struct dev_pm_ops ucsi_cros_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(ucsi_cros_suspend, ucsi_cros_resume)
};

static struct platform_driver ucsi_cros_driver = {
	.driver	= {
		.name = DRV_NAME,
		.acpi_match_table = ACPI_PTR(ucsi_cros_acpi_id),
		.of_match_table = of_match_ptr(ucsi_cros_of_match),
		.pm = &ucsi_cros_pm_ops,
	},
	.probe = ucsi_cros_probe,
};

module_platform_driver(ucsi_cros_driver);