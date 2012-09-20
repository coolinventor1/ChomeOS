/*
 * Elan I2C Touchpad diver
 *
 * Copyright (c) 2012 ELAN Microelectronics Corp.
 *
 * Author: 丁建中 (Jian-Jhong Ding) <jj_ding@emc.com.tw>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License version 2 as published
 * by the Free Software Foundation.
 *
 * Trademarks are the property of their respective owners.
 */

#include <linux/module.h>
#include <linux/device.h>
#include <linux/i2c.h>
#include <linux/init.h>
#include <linux/input/mt.h>
#include <linux/interrupt.h>
#include <linux/delay.h>
#include <linux/slab.h>

#define DRIVER_NAME		"elan_i2c"
#define ETP_FINGER_DATA_OFFSET	4
#define ETP_FINGER_DATA_LEN	5
#define ETP_FINGER_BYTE_COUNT	27
#define ETP_I2C_COMMAND_DELAY	500

/* Length of Elan touchpad information */
#define ETP_INF_LENGTH		2
#define ETP_MAX_FINGERS		5
#define ETP_PACKET_LENGTH	30
#define ETP_REPORT_MAX_LENGTH	79
#define HID_DES_LENGTH_OFFSET	1

enum etd_i2c_command {
	HID_DESCR_CMD,
	HID_WAKE_UP_CMD,
	HID_RESET_CMD,
	HID_REPORT_DESCR_CMD,
	ETP_TRACE_NUM_CMD,
	ETP_X_AXIS_MAX_CMD,
	ETP_Y_AXIS_MAX_CMD,
	ETP_ENABLE_ABS_CMD
};

/* i2c-hid commands */
static const u8 hid_descriptor_cmd[] = { 0x01, 0x00 };
static const u8 hid_wake_up_cmd[] = { 0x05, 0x00, 0x00, 0x08 };
static const u8 hid_reset_cmd[] = { 0x05, 0x00, 0x00, 0x01 };
static const u8 hid_report_descriptor_cmd[] = { 0x02, 0x00 };

/* Elan specific commands */
static const u8 etp_trace_num_xy_cmd[] = { 0x05, 0x01 };
static const u8 etp_x_axis_max_cmd[] = { 0x06, 0x01 };
static const u8 etp_y_axis_max_cmd[] = { 0x07, 0x01 };
static const u8 etp_enable_abs_cmd[] = { 0x00, 0x03, 0x01, 0x00 };

/* The main device structure */
struct elan_i2c_data {
	struct i2c_client	*client;
	struct input_dev	*input;
	unsigned int		max_x;
	unsigned int		max_y;
	unsigned int		width_x;
	unsigned int		width_y;
	unsigned int		irq;
};

