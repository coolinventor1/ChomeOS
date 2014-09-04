/*
 * cros_ec_pd - Chrome OS EC Power Delivery Device Driver
 *
 * Copyright (C) 2014 Google, Inc
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * This driver uses the Chrome OS EC byte-level message-based protocol for
 * communicating the keyboard state (which keys are pressed) from a keyboard EC
 * to the AP over some bus (such as i2c, lpc, spi).  The EC does debouncing,
 * but everything else (including deghosting) is done here.  The main
 * motivation for this is to keep the EC firmware as simple as possible, since
 * it cannot be easily upgraded and EC flash/IRAM space is relatively
 * expensive.
 */

#include <linux/acpi.h>
#include <linux/firmware.h>
#include <linux/kernel.h>
#include <linux/mfd/cros_ec.h>
#include <linux/module.h>

static struct cros_ec_device *cros_ec;

#define DEV_ID_EC 0
#define DEV_ID_PD_MCU 1

#define PD_DEVICE_ID_TEST 0
#define PD_DEVICE_ID_TEST1 1 
#define PD_DEVICE_ID_TEST2 2
#define PD_DEVICE_ID_TEST3 3
#define PD_DEVICE_ID_TEST4 33

#define TEST_FIRMWARE_FILE "ec_zinger_gold_rw.bin"

struct cros_ec_pd_firmware_image {
	uint8_t  dev_id;
	uint8_t hash[20];
	char *filename;
};

/* PD image size is 16k minus 32 bits for the RW hash */
#define PD_RW_IMAGE_SIZE (16 * 1024 - 32)
/* SHA1 PD hash -- 20 bytes */
#define PD_HASH_SIZE 20

static struct cros_ec_pd_firmware_image firmware_images[] = {
	{ .dev_id = PD_DEVICE_ID_TEST,
	  .hash = { 0x50, 0x00, 0x44, 0x33, 0x33, 
	  	    0x33, 0x33, 0x33, 0x33, 0x32,
	            0x33, 0x33, 0x33, 0x33, 0x32,
		    0x33, 0x33, 0x33, 0x33, 0x32 },
	  .filename = "testfile.bin" },
	{ .dev_id = PD_DEVICE_ID_TEST1,
	  .hash = { 0x50, 0x00, 0x44, 0x33, 0x33, 
	  	    0x33, 0x33, 0x33, 0x33, 0x32,
	            0x33, 0x33, 0x33, 0x33, 0x32,
		    0x33, 0x33, 0x33, 0x33, 0x32 },
	  .filename = "testfile.bin" },
	{ .dev_id = PD_DEVICE_ID_TEST2,
	  .hash = { 0x50, 0x00, 0x44, 0x33, 0x33, 
	  	    0x33, 0x33, 0x33, 0x33, 0x32,
	            0x33, 0x33, 0x33, 0x33, 0x32,
		    0x33, 0x33, 0x33, 0x33, 0x32 },
	  .filename = "testfile.bin" },
	{ .dev_id = PD_DEVICE_ID_TEST3,
	  .hash = { 0x50, 0x00, 0x44, 0x33, 0x33, 
	  	    0x33, 0x33, 0x33, 0x33, 0x32,
	            0x33, 0x33, 0x33, 0x33, 0x32,
		    0x33, 0x33, 0x33, 0x33, 0x32 },
	  .filename = "testfile.bin" },
	{ .dev_id = PD_DEVICE_ID_TEST4,
	  .hash = { 0x50, 0x00, 0x44, 0x33, 0x33, 
	  	    0x33, 0x33, 0x33, 0x33, 0x32,
	            0x33, 0x33, 0x33, 0x33, 0x32,
		    0x33, 0x33, 0x33, 0x33, 0x32 },
	  .filename = "testfile.bin" },
};

#define NUM_FIRMWARE_IMAGES sizeof(firmware_images) / sizeof(firmware_images[0])

static int cros_ec_pd_send_hash_entries(struct device *dev, int8_t dev_id) {
	int i, ret;
	struct cros_ec_command msg = { 0 };
	struct ec_params_usb_pd_rw_hash_entry hash_entry;

	if (!cros_ec) {
		dev_err(dev, "No cros_ec device found\n");
		return -1;
	}

	msg.command = EC_CMD_USB_PD_RW_HASH_ENTRY |
		      EC_CMD_PASSTHRU_OFFSET(dev_id);
	msg.indata = NULL;
	msg.insize = 0;
	msg.outdata = (uint8_t *)&hash_entry;
	msg.outsize = sizeof(hash_entry);

	for (i = 0; i < NUM_FIRMWARE_IMAGES; ++i) {
		hash_entry.dev_rw_hash[0] = 12345;
		hash_entry.dev_rw_hash[1] = 54321;
		hash_entry.dev_rw_hash[2] = 66666;
		hash_entry.dev_rw_hash[3] = 182;
		hash_entry.dev_rw_hash[4] = 187187;

		hash_entry.dev_id = firmware_images[i].dev_id;
		ret = cros_ec_cmd_xfer(cros_ec, &msg);
		if (ret < 0) {
			dev_err(dev, "Unable to send RW hash (err:%d)\n", ret);
			return ret;
		}
	}
	
	dev_err(dev, "SHAWN hash entries sent!\n");

	return 0;
}

void ec_dev_pd_init(struct cros_ec_device *ec)
{
	cros_ec = ec;
	printk(KERN_ERR "Registered!\n");
}

