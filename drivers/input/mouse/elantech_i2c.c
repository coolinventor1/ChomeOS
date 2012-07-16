/*
 * Elantech I2C Touchpad diver
 *
 * Copyright (c) 2011-2012 Tom Lin (Lin Yen Yu) <tom_lin@emc.com.tw>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License version 2 as published
 * by the Free Software Foundation.
 *
 * Trademarks are the property of their respective owners.
 */

#include <linux/delay.h>
#include <linux/device.h>
#include <linux/gpio.h>
#include <linux/firmware.h>
#include <linux/i2c.h>
#include <linux/init.h>
#include <linux/input.h>
#include <linux/input/mt.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/stat.h>
#include <linux/workqueue.h>

#define DRIVER_NAME		"elantech_i2c"
#define ETP_FINGER_DATA_OFFSET	4
#define ETP_FINGER_DATA_LEN	5
#define ETP_FINGER_BYTE_COUNT	27
#define ETP_I2C_COMMAND_TRIES	3
#define ETP_I2C_COMMAND_DELAY	500
/* Length of Elan Touchpad information */
#define ETP_INF_LENGTH		2
#define ETP_MAX_FINGERS		5
#define ETP_PACKET_LENGTH	30
#define ETP_REPORT_ID		0X5d
#define ETP_REPORT_MAX_LENGTH	79
#define ETP_PRESSURE_MAX	0xff
#define HID_DES_LENGTH_OFFSET	1

static bool elan_i2c_debug;
module_param_named(debug, elan_i2c_debug, bool, 0600);
MODULE_PARM_DESC(debug, "Turn Elan i2c TP  debugging mode on and off");

enum etd_i2c_command {
	ETP_HID_DESCR_LENGTH_CMD,
	ETP_HID_DESCR_CMD,
	ETP_HID_WAKE_UP_CMD,
	ETP_HID_RESET_CMD,
	ETP_HID_REPORT_DESCR_CMD,
	ETP_MODULE_UNIQUEID_CMD,
	ETP_FW_VERSIONID_CMD,
	ETP_TRACE_NUM_CMD,
	ETP_X_AXIS_MAX_CMD,
	ETP_Y_AXIS_MAX_CMD,
	ETP_DPI_VALUE_CMD,
	ETP_IAP_VERSION_CMD,
	ETP_DISABLE_PROTECT_CMD,
	ETP_ENABLE_ABS_CMD,
	ETP_ENABLE_IAP_CMD,
	ETP_CHECK_ENABLE_IAP_CMD,
	ETP_CHECK_IAP_STATUS_CMD,
	ETP_SET_NORMAL_2_IDLE_TIME_CMD,
	ETP_SET_IDLE_SLEEP_TIME_CMD,
	ETP_GET_NORMAL_2_IDLE_TIME_CMD,
	ETP_GET_IDLE_SLEEP_TIME_CMD,
};

static const u8 etp_hid_descriptor_cmd[] = {0x01, 0x00};
static const u8 etp_hid_wake_up_cmd[] = {0x05, 0x00, 0x00, 0x08};
static const u8 etp_hid_reset_cmd[] = {0x05, 0x00, 0x00, 0x01};
static const u8 etp_hid_report_descriptor_cmd[] = {0x02, 0x00};
static const u8 etp_module_uniqueID_cmd[] = {0x01, 0x01};
static const u8 etp_fw_versionID_cmd[] = {0x02, 0x01};
static const u8 etp_trace_num_xy_cmd[] = {0x05, 0x01};
static const u8 etp_x_axis_max_cmd[] = {0x06, 0x01};
static const u8 etp_y_axis_max_cmd[] = {0x07, 0x01};
static const u8 etp_dpi_value_cmd[] = {0x08, 0x01};
static const u8 etp_IAP_version_cmd[] = {0x10, 0x01};
static const u8 etp_disable_protect_cmd[] = {0x01, 0x03, 0x00, 0x00};
static const u8 etp_enable_abs_cmd[] = {0x00, 0x03, 0x01, 0x00};
static const u8 etp_enable_iap_cmd[] = {0x05, 0x03, 0x34, 0x12};
static const u8 etp_check_enable_iap_cmd[] = {0x05, 0x03};
static const u8 etp_check_iap_status_cmd[] = {0x04, 0x03};
static const u8 etp_normal_2_idle_time_cmd[] = {0x0e, 0x03};
static const u8 etp_idle_sleep_time_cmd[] = {0x0f, 0x03};


struct  touchpad_info {
	u8 module_uniqueID[2];
	u8 fw_versionID[2];
	u8 normal2idle[2];
	u8 idlesleep[2];
	u8 IAP_version[3];
};

/* The main device structure */
struct elantech_i2c {
	struct touchpad_info	elanTP_info;
	struct i2c_client	*client;
	struct input_dev	*input;
	struct work_struct	work;
	/* HACK unsigned int		gpio; */
	unsigned int		max_x;
	unsigned int		max_y;
	unsigned int		width_x;
	unsigned int		width_y;
	int			irq;
	int			update_fw_flag;
	u8			pre_recv[28];
};

