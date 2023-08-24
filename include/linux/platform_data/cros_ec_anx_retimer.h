/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright(c) 2023, Analogix Semiconductor.
 *
 * This driver provides the ability to view and manage analogix anx7452
 * retimer through the Chrome OS EC.
 */

#ifndef _CROS_EC_ANX_RETIMER_H_
#define _CROS_EC_ANX_RETIMER_H_

#define DRV_NAME "cros-ec-anx-update"

#define RETIMER_IOC		'r'
#define CMD_RETIMER_GET_VER	_IOR(RETIMER_IOC,  100, unsigned char *)
#define CMD_RETIMER_INIT	_IOW(RETIMER_IOC,  101, int)
#define CMD_RETIMER_INIT	_IOW(RETIMER_IOC,  101, int)
#define CMD_RETIMER_WRITE	_IOW(RETIMER_IOC,  102, unsigned char *)
#define CMD_RETIMER_WRITE_DONE	_IOW(RETIMER_IOC,  103, int)

#define EC_RETIMER_MAX_NUM	8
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

struct retimer_private {
	struct cros_ec_dev *ec;
	struct device *dev;
	struct cdev cdev;
	u32 retimer_on_usbc_port; /* USBC port */
	u32 retimer_slave_addr;   /* retimer I2C slave 7bit address */
	u32 current_chunks;
	u8 retimer_node_name[RETIMER_NAME_MAX];
	bool registered;
	bool used;
};

struct anx_retimer_firmware {
	u32 current_chunks;
	u8 data[RETIMER_DATA_LEN];
} __packed;

/* Platform-specific data for the Chrome OS EC EC Retimer controller */
struct cros_ec_retimer_data {
	struct device *dev;
	struct cros_ec_dev *ec;
	dev_t dev_id;
	int major_id;
	u8 user;
	dev_t d;
	u32 retimer_count;
	struct retimer_private rt[EC_RETIMER_MAX_NUM];
};

#endif /* _CROS_EC_ANX_RETIMER_H_ */