void ec_dev_pd_remove(struct cros_ec_device *ec)
{
	cros_ec = NULL;
}

static int acpi_cros_ec_pd_add(struct acpi_device *acpi_device)
{
	struct device *dev = &acpi_device->dev;

	printk(KERN_ERR "CROS_PD: ADD!\n");
	cros_ec_pd_send_hash_entries(dev, DEV_ID_PD_MCU);

	return 0;
}

static int acpi_cros_ec_pd_remove(struct acpi_device *acpi_device)
{
	return 0;
}



static int send_pd_fw_update_hc(
	struct cros_ec_command *msg,
	struct ec_params_usb_pd_fw_update *pd_cmd,
	uint8_t cmd, 
	uint32_t size)
{
	pd_cmd->cmd = cmd;
	pd_cmd->size = size;
	msg->outsize = pd_cmd->size + sizeof(*pd_cmd);

	return cros_ec_cmd_xfer(cros_ec, msg);
}


static int cros_ec_pd_fw_update(struct device *dev, struct firmware *fw,
			     uint8_t dev_id, uint8_t port)
{
	struct cros_ec_command msg = { 0 };

	int step = 96;
	int i, ret;

	uint8_t cmd_buf[sizeof(struct ec_params_usb_pd_fw_update) + step];
	struct ec_params_usb_pd_fw_update *pd_cmd =
		(struct ec_params_usb_pd_fw_update *)cmd_buf;
	uint8_t *pd_cmd_data = cmd_buf + sizeof(*pd_cmd);

	/* Common host command */
	msg.command = EC_CMD_USB_PD_FW_UPDATE | EC_CMD_PASSTHRU_OFFSET(dev_id);
	msg.indata = NULL;
	msg.insize = 0;
	msg.outdata = (uint8_t *)pd_cmd;

	/* Common dev_id / port */
	pd_cmd->dev_id = dev_id;
	pd_cmd->port = port;

	/* First erase hash */
	for (i = 0; i < PD_HASH_SIZE; ++i)
		pd_cmd_data[i] = 0;
	ret =  send_pd_fw_update_hc(&msg, pd_cmd, USB_PD_FW_FLASH_HASH, 
				    PD_HASH_SIZE);
	if (ret < 0) {
		dev_err(dev, "Unable to clear PD hash (err:%d)\n", ret);
		return ret;
	}

	/* Reboot PD */
	ret = send_pd_fw_update_hc(&msg, pd_cmd, USB_PD_FW_REBOOT, 0);
	if (ret < 0) {
		dev_err(dev, "Unable to reboot PD (err:%d)\n", ret);
		return ret;
	}

	/* Erase RW flash */
	ret = send_pd_fw_update_hc(&msg, pd_cmd, USB_PD_FW_FLASH_ERASE, 0); 
	if (ret < 0) {
		dev_err(dev, "Unable to erase PD RW flash (err:%d)\n", ret);
		return ret;
	}

	/* Write RW flash */
	for (i = 0; i < fw->size; i += step) {
		int size = min(fw->size - i, (size_t)step);
		memcpy(pd_cmd_data, fw->data + i, size);
		ret = send_pd_fw_update_hc(&msg, pd_cmd, USB_PD_FW_FLASH_WRITE, 
					   size); 
		if (ret < 0) {
			dev_err(dev, "Unable to write PD RW flash (err: %d)\n",
				ret);
			return ret;
		}
	}
	
	/* Write expected flash hash */
	memcpy(pd_cmd_data, fw->data + fw->size - PD_HASH_SIZE, PD_HASH_SIZE);
	ret = send_pd_fw_update_hc(&msg, pd_cmd, USB_PD_FW_FLASH_HASH,
				   PD_HASH_SIZE);
	if (ret < 0) {
		dev_err(dev, "Unable to write PD flash (err:%d)\n", ret);
		return ret;
	}
}

static void acpi_cros_ec_pd_notify(struct acpi_device *acpi_device, u32 event)
{
	const struct firmware *fw;
	int ret;
	struct device *dev = &acpi_device->dev;

	if (!cros_ec) {
		dev_err(dev, "No cros_ec device found\n");
		return;
	}

	/* Received notification, send command to check on PD status. */

	ret = request_firmware(&fw, TEST_FIRMWARE_FILE, dev);
	if (ret) {
		dev_err(dev, "error can't load FW\n");
		return;
	}

	if (fw->size > PD_RW_IMAGE_SIZE) {
		dev_err(dev, "FW image too large.\n");
		goto done;
	}

	cros_ec_pd_fw_update(dev, fw, DEV_ID_PD_MCU, 0);

done:
	release_firmware(fw);
}

static const struct acpi_device_id pd_device_ids[] = {
	{ "GOOG0003", 0 },
	{ }
};

MODULE_DEVICE_TABLE(acpi, pd_device_ids);

static struct acpi_driver acpi_cros_ec_pd_driver = {
	.name = "cros_ec_pd",
	.class = "cros_ec_pd",
	.ids = pd_device_ids,
	.ops = {
	  .add = acpi_cros_ec_pd_add,
	  .remove = acpi_cros_ec_pd_remove,
	  .notify = acpi_cros_ec_pd_notify,
	},
};

module_acpi_driver(acpi_cros_ec_pd_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("ChromeOS power device driver");