static int elantech_i2c_command(struct i2c_client *client, int  command,
				unsigned char *buf_recv, int data_len)
{
	const u8 *cmd = NULL;
	u8 *temp_cmd = NULL;
	unsigned char *rec_buf = buf_recv;
	int ret;
	int tries = ETP_I2C_COMMAND_TRIES;
	int length = 0;
	struct i2c_msg msg[2];
	int msg_num = 0;

	switch (command) {
	case ETP_HID_DESCR_LENGTH_CMD:
	case ETP_HID_DESCR_CMD:
		cmd = etp_hid_descriptor_cmd;
		length = sizeof(etp_hid_descriptor_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case ETP_HID_WAKE_UP_CMD:
		cmd = etp_hid_wake_up_cmd;
		length = sizeof(etp_hid_wake_up_cmd);
		msg_num = 1;
		break;
	case ETP_HID_RESET_CMD:
		cmd = etp_hid_reset_cmd;
		length = sizeof(etp_hid_reset_cmd);
		msg_num = 1;
		break;
	case ETP_HID_REPORT_DESCR_CMD:
		cmd = etp_hid_report_descriptor_cmd;
		length = sizeof(etp_hid_report_descriptor_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case ETP_MODULE_UNIQUEID_CMD:
		cmd = etp_module_uniqueID_cmd;
		length = sizeof(etp_module_uniqueID_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case ETP_FW_VERSIONID_CMD:
		cmd = etp_fw_versionID_cmd;
		length = sizeof(etp_fw_versionID_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case ETP_TRACE_NUM_CMD:
		cmd = etp_trace_num_xy_cmd;
		length = sizeof(etp_trace_num_xy_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case ETP_X_AXIS_MAX_CMD:
		cmd = etp_x_axis_max_cmd;
		length = sizeof(etp_x_axis_max_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case ETP_Y_AXIS_MAX_CMD:
		cmd = etp_y_axis_max_cmd;
		length = sizeof(etp_y_axis_max_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case ETP_DPI_VALUE_CMD:
		cmd = etp_dpi_value_cmd;
		length = sizeof(etp_dpi_value_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case ETP_IAP_VERSION_CMD:
		cmd = etp_IAP_version_cmd;
		length = sizeof(etp_IAP_version_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case ETP_DISABLE_PROTECT_CMD:
		cmd = etp_disable_protect_cmd;
		length = sizeof(etp_disable_protect_cmd);
		msg_num = 1;
		break;
	case ETP_ENABLE_ABS_CMD:
		cmd = etp_enable_abs_cmd;
		length = sizeof(etp_enable_abs_cmd);
		msg_num = 1;
		break;
	case ETP_ENABLE_IAP_CMD:
		cmd = etp_enable_iap_cmd;
		length = sizeof(etp_enable_iap_cmd);
		msg_num = 1;
		break;
	case ETP_CHECK_ENABLE_IAP_CMD:
		cmd = etp_check_enable_iap_cmd;
		length = sizeof(etp_check_enable_iap_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case ETP_CHECK_IAP_STATUS_CMD:
		cmd = etp_check_iap_status_cmd;
		length = sizeof(etp_check_iap_status_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case ETP_SET_NORMAL_2_IDLE_TIME_CMD:
		temp_cmd = kzalloc(sizeof(u8) * 4, GFP_KERNEL);
		memcpy(temp_cmd, etp_normal_2_idle_time_cmd, 2);
		memcpy(&temp_cmd[2], buf_recv, 2);
		cmd = temp_cmd;
		length = sizeof(temp_cmd);
		msg_num = 1;
		break;
	case ETP_SET_IDLE_SLEEP_TIME_CMD:
		temp_cmd = kzalloc(sizeof(u8) * 4, GFP_KERNEL);
		memcpy(temp_cmd, etp_idle_sleep_time_cmd, 2);
		memcpy(&temp_cmd[2], buf_recv, 2);
		cmd = temp_cmd;
		length = sizeof(temp_cmd);
		msg_num = 1;
		break;
	case ETP_GET_NORMAL_2_IDLE_TIME_CMD:
		cmd = etp_normal_2_idle_time_cmd;
		length = sizeof(etp_normal_2_idle_time_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case ETP_GET_IDLE_SLEEP_TIME_CMD:
		cmd = etp_idle_sleep_time_cmd;
		length = sizeof(etp_idle_sleep_time_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	default:
		dev_dbg(&client->dev, "%s command=%d unknow.\n",
			 __func__, command);
		return -1;
	}

	msg[0].addr = client->addr;
	msg[0].flags = client->flags & I2C_M_TEN;
	msg[0].len = length;
	msg[0].buf = (char *) cmd;
	msg[1].addr = client->addr;
	msg[1].flags = client->flags & I2C_M_TEN;
	msg[1].flags |= I2C_M_RD;
	msg[1].buf = rec_buf;

	do {
		ret = i2c_transfer(client->adapter, msg, msg_num);
		if (ret != msg_num && elan_i2c_debug)
			print_hex_dump_bytes("Elan I2C Touch data :",
				DUMP_PREFIX_NONE, rec_buf, msg[1].len);
		if (ret > 0)
			break;
		tries--;
		dev_dbg(&client->dev, "retrying elantech_i2c_command:%d (%d)\n",
			command, tries);
	} while (tries > 0);

	if (temp_cmd != NULL)
		kfree(temp_cmd);

	return ret;
}
/*
*******************************************************************************
* Update firmware
* below routines export interface to sysfs file system.
*******************************************************************************
*/

#define ELAN_FW_NAME		"elantech_i2c.bin"
#define ELAN_FW_PASSWORD_1	0x12
#define ELAN_FW_PASSWORD_2	0x34
#define ELAN_FW_IAP_REG_L	0x01
#define ELAN_FW_IAP_REG_H	0x06
#define ELAN_FW_UPDATE_TIME	30
/* IC BODY address */
#define ELAN_IAP_IC_BODY_ADD	0x0080
/* VERSION address */
#define ELAN_IAP_VERSION_ADD	0x0082
#define ELAN_MODULE_UNIQUEL_ADD	0x0084
#define ELAN_FW_VERSION_ADD	0x0800
#define ELAN_FW_IAP_START_ADD	0x0800
/* IAP IAP ROM start address */
#define ELAN_IAP_ROM_ADDR	0x0580
/* 1 Page = 128byte */
#define ELAN_FW_PAGE		128
/* IAP Controls Register address */
#define ELAN_IAP_CTL_ADDR	0x0304
#define ELAN_FW_PAGE_COUNT	256
#define ELAN_FW_SIZE		(ELAN_FW_PAGE_COUNT * ELAN_FW_PAGE)

static bool elantech_i2c_hw_init(struct i2c_client *client);

static int elantech_i2c_check_fw(struct elantech_i2c *elantech_i2c,
				 const struct firmware *fw)
{
	struct device *dev = &elantech_i2c->client->dev;

	/* Firmware must match exact 32768 bytes = 256 128-byte blocks */
	if (fw->size != ELAN_FW_SIZE) {
		dev_err(dev, "invalid firmware size = %zu, expectec %d\n",
							fw->size, ELAN_FW_SIZE);
		return -EBADF;
	}
	/* Check between FW and Touchpad, whether FW mateches the Touch pad */
	if (memcmp(&fw->data[ELAN_MODULE_UNIQUEL_ADD * 2], elantech_i2c->elanTP_info.module_uniqueID, 2))
		return -EBADF;

	if (!memcmp(&fw->data[ELAN_FW_VERSION_ADD * 2], &elantech_i2c->elanTP_info.fw_versionID, 2))
		return -EEXIST;

	return 0;
}

static int elantech_i2c_enable_IAP_mdoe(struct elantech_i2c *elantech_i2c)
{
	struct i2c_client *client = elantech_i2c->client;
	struct device *dev = &elantech_i2c->client->dev;
	int ret;
	u8  buf_recv[2];

	ret = elantech_i2c_command(client, ETP_DISABLE_PROTECT_CMD, buf_recv,
								ETP_INF_LENGTH);
	if (ret < 0) {
		dev_err(dev, "Disable protect command fail\n");
		return -1;
	}

	ret = elantech_i2c_command(client, ETP_ENABLE_IAP_CMD, buf_recv,
								ETP_INF_LENGTH);
	if (ret < 0) {
		dev_err(dev, "To Enable IAP command is fail\n");
		return -1;
	}

	ret = elantech_i2c_command(client, ETP_CHECK_ENABLE_IAP_CMD, buf_recv,
								ETP_INF_LENGTH);
	dev_info(dev, " READ IAP  PASSWORD : 0x%02x%02x\n",
						      buf_recv[1], buf_recv[0]);
	if (buf_recv[1] != ELAN_FW_PASSWORD_1 ||
	    buf_recv[0] != ELAN_FW_PASSWORD_2) {
		dev_err(dev, "To change IAP mode is fail.\n");
		return -1;
	}
	msleep(ELAN_FW_UPDATE_TIME);

	ret = elantech_i2c_command(client, ETP_CHECK_IAP_STATUS_CMD, buf_recv,
								ETP_INF_LENGTH);
	if (((buf_recv[0] & 0x01) == 1) && ret >= 0)
		return 0;
	else
		return -1;
}

static int elantech_i2c_write_fw_block(struct elantech_i2c *elantech_i2c,
				       u16 block, const u8 *data)
{
	struct device *dev = &elantech_i2c->client->dev;
	int ret;
	int repeat = 3;
	u8 write_date[130];
	u8 buf_recv[4];

	write_date[0] = ELAN_FW_IAP_REG_L;
	write_date[1] = ELAN_FW_IAP_REG_H;
	memcpy(&write_date[2], data, ELAN_FW_PAGE);

	do {
		/* @count: ELAN_FW_PAGE + IAP_REG 2 byte */
		ret = i2c_master_send(elantech_i2c->client, write_date,
							    (ELAN_FW_PAGE + 2));
		msleep(ELAN_FW_UPDATE_TIME);
		ret = elantech_i2c_command(elantech_i2c->client,
			    ETP_CHECK_IAP_STATUS_CMD, buf_recv, ETP_INF_LENGTH);

		if ((~buf_recv[0] & 0x10) && ret >= 0)
			break;

		dev_err(dev, "IAP retry PAGE address = %04X\n",
			    block + ELAN_FW_IAP_START_ADD);

		repeat--;
	} while (repeat == 0);

	if (repeat > 0)
		return 0;
	else
		return -1;

}

static int elantech_i2c_firmware(struct elantech_i2c *elantech_i2c)
{
	struct device *dev = &elantech_i2c->client->dev;
	int ret;
	const struct firmware *fw;
	const char *fw_name = ELAN_FW_NAME;
	int i, j;
	u16 boot_page_count;
	u8 buf_recv[2];
	u16 checksum;

	ret = request_firmware(&fw, ELAN_FW_NAME, dev);
	if (ret) {
		dev_err(dev, "Could not load firmware from %s, %d\n",
			fw_name, ret);
		return ret;
	}

	ret = elantech_i2c_check_fw(elantech_i2c, fw);
	if (ret) {
		dev_err(dev, "Invalid Elan firmware from %s, %d\n", fw_name,
									   ret);
		goto done;
	}

	ret = elantech_i2c_command(elantech_i2c->client,
			    ETP_CHECK_IAP_STATUS_CMD, buf_recv, ETP_INF_LENGTH);
	if (ret < 0) {
		dev_err(dev, "Read IAP ctrl mode fail\n");
		goto done;
	}

	if (!(buf_recv[0] & 0x01)) {
		ret = elantech_i2c_enable_IAP_mdoe(elantech_i2c);
		if (ret) {
			dev_err(dev, "Invalid Elan enalbe IAP fail %d\n", ret);
			goto done;
		}
	}

	checksum = 0;
	boot_page_count = ELAN_FW_IAP_START_ADD * 2 / ELAN_FW_PAGE;
	for (i = 0 ; i < ELAN_FW_PAGE_COUNT ; i++) {
		size_t block = i;
		size_t addr  = i * ELAN_FW_PAGE;
		const u8 *data = &fw->data[addr];

		if (i >= boot_page_count) {
			ret = elantech_i2c_write_fw_block(elantech_i2c, block,
									  data);
			if (ret)
				return -1;
		}

		for (j = 0; j < ELAN_FW_PAGE ; j += 2)
			checksum += ((data[j+1] << 8) | data[j]);

	}

	dev_info(dev, "FW checksum %04X\n", checksum);
	ret = 0;

done:
	release_firmware(fw);
	return ret;
}

/*
 *******************************************************************
 * below routines export interfaces to sysfs file system.
 * so user can get firmware/driver/hardware information using cat command.
 * e.g.: use below command to get firmware version
 *      cat /sys/bus/i2c/drivers/elantech_i2c/0-0067/firmware_version
 *******************************************************************
 */
static ssize_t elantech_i2c_read_module_id(struct device *dev,
					   struct device_attribute *attr,
					   char *buf)
{
	struct elantech_i2c *elantech_i2c = dev_get_drvdata(dev);
	return sprintf(buf, "0x%02x%02x\n",
		elantech_i2c->elanTP_info.module_uniqueID[1],
		elantech_i2c->elanTP_info.module_uniqueID[0]);
}

static ssize_t elantech_i2c_read_fm_ver(struct device *dev,
					struct device_attribute *attr,
					char *buf)
{
	struct elantech_i2c *elantech_i2c = dev_get_drvdata(dev);
	return sprintf(buf, "0x%02x%02x\n",
		elantech_i2c->elanTP_info.fw_versionID[1],
		elantech_i2c->elanTP_info.fw_versionID[0]);
}

static ssize_t elantech_i2c_read_ic_type(struct device *dev,
					 struct device_attribute *attr,
					 char *buf)
{
	struct elantech_i2c *elantech_i2c = dev_get_drvdata(dev);
	return sprintf(buf, "0x%02x\n",
		elantech_i2c->elanTP_info.IAP_version[0]);
}

static ssize_t elantech_i2c_read_interface_type(struct device *dev,
					struct device_attribute *attr,
					char *buf)
{
	struct elantech_i2c *elantech_i2c = dev_get_drvdata(dev);
	return sprintf(buf, "0x%02x\n",
		elantech_i2c->elanTP_info.IAP_version[1]);
}

static ssize_t elantech_i2c_read_iap_ver(struct device *dev,
					 struct device_attribute *attr,
					 char *buf)
{
	struct elantech_i2c *elantech_i2c = dev_get_drvdata(dev);
	return sprintf(buf, "0x%02x\n",
		elantech_i2c->elanTP_info.IAP_version[2]);
}

static ssize_t elantech_i2c_fw_store(struct device *dev,
				     struct device_attribute *attr,
				     const char *buf, size_t count)
{
	struct elantech_i2c *elantech_i2c = dev_get_drvdata(dev);
	int ret;

	disable_irq(elantech_i2c->irq);
	dev_info(dev, "Disable irq: %d\n", elantech_i2c->irq);
	ret = elantech_i2c_firmware(elantech_i2c);
	if (ret)
		dev_err(dev, "firmware update failed. %d\n", ret);
	else {
		dev_info(dev, "firmware update succeeded\n");
		elantech_i2c->update_fw_flag = 1;
		dev_info(dev, "Enable irq: %d\n", elantech_i2c->irq);
	}

	enable_irq(elantech_i2c->irq);

	return ret ? ret : count;
}

static DEVICE_ATTR(module_uniqueID, S_IRUGO, elantech_i2c_read_module_id, NULL);
static DEVICE_ATTR(firmware_version, S_IRUGO, elantech_i2c_read_fm_ver, NULL);
static DEVICE_ATTR(ic_body_type, S_IRUGO, elantech_i2c_read_ic_type, NULL);
static DEVICE_ATTR(interface_type, S_IRUGO, elantech_i2c_read_interface_type, NULL);
static DEVICE_ATTR(iap_version, S_IRUGO, elantech_i2c_read_iap_ver, NULL);
static DEVICE_ATTR(update_fw, S_IWUSR, NULL, elantech_i2c_fw_store);
static struct attribute *elantech_i2c_sysfs_entries[] = {
	&dev_attr_module_uniqueID.attr,
	&dev_attr_firmware_version.attr,
	&dev_attr_ic_body_type.attr,
	&dev_attr_interface_type.attr,
	&dev_attr_iap_version.attr,
	&dev_attr_update_fw.attr,
	NULL,
};

static const struct attribute_group elantech_i2c_sysfs_group = {
	.attrs = elantech_i2c_sysfs_entries,
};

/*
*******************************************************************************
* Elan HID over i2c trackpad input device driver
*******************************************************************************
*/

static void read_touchpad_info(struct elantech_i2c *elantech_i2c_priv)
{
	struct i2c_client *client = elantech_i2c_priv->client;

	/* Fetch information form Touchpad pad */
	elantech_i2c_command(client, ETP_MODULE_UNIQUEID_CMD,
	     elantech_i2c_priv->elanTP_info.module_uniqueID, ETP_INF_LENGTH);
	elantech_i2c_command(client, ETP_FW_VERSIONID_CMD,
	     elantech_i2c_priv->elanTP_info.fw_versionID, ETP_INF_LENGTH);
	elantech_i2c_command(client, ETP_GET_NORMAL_2_IDLE_TIME_CMD,
	     elantech_i2c_priv->elanTP_info.normal2idle, ETP_INF_LENGTH);
	elantech_i2c_command(client, ETP_GET_IDLE_SLEEP_TIME_CMD,
	     elantech_i2c_priv->elanTP_info.idlesleep, ETP_INF_LENGTH);
	/* Read AIP Version 3 Byte
	 * Low Byte IC BODY TYPE : 0x00 = ekTF2000 0x01 = ekTH3936
	 * Middle Byte : [0] = PS/2 [1] = SMBus [2] = I2C [3:7] = resvered
	 * High Byte : IAP VERSION
	 */
	elantech_i2c_command(client, ETP_IAP_VERSION_CMD,
	     elantech_i2c_priv->elanTP_info.IAP_version, 3);

	dev_info(&client->dev,
		"Elan I2C touchpad information:\n" \
		"     Module uniqueID : 0x%02x%02x\n" \
		"     Firmware versionID : 0x%02x%02x\n" \
		"     IC BODY TYPE : 0x%02x\n" \
		"     Interface type : 0x%02x\n" \
		"     IAP Verstion : 0x%02x\n" \
		"     Normal to idle : 0x%02x%02x\n" \
		"     Idle sleep : 0x%02x%02x\n" \
		"     Max ABS X,Y : %d,%d\n",
		elantech_i2c_priv->elanTP_info.module_uniqueID[1],
		elantech_i2c_priv->elanTP_info.module_uniqueID[0],
		elantech_i2c_priv->elanTP_info.fw_versionID[1],
		elantech_i2c_priv->elanTP_info.fw_versionID[0],
		elantech_i2c_priv->elanTP_info.IAP_version[0],
		elantech_i2c_priv->elanTP_info.IAP_version[1],
		elantech_i2c_priv->elanTP_info.IAP_version[2],
		elantech_i2c_priv->elanTP_info.normal2idle[1],
		elantech_i2c_priv->elanTP_info.normal2idle[0],
		elantech_i2c_priv->elanTP_info.idlesleep[1],
		elantech_i2c_priv->elanTP_info.idlesleep[0],
		elantech_i2c_priv->max_x,
		elantech_i2c_priv->max_y);

}

static bool elantech_i2c_hw_init(struct i2c_client *client)
{
	int rc;
	uint8_t buf_recv[ETP_REPORT_MAX_LENGTH];
	int hid_descr_len;
	int hid_report_len;
	struct device *dev = &client->dev;

	/* Fetch the length of HID description */
	rc = elantech_i2c_command(client, ETP_HID_DESCR_LENGTH_CMD, buf_recv,
							 HID_DES_LENGTH_OFFSET);
	if (rc != 2) {
		dev_err(dev, "ETP_HID_DESCR_LENGTH_CMD Fail\n");
		return false;
	}

	hid_descr_len = buf_recv[0];
	/* Fetch the length of HID report description */
	rc = elantech_i2c_command(client, ETP_HID_DESCR_CMD, buf_recv,
						hid_descr_len);
	if (rc != 2) {
		dev_err(dev, "ETP_HID_DESCR_CMD Fail\n");
		return false;
	}

	hid_report_len = buf_recv[4];
	rc = elantech_i2c_command(client, ETP_HID_WAKE_UP_CMD, buf_recv, 0);
	if (rc != 1) {
		dev_err(dev, "ETP_HID_WAKE_UP_CMD Fail\n");
		return false;
	}

	rc = elantech_i2c_command(client, ETP_HID_RESET_CMD, buf_recv, 0);
	if (rc != 1) {
		dev_err(dev, "ETP_HID_RESET_CMD Fail\n");
		return false;
	}

	msleep(ETP_I2C_COMMAND_DELAY);
	rc = i2c_master_recv(client, buf_recv, 2);
	if (rc != 2 || (buf_recv[0] != 0 && buf_recv[1] != 0))
		return false;

	rc = elantech_i2c_command(client, ETP_HID_REPORT_DESCR_CMD, buf_recv,
								hid_report_len);
	if (rc != 2) {
		dev_err(dev, "ETP_HID_REPORT_DESCR_CMD Fail\n");
		return false;
	}

	return true;
}

static void elantech_i2c_report_absolute(struct elantech_i2c *touch,
				 uint8_t *packet)
{
	uint8_t *finger_data = &packet[ETP_FINGER_DATA_OFFSET];
	struct input_dev *input = touch->input;
	bool finger_status;
	int i;
	int position_x, position_y;
	int mky_value, mkx_value, h_value;

	for (i = 0 ; i < ETP_MAX_FINGERS ; i++) {
		finger_status = (packet[3] >> (3+i)) & 0x01;
		if (finger_status) {
			position_x = ((finger_data[0] & 0xf0) << 4) | finger_data[1];
			position_y = touch->max_y -
				(((finger_data[0] & 0x0f) << 8) | finger_data[2]);
			mkx_value = (finger_data[3] & 0x0f) * touch->width_x;
			mky_value = (finger_data[3] >> 4) * touch->width_y;
			h_value = finger_data[4];

			finger_data += ETP_FINGER_DATA_LEN;

			input_mt_slot(input, i);
			input_mt_report_slot_state(input, MT_TOOL_FINGER, true);

			input_report_abs(input, ABS_MT_POSITION_X, position_x);
			input_report_abs(input, ABS_MT_POSITION_Y, position_y);
			input_report_abs(input, ABS_MT_PRESSURE, h_value);
			input_report_abs(input, ABS_MT_TOUCH_MAJOR, mkx_value);
			input_report_abs(input, ABS_MT_TOUCH_MINOR, mky_value);
		} else {
			input_mt_slot(input, i);
			input_mt_report_slot_state(input, MT_TOOL_FINGER, false);
		}
	}
	input_report_key(input, BTN_LEFT, ((packet[3] & 0x01) == 1));
	input_report_key(input, BTN_RIGHT, ((packet[3] & 0x02) == 2));
	input_report_key(input, BTN_MIDDLE, ((packet[3] & 0x04) == 4));
	input_mt_report_pointer_emulation(input, true);
	input_sync(input);
}

/* Calculated CRC , polynment -> X^8 + X^2 + X + 1 */
u8 crc8_byten(u8 *data, unsigned int length)
{
	u8 crc = 0;
	unsigned int i;
	u8 crc_table[16] = {0x00, 0x07, 0x0E, 0x09, 0x1C, 0x1B, 0x12, 0x15,
			    0x38, 0x3F, 0x36, 0x31, 0x24, 0x23, 0x2A, 0x2D};

	if (length >= 32)
		length = 1;

	for (i = 0; i < length ; i++) {
		crc = (crc << 4) ^ (crc_table[(crc >> 4) ^ (*(data + i) >> 4)]);
		crc &= 0xFF;
		crc = (crc << 4)^(crc_table[(crc >> 4) ^ (*(data + i) & 0x0F)]);
		crc &= 0xFF;
	}
	return crc;
}

static irqreturn_t elantech_i2c_isr(int irq, void *dev_id)
{
	struct elantech_i2c *elantech_i2c_priv = dev_id;
	struct device *dev = &elantech_i2c_priv->client->dev;
	unsigned char buf_recv[ETP_PACKET_LENGTH];
	int rc;


	if (elantech_i2c_priv->update_fw_flag == 1) {
		rc = i2c_master_recv(elantech_i2c_priv->client, buf_recv,
							      ETP_INF_LENGTH);
		dev_info(dev, "Update FW check interrupt : %02X%02X\n",
						buf_recv[1], buf_recv[0]);
		if (buf_recv[0] == 0x00 && buf_recv[1] == 0x00 && rc == 2) {
			elantech_i2c_priv->update_fw_flag = 0;
			disable_irq_nosync(elantech_i2c_priv->irq);
			elantech_i2c_hw_init(elantech_i2c_priv->client);
			elantech_i2c_command(elantech_i2c_priv->client,
				ETP_ENABLE_ABS_CMD, buf_recv, ETP_INF_LENGTH);
			elantech_i2c_command(elantech_i2c_priv->client,
				ETP_SET_NORMAL_2_IDLE_TIME_CMD,
				elantech_i2c_priv->elanTP_info.normal2idle, 0);
			elantech_i2c_command(elantech_i2c_priv->client,
				ETP_SET_IDLE_SLEEP_TIME_CMD,
				elantech_i2c_priv->elanTP_info.idlesleep, 0);
			read_touchpad_info(elantech_i2c_priv);
			enable_irq(elantech_i2c_priv->irq);
		}

		return  IRQ_HANDLED;
	}

	rc = i2c_master_recv(elantech_i2c_priv->client, buf_recv, ETP_PACKET_LENGTH);
	if (rc != ETP_PACKET_LENGTH)
		goto elantech_isr_end;

	memcpy(elantech_i2c_priv->pre_recv, buf_recv, ETP_PACKET_LENGTH);
	/* Packet check */
	rc = crc8_byten(&buf_recv[2], ETP_FINGER_BYTE_COUNT);
	if (buf_recv[ETP_PACKET_LENGTH - 1] == rc)
		elantech_i2c_report_absolute(elantech_i2c_priv, buf_recv);


elantech_isr_end:
	if (elan_i2c_debug && rc > 0)
		print_hex_dump_bytes("Elan I2C Touch data :",
			DUMP_PREFIX_NONE, buf_recv, rc);

	return IRQ_HANDLED;
}

static struct elantech_i2c *elantech_i2c_priv_create(struct i2c_client *client)
{
	struct elantech_i2c *elantech_i2c_priv;
	struct input_dev *dev;
	/* HACK unsigned int gpio; */
	const char *label = "elantech_i2c";
	int rc = 0;
	unsigned char buf_recv[2];

	elantech_i2c_priv = kzalloc(sizeof(struct elantech_i2c), GFP_KERNEL);
	if (!elantech_i2c_priv)
		return NULL;

	elantech_i2c_priv->client = client;
	elantech_i2c_priv->irq = client->irq;
	elantech_i2c_priv->input = input_allocate_device();
	if (elantech_i2c_priv->input == NULL)
		goto err_input_allocate_device;

	elantech_i2c_priv->input->name = "ELANTECH_I2C";
	elantech_i2c_priv->input->phys = client->adapter->name;
	elantech_i2c_priv->input->id.bustype = BUS_I2C;

	dev = elantech_i2c_priv->input;
	__set_bit(EV_KEY, dev->evbit);
	__set_bit(EV_ABS, dev->evbit);

	__set_bit(BTN_LEFT, dev->keybit);
	__set_bit(BTN_RIGHT, dev->keybit);
	__set_bit(BTN_MIDDLE, dev->keybit);

	__set_bit(BTN_TOUCH, dev->keybit);
	__set_bit(BTN_TOOL_FINGER, dev->keybit);
	__set_bit(BTN_TOOL_DOUBLETAP, dev->keybit);
	__set_bit(BTN_TOOL_TRIPLETAP, dev->keybit);
	__set_bit(BTN_TOOL_QUADTAP, dev->keybit);

	elantech_i2c_command(client, ETP_X_AXIS_MAX_CMD, buf_recv, ETP_INF_LENGTH);
	elantech_i2c_priv->max_x = (0x0f & buf_recv[1]) << 8 | buf_recv[0];
	elantech_i2c_command(client, ETP_Y_AXIS_MAX_CMD, buf_recv, ETP_INF_LENGTH);
	elantech_i2c_priv->max_y = (0x0f & buf_recv[1]) << 8 | buf_recv[0];
	elantech_i2c_command(client, ETP_TRACE_NUM_CMD, buf_recv, ETP_INF_LENGTH);
	elantech_i2c_priv->width_x = elantech_i2c_priv->max_x / (buf_recv[0] - 1);
	elantech_i2c_priv->width_y = elantech_i2c_priv->max_y / (buf_recv[1] - 1);

	/* X Y Value*/
	input_set_abs_params(dev, ABS_X, 0, elantech_i2c_priv->max_x, 0, 0);
	input_set_abs_params(dev, ABS_Y, 0, elantech_i2c_priv->max_y, 0, 0);
	/* Palme Value */
	input_set_abs_params(dev, ABS_PRESSURE, 0, 255, 0, 0);

	/* Finger Pressure value */
	input_set_abs_params(dev, ABS_TOOL_WIDTH, 0, ETP_PRESSURE_MAX, 0, 0);

	/* Finger Pressure value */
	input_mt_init_slots(dev, ETP_MAX_FINGERS);
	input_set_abs_params(dev, ABS_MT_POSITION_X, 0, elantech_i2c_priv->max_x, 0, 0);
	input_set_abs_params(dev, ABS_MT_POSITION_Y, 0, elantech_i2c_priv->max_y, 0, 0);
	input_set_abs_params(dev, ABS_MT_PRESSURE, 0, ETP_PRESSURE_MAX, 0, 0);
	input_set_abs_params(dev, ABS_MT_TOUCH_MAJOR, 0, ETP_PRESSURE_MAX, 0, 0);
	input_set_abs_params(dev, ABS_MT_TOUCH_MINOR, 0, ETP_PRESSURE_MAX, 0, 0);

	/* Enable ABS mode*/
	elantech_i2c_command(client, ETP_ENABLE_ABS_CMD, buf_recv, ETP_INF_LENGTH);
	/* HACK gpio = irq_to_gpio(client->irq);
	rc = gpio_request(gpio, label);
	if (rc < 0) {
		dev_dbg(&client->dev, "gpio_request failed for input %d rc = %d\n", gpio, rc);
		goto	err_gpio_request;
	}
	rc = gpio_direction_input(gpio);
	if (rc < 0) {
		dev_dbg(&client->dev, "gpio_direction_input failed for input %d\n", gpio);
		goto	err_gpio_request;
	}
	elantech_i2c_priv->gpio = gpio; */
	rc = request_threaded_irq(client->irq, NULL, elantech_i2c_isr,
			IRQF_TRIGGER_FALLING | IRQF_ONESHOT,
			client->name, elantech_i2c_priv);
	 if (rc < 0) {
		dev_dbg(&client->dev, "Could not register for %s interrupt, irq = %d, rc = %d\n",
		label, client->irq, rc);
		goto	err_gpio_request_irq_fail;
	}

	/*
	 * When Normal mode enters idle mode and waiting scan take time on Idle
	 * mode, they need to take unit of time which is millisecond.
	 */
	buf_recv[0] = 0xd0;
	buf_recv[1] = 0x07;
	elantech_i2c_command(client, ETP_SET_NORMAL_2_IDLE_TIME_CMD, buf_recv, 0);

	buf_recv[0] = 0x0f;
	buf_recv[1] = 0x03;
	elantech_i2c_command(client, ETP_SET_IDLE_SLEEP_TIME_CMD, buf_recv, 0);
	read_touchpad_info(elantech_i2c_priv);

	return elantech_i2c_priv;

err_gpio_request_irq_fail:
	/* HACK gpio_free(gpio); */
err_gpio_request:
	input_free_device(elantech_i2c_priv->input);
err_input_allocate_device:
	kfree(elantech_i2c_priv);
	return NULL;
}

static int elantech_i2c_probe(struct i2c_client *client,
			      const struct i2c_device_id *dev_id)

{
	int ret = 0;
	struct elantech_i2c *elantech_i2c_priv;
	/* HACK unsigned int gpio; */

	if (!elantech_i2c_hw_init(client)) {
		ret = -EINVAL;
		goto err_hw_init;
	}

	elantech_i2c_priv = elantech_i2c_priv_create(client);
	if (!elantech_i2c_priv) {
		ret = -EINVAL;
		goto err_hw_init;
	}

	ret = input_register_device(elantech_i2c_priv->input);
	if (ret < 0)
		goto err_input_register_device;

	i2c_set_clientdata(client, elantech_i2c_priv);
	device_init_wakeup(&client->dev, 1);

	ret = sysfs_create_group(&client->dev.kobj, &elantech_i2c_sysfs_group);
	if (ret < 0) {
		dev_err(&client->dev, "Cannot register Elan I2C dev attribute %d",
					ret);
		goto err_input_register_device;
	}

	return 0;

err_input_register_device:
	/* HACK gpio = elantech_i2c_priv->gpio;
	gpio_free(gpio); */
	free_irq(elantech_i2c_priv->irq, elantech_i2c_priv);
	input_free_device(elantech_i2c_priv->input);
	kfree(elantech_i2c_priv);
err_hw_init:
	return ret;
}

static int elantech_i2c_remove(struct i2c_client *client)
{
	struct elantech_i2c *elantech_i2c_priv = i2c_get_clientdata(client);

	if (elantech_i2c_priv) {
		/* HACK if (elantech_i2c_priv->gpio > 0)
			gpio_free(elantech_i2c_priv->gpio); */
		free_irq(elantech_i2c_priv->irq, elantech_i2c_priv);
		input_unregister_device(elantech_i2c_priv->input);
		kfree(elantech_i2c_priv);
		sysfs_remove_group(&client->dev.kobj,
					&elantech_i2c_sysfs_group);
	}

	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int elantech_i2c_suspend(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);

	if (device_may_wakeup(&client->dev))
		enable_irq_wake(client->irq);

	return 0;
}

static int elantech_i2c_resume(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);

	if (device_may_wakeup(&client->dev))
		enable_irq_wake(client->irq);

	return 0;
}
#endif

static SIMPLE_DEV_PM_OPS(elan_i2c_touchpad_pm_ops,
		elantech_i2c_suspend, elantech_i2c_resume);

static const struct i2c_device_id elantech_i2c_id_table[] = {
	{ "elantech_i2c", 0 },
	{ },
};
MODULE_DEVICE_TABLE(i2c, elantech_i2c_id_table);

static struct i2c_driver elantech_i2c_driver = {
	.driver = {
		.name	= DRIVER_NAME,
		.owner	= THIS_MODULE,
		.pm	= &elan_i2c_touchpad_pm_ops,
	},
	.probe		= elantech_i2c_probe,
	.remove		= __devexit_p(elantech_i2c_remove),
	.id_table	= elantech_i2c_id_table,
};

static int __init elantech_i2c_init(void)
{
	return i2c_add_driver(&elantech_i2c_driver);
}

static void __exit elantech_i2c_exit(void)
{
	i2c_del_driver(&elantech_i2c_driver);
}

module_init(elantech_i2c_init);
module_exit(elantech_i2c_exit);

MODULE_AUTHOR("Tom Lin (Lin Yen Yu) <tom_lin@emc.com.tw>");
MODULE_DESCRIPTION("Elan I2C Touch Pad driver");
MODULE_LICENSE("GPL");