static int elan_i2c_command(struct i2c_client *client, int command,
			    unsigned char *buf_recv, int data_len)
{
	const u8 *cmd = NULL;
	unsigned char *rec_buf = buf_recv;
	int ret;
	int length = 0;
	struct i2c_msg msg[2];
	int msg_num = 0;

	switch (command) {
	case HID_DESCR_CMD:
		cmd = hid_descriptor_cmd;
		length = sizeof(hid_descriptor_cmd);
		msg[1].len = data_len;
		msg_num = 2;
		break;
	case HID_WAKE_UP_CMD:
		cmd = hid_wake_up_cmd;
		length = sizeof(hid_wake_up_cmd);
		msg_num = 1;
		break;
	case HID_RESET_CMD:
		cmd = hid_reset_cmd;
		length = sizeof(hid_reset_cmd);
		msg_num = 1;
		break;
	case HID_REPORT_DESCR_CMD:
		cmd = hid_report_descriptor_cmd;
		length = sizeof(hid_report_descriptor_cmd);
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
	case ETP_ENABLE_ABS_CMD:
		cmd = etp_enable_abs_cmd;
		length = sizeof(etp_enable_abs_cmd);
		msg_num = 1;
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

	ret = i2c_transfer(client->adapter, msg, msg_num);
	if (ret != msg_num)
		dev_info(&client->dev, "i2c_transfer ret = %d\n", ret);

	if (ret < 0)
		dev_dbg(&client->dev, "elan_i2c_command failed: "
			"i2c_transfer returned negative.\n");

	return ret;
}

static int elan_i2c_initialize(struct i2c_client *client)
{
	struct device *dev = &client->dev;
	uint8_t buf_recv[ETP_REPORT_MAX_LENGTH];
	int hid_descr_len;
	int hid_report_len;
	int rc;

	/* Fetch the length of HID description */
	rc = elan_i2c_command(client, HID_DESCR_CMD, buf_recv,
			      HID_DES_LENGTH_OFFSET);
	if (rc != 2) {
		dev_err(dev, "ETP_HID_DESCR_CMD Fail\n");
		return -1;
	}

	hid_descr_len = buf_recv[0];
	/* Fetch the length of HID report description */
	rc = elan_i2c_command(client, HID_DESCR_CMD, buf_recv, hid_descr_len);
	if (rc != 2) {
		dev_err(dev, "HID_DESCR_CMD Fail\n");
		return -1;
	}

	hid_report_len = buf_recv[4];
	rc = elan_i2c_command(client, HID_WAKE_UP_CMD, buf_recv, 0);
	if (rc != 1) {
		dev_err(dev, "HID_WAKE_UP_CMD Fail\n");
		return -1;
	}

	rc = elan_i2c_command(client, HID_RESET_CMD, buf_recv, 0);
	if (rc != 1) {
		dev_err(dev, "HID_RESET_CMD Fail\n");
		return -1;
	}

	msleep(ETP_I2C_COMMAND_DELAY);
	rc = i2c_master_recv(client, buf_recv, 2);
	if (rc != 2 || (buf_recv[0] != 0 && buf_recv[1] != 0))
		return -1;

	rc = elan_i2c_command(client, HID_REPORT_DESCR_CMD, buf_recv,
			      hid_report_len);
	if (rc != 2) {
		dev_err(dev, "ETP_HID_REPORT_DESCR_CMD Fail\n");
		return -1;
	}

	return 0;
}

static void elan_i2c_report_absolute(struct elan_i2c_data *data,
				     uint8_t *packet)
{
	struct input_dev *input = data->input;
	uint8_t *finger_data = &packet[ETP_FINGER_DATA_OFFSET];
	bool finger_on;
	int pos_x, pos_y;
	int touch_major, touch_minor, pressure;
	int i;

	for (i = 0 ; i < ETP_MAX_FINGERS ; i++) {
		finger_on = (packet[3] >> (3 + i)) & 0x01;

		if (finger_on) {
			pos_x = ((finger_data[0] & 0xf0) << 4) | finger_data[1];
			pos_y = data->max_y -
				(((finger_data[0] & 0x0f) << 8) | finger_data[2]);
			touch_major = (finger_data[3] & 0x0f) * data->width_x;
			touch_minor = (finger_data[3] >> 4) * data->width_y;
			pressure = finger_data[4];

			finger_data += ETP_FINGER_DATA_LEN;

			input_mt_slot(input, i);
			input_mt_report_slot_state(input, MT_TOOL_FINGER, true);

			input_report_abs(input, ABS_MT_POSITION_X, pos_x);
			input_report_abs(input, ABS_MT_POSITION_Y, pos_y);
			input_report_abs(input, ABS_MT_PRESSURE, pressure);
			input_report_abs(input, ABS_MT_TOUCH_MAJOR, touch_major);
			input_report_abs(input, ABS_MT_TOUCH_MINOR, touch_minor);
		} else {
			input_mt_slot(input, i);
			input_mt_report_slot_state(input, MT_TOOL_FINGER, false);
		}
	}

	input_report_key(input, BTN_LEFT, ((packet[3] & 0x01) == 1));
	input_mt_report_pointer_emulation(input, true);
	input_sync(input);
}

/*
 * Calculated CRC , polynment -> X^8 + X^2 + X + 1
 */
static u8 crc8_byten(u8 *data, unsigned int length)
{
	u8 crc = 0;
	unsigned int i;
	u8 crc_table[16] = { 0x00, 0x07, 0x0E, 0x09, 0x1C, 0x1B, 0x12, 0x15,
			     0x38, 0x3F, 0x36, 0x31, 0x24, 0x23, 0x2A, 0x2D };

	if (length >= 32)
		length = 1;

	for (i = 0; i < length ; i++) {
		crc = (crc << 4) ^ (crc_table[(crc >> 4) ^ (*(data + i) >> 4)]);
		crc &= 0xFF;
		crc = (crc << 4) ^ (crc_table[(crc >> 4) ^ (*(data + i) & 0x0F)]);
		crc &= 0xFF;
	}

	return crc;
}

static irqreturn_t elan_i2c_isr(int irq, void *dev_id)
{
	struct elan_i2c_data *data = dev_id;
	unsigned char buf_recv[ETP_PACKET_LENGTH];
	int rc;

	rc = i2c_master_recv(data->client, buf_recv, ETP_PACKET_LENGTH);
	if (rc != ETP_PACKET_LENGTH)
		goto elan_isr_end;

	/* Packet check */
	rc = crc8_byten(&buf_recv[2], ETP_FINGER_BYTE_COUNT);
	if (buf_recv[ETP_PACKET_LENGTH - 1] == rc)
		elan_i2c_report_absolute(data, buf_recv);

elan_isr_end:
	if (rc > 0)
		print_hex_dump_bytes("Elan I2C Touch data:",
			DUMP_PREFIX_NONE, buf_recv, rc);

	return IRQ_HANDLED;
}

static int elan_i2c_input_dev_create(struct elan_i2c_data *data)
{
	struct i2c_client *client = data->client;
	struct input_dev *input;
	unsigned char buf_recv[2];

	data->input = input = input_allocate_device();
	if (!input)
		return -ENOMEM;

	input->name = "Elan I2C Touchpad";
	input->id.bustype = BUS_I2C;
	input->dev.parent = &data->client->dev;

	__set_bit(EV_KEY, input->evbit);
	__set_bit(EV_ABS, input->evbit);

	__set_bit(BTN_LEFT, input->keybit);

	__set_bit(BTN_TOUCH, input->keybit);
	__set_bit(BTN_TOOL_FINGER, input->keybit);
	__set_bit(BTN_TOOL_DOUBLETAP, input->keybit);
	__set_bit(BTN_TOOL_TRIPLETAP, input->keybit);
	__set_bit(BTN_TOOL_QUADTAP, input->keybit);

	elan_i2c_command(client, ETP_X_AXIS_MAX_CMD, buf_recv, ETP_INF_LENGTH);
	data->max_x = (0x0f & buf_recv[1]) << 8 | buf_recv[0];

	elan_i2c_command(client, ETP_Y_AXIS_MAX_CMD, buf_recv, ETP_INF_LENGTH);
	data->max_y = (0x0f & buf_recv[1]) << 8 | buf_recv[0];

	elan_i2c_command(client, ETP_TRACE_NUM_CMD, buf_recv, ETP_INF_LENGTH);
	data->width_x = data->max_x / (buf_recv[0] - 1);
	data->width_y = data->max_y / (buf_recv[1] - 1);

	input_set_abs_params(input, ABS_X, 0, data->max_x, 0, 0);
	input_set_abs_params(input, ABS_Y, 0, data->max_y, 0, 0);
	input_set_abs_params(input, ABS_PRESSURE, 0, 255, 0, 0);
	input_set_abs_params(input, ABS_TOOL_WIDTH, 0, 255, 0, 0);

	input_mt_init_slots(input, ETP_MAX_FINGERS);
	input_set_abs_params(input, ABS_MT_POSITION_X, 0, data->max_x, 0, 0);
	input_set_abs_params(input, ABS_MT_POSITION_Y, 0, data->max_y, 0, 0);
	input_set_abs_params(input, ABS_MT_PRESSURE, 0, 255, 0, 0);
	input_set_abs_params(input, ABS_MT_TOUCH_MAJOR, 0, 255, 0, 0);
	input_set_abs_params(input, ABS_MT_TOUCH_MINOR, 0, 255, 0, 0);

	return 0;
}

static int __devinit elan_i2c_probe(struct i2c_client *client,
			  const struct i2c_device_id *dev_id)
{
	struct elan_i2c_data *data;
	unsigned char buf_recv[ETP_PACKET_LENGTH];
	int ret = 0;

	data = kzalloc(sizeof(struct elan_i2c_data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->client = client;
	data->irq = client->irq;

	ret = elan_i2c_initialize(client);
	if (ret < 0)
		goto err_init;

	ret = elan_i2c_input_dev_create(data);
	if (ret < 0)
		goto err_input_dev;

	ret = request_threaded_irq(client->irq, NULL, elan_i2c_isr,
				   IRQF_TRIGGER_FALLING | IRQF_ONESHOT,
				   client->name, data);
	if (ret < 0) {
		dev_dbg(&client->dev, "Could not register interrupt for "
			DRIVER_NAME ", irq = %d, ret = %d\n", client->irq, ret);
		goto err_irq;
	}

	ret = elan_i2c_command(client, ETP_ENABLE_ABS_CMD, buf_recv,
			       ETP_INF_LENGTH);
	if (ret < 0)
		goto err_switch_mode;

	i2c_set_clientdata(client, data);
	device_init_wakeup(&client->dev, 1);

	return 0;

err_switch_mode:
	free_irq(data->irq, data);
err_irq:
	input_free_device(data->input);
err_input_dev:
	kfree(data);
err_init:
	return ret;
}

static int __devexit elan_i2c_remove(struct i2c_client *client)
{
	struct elan_i2c_data *data = i2c_get_clientdata(client);

	free_irq(data->irq, data);
	input_unregister_device(data->input);
	kfree(data);

	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int elan_i2c_suspend(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);

	if (device_may_wakeup(&client->dev))
		enable_irq_wake(client->irq);

	return 0;
}

static int elan_i2c_resume(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);

	if (device_may_wakeup(&client->dev))
		enable_irq_wake(client->irq);

	return 0;
}
#endif

static SIMPLE_DEV_PM_OPS(elan_i2c_pm_ops,
			 elan_i2c_suspend, elan_i2c_resume);

static const struct i2c_device_id elan_i2c_id[] = {
	{ DRIVER_NAME, 0 },
	{ },
};
MODULE_DEVICE_TABLE(i2c, elan_i2c_id);

static struct i2c_driver elan_i2c_driver = {
	.driver = {
		.name	= DRIVER_NAME,
		.owner	= THIS_MODULE,
		.pm	= &elan_i2c_pm_ops,
	},
	.probe		= elan_i2c_probe,
	.remove		= __devexit_p(elan_i2c_remove),
	.id_table	= elan_i2c_id,
};

module_i2c_driver(elan_i2c_driver);

MODULE_AUTHOR("JJ Ding <jj_ding@emc.com.tw>");
MODULE_DESCRIPTION("Elan I2C Touchpad driver");
MODULE_LICENSE("GPL");
