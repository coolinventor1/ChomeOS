/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef __CROS_EC_RETIMER__
#define __CROS_EC_RETIMER__

#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/ioctl.h>
#include <linux/kdev_t.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/platform_data/cros_ec_proto.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

#define DRV_NAME "cros-ec-anx-update"

#define EC_RETIMER_MAX_NUM	4

#define EC_RETIMER_ANX7452	1

#define RETIMER_IOC		'r'
#define CMD_GET_RETIMER_NUM	_IOR(RETIMER_IOC,  1, u32 *)
#define CMD_GET_RETIMER_PARAM	_IOR(RETIMER_IOC,  2, struct retimer_param *)
#define CMD_I2C_RD		_IOWR(RETIMER_IOC, 3, struct cros_ec_command *)
#define CMD_I2C_WR		_IOWR(RETIMER_IOC, 4, struct cros_ec_command *)

#define RETIMER_NAME_MAX	64
#define CROS_EC_DATA_LEN	64
struct retimer_param {
	u32 retimer_on_usbc_port;            /* USBC port */
	u32 retimer_slave_addr;              /* retimer I2C slave 7bit address */
	u8  retimer_names[RETIMER_NAME_MAX]; /* retimer chip id */
} __packed;

#define CROS_EC_ACK_SUCC	1
#define CROS_EC_ACK_FAIL	2
#define CROS_EC_ACK_TIMEOUT	3
struct cros_retimer_cmd {
	u8 ack;
	u8 port;
	u8 addr;
	u8 offset;
	u8 data_len;
	u8 data[CROS_EC_DATA_LEN];
} __packed;

/* Platform-specific data for the Chrome OS EC EC Retimer controller */
struct cros_ec_retimer_data {
	struct device *dev;
	struct cros_ec_dev *ec;
	struct miscdevice misc;
	u8 user;
	dev_t d;
	struct cdev retimer_cdev;
	struct class *dev_class;
	u32 ec_retimer_cnt;
	struct retimer_param rp[EC_RETIMER_MAX_NUM];
};

#endif /* CROS_EC_RETIMER */
