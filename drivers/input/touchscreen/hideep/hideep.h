/*************************************************************************
 * Copyright (C) 2012 Hideep, Inc.
 * kim.liao@hideep.com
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
 *************************************************************************/

#ifndef _LINUX_HIDEEP_H
#define _LINUX_HIDEEP_H

/*************************************************************************
 * this is include special HEAD file.
 *************************************************************************/
#ifdef CONFIG_FB
	#include <linux/fb.h>
	#include <linux/notifier.h>
#endif

/*************************************************************************
 * this is include normal HEAD file.
 *************************************************************************/
#include <linux/of_gpio.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/input.h>
#include <asm/uaccess.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/regulator/consumer.h>
#include <linux/firmware.h>
#include <linux/pinctrl/consumer.h>
#include <linux/pinctrl/pinctrl.h>
#include <linux/pinctrl/machine.h>
#include <linux/kthread.h>
#include <linux/random.h>
#include <linux/slab.h>
#include <linux/sched.h>
#include <linux/sched/rt.h>
#include <linux/task_work.h>
#include <linux/rtc.h>
#include <linux/syscalls.h>
#include <linux/timer.h>
#include <linux/time.h>
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/hrtimer.h>
#include <linux/i2c.h>
#include <linux/irq.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/input/mt.h>
#include <linux/fs.h>
#include <linux/completion.h>
#include <linux/platform_device.h>
#include <linux/miscdevice.h>
#include <linux/init.h>
#include <linux/gfp.h>
#include <linux/kobject.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/module.h>
#include <linux/poll.h>
#include <linux/dma-mapping.h>
#include <linux/fcntl.h>
#include <linux/unistd.h>
#include <linux/version.h>
#include <linux/acpi.h>

#include <linux/iio/iio.h>
#include <linux/iio/sysfs.h>
#include <linux/iio/buffer.h>
#include <linux/iio/events.h>
#include <linux/iio/kfifo_buf.h>
#include <linux/iio/trigger_consumer.h>
#include <linux/iio/trigger.h>

/*************************************************************************
 * definition part.
 * define is (open, set, enable) if not, is (close, clear, disable)
 * some special switch of functions.
 *************************************************************************/

/* HIDEEP_PROTOCOL_2_0 is for protocol 2.0. */
#define HIDEEP_PROTOCOL_2_0

/* HIDEEP_TYPE_B_PROTOCOL is for input_dev, if define , using TYPE_B, otherwise TYPE_A. */
#define HIDEEP_TYPE_B_PROTOCOL

/* HIDEEP_DWZ_VERSION_CHECK if define, it will check dwz version. */
#define HIDEEP_DWZ_VERSION_CHECK

/* HIDEEP_KEYBUTTON if define, it will use key button. */
#define HIDEEP_SUPPORT_KEY

#define HIDEEP_DD_VERSION_MAJOR			1
#define HIDEEP_DD_VERSION_MINOR 		2
#define HIDEEP_DD_DESCRIPTION			"HiDeep reference Device Driver"

/*************************************************************************
 * Firmware name & size.
 *************************************************************************/
#ifdef CONFIG_TOUCHSCREEN_HIDEEP_CRIMSON
#define FIRMWARE_SIZE					48 * 1024
#define INF_SIZE						1 * 1024
#define DATA_SIZE						FIRMWARE_SIZE + INF_SIZE
#endif

#ifdef CONFIG_TOUCHSCREEN_HIDEEP_LIME
#define FIRMWARE_SIZE					64 * 1024
#define INF_SIZE						2 * 1024
#define DATA_SIZE						FIRMWARE_SIZE + INF_SIZE
#endif

/*************************************************************************
 * board porting config
 *************************************************************************/
#define HIDEEP_DEV_NAME					"HiDeep_Dev"
#define HIDEEP_TS_NAME					"HiDeep Touchscreen"
#define HIDEEP_DEBUG_DEVICE_NAME		"hideep_debug"
#define HIDEEP_I2C_NAME					"hideep_ts"

/*************************************************************************
 * register addr
 *************************************************************************/
/* Touch & key event */
#define HIDEEP_EVENT_COUNT_ADDR			0x240
#define HIDEEP_TOUCH_DATA_ADDR			0x242
#define HIDEEP_KEY_DATA_ADDR			0x2A6
#define HIDEEP_RAW_DATA_ADDR			0x1000

/* command list */
#define HIDEEP_RESET_CMD				0x9800
#define HIDEEP_OPMODE_CMD				0x9804
#define HIDEEP_SWTICH_CMD				0x9805
#define HIDEEP_SLEEP_CMD				0x980D

/*************************************************************************
 * multi-touch & key definitions.
 *************************************************************************/
#define HIDEEP_MT_MAX					10
#define HIDEEP_KEY_MAX					3

/* multi touch event bit */
#define HIDEEP_MT_ALWAYS_REPORT			0
#define HIDEEP_MT_TOUCHED				1
#define HIDEEP_MT_FIRST_CONTACT			2
#define HIDEEP_MT_DRAG_MOVE				3
#define HIDEEP_MT_RELEASED				4
#define HIDEEP_MT_PINCH					5
#define HIDEEP_MT_PRESSURE				6

/* key event bit */
#define HIDEEP_KEY_RELEASED				0x20
#define HIDEEP_KEY_PRESSED				0x40
#define HIDEEP_KEY_FIRST_PRESSED		0x80
#define HIDEEP_KEY_PRESSED_MASK			0xC0

/*************************************************************************
 * HIDEEP PROTOCOL 
 *************************************************************************/
#ifdef  HIDEEP_PROTOCOL_2_0
struct hideep_mt_t {
	unsigned short x;
	unsigned short y;
	unsigned short z;
	unsigned char w;
	unsigned char flag;
	unsigned char type;
	unsigned char index;
};
#else
struct hideep_mt_t {
	unsigned char flag;
	unsigned char index;
	unsigned short x;
	unsigned short y;
	unsigned char z;
	unsigned char w;
};
#endif

struct hideep_key_t {
	unsigned char flag;
	unsigned int key;
};

/*************************************************************************
 * IC State
 *************************************************************************/
enum e_dev_state {
	state_init = 1,
	state_normal,
	state_sleep,
	state_updating,
	state_debugging,
	state_uninit,
};

/*************************************************************************
 * Firmware info
 *************************************************************************/
struct dwz_info_t {
	unsigned int code_start;				// code start addr
	unsigned char code_crc[12];				// code crc

	unsigned int c_code_start;				// custom code start addr
	unsigned short c_code_len;				// custom code length
	unsigned short gen_ver;					// generation version

	unsigned int vr_start;					// VR code start addr
	unsigned short vr_len;					// VR code length
	unsigned short rsv0;

	unsigned int ft_start;					// FT start  addr
	unsigned short ft_len;					// FT length
	unsigned short vr_version;				// VR version

	unsigned short boot_ver;				// bootloader version
	unsigned short core_ver;				// core version
	unsigned short custom_ver;				// custom version
	unsigned short release_ver;				// Release version

	unsigned char factory_id;				// Factory ID
	unsigned char panel_type;				// Panel type
	unsigned char model_name[6];			// model name
	unsigned short product_code;			// product code
	unsigned short extra_option;			// extra option

	unsigned short product_id;				// FT major verion
	unsigned short vendor_id;				// FT minor version
};

/*************************************************************************
 * driver information for hideep_t by device tree
 *************************************************************************/
struct hideep_platform_data_t {
	unsigned int max_x;						// max coord x
	unsigned int max_y;						// max coord y
	unsigned int max_z;						// max coord z
	unsigned int max_w;						// max coord w

	const char *int_mode;					//interrupt mode

#if defined(CONFIG_ARM) || defined(CONFIG_ARM64)
	int irq_gpio;
	int reset_gpio;

	const char *regulator_vdd;				//vdd regulator name
	const char *regulator_vid;				//vid regulator name
	
	struct regulator *vcc_vdd;				// main voltage
	struct regulator *vcc_vid;				// I/O voltage

	struct pinctrl *pinctrl;
	struct pinctrl_state *reset_up;
	struct pinctrl_state *reset_down;
	struct pinctrl_state *intb_ctrl;
#endif	
	unsigned int res_x;
	unsigned int res_y;
};

struct hideep_debug_dev_t {
	struct miscdevice misc;

	wait_queue_head_t i_packet;

	unsigned int ready;
	unsigned char *vr_buff;
	unsigned char *img_buff;
	unsigned short vr_size;

	bool debug_enable;
	bool release_flag;

	struct hideep_t *ts;
};

struct hideep_iio_t {
	struct iio_dev *hideep_iio;
	struct iio_trigger *trig;
	unsigned short iio_buff[1];
};

struct hideep_function_list_t {
	//core
	int (*i2c_read)(struct hideep_t *, unsigned short, unsigned short, unsigned char *);
	int (*i2c_write)(struct hideep_t *, unsigned short, unsigned short, unsigned char *);
	void (*reset_ic)(struct hideep_t *);
	void (*power)(struct hideep_t *, int);

	//isp 
	int (*update_all)(struct hideep_t *, const char *);
	int (*update_part)(struct hideep_t *, unsigned char *, int , int, bool);
	int (*get_dwz_info)(struct hideep_t *);
	void (*sp_func)(struct hideep_t *, unsigned char *, int, int);
};

struct hideep_t {
	struct i2c_client *client;
	struct input_dev *input_dev;
	struct hideep_platform_data_t *p_data;
	
	struct mutex dev_mutex;
	struct mutex i2c_mutex;
	
	struct hideep_debug_dev_t debug_dev;
	struct hideep_function_list_t *hideep_api;

	// kernel thread
	struct task_struct *hthread_event;
	struct task_struct *hthread_fw_update;
	struct sched_param	hthread_sched;
	
	bool suspended;
	enum e_dev_state dev_state;

#ifdef CONFIG_HAS_EARLYSUSPEND
	struct early_suspend early_suspend;
#endif

#ifdef CONFIG_FB
	struct notifier_block fb_notif;
#endif

	long tch_bit;
	unsigned int tch_count;
	unsigned int key_count;
	unsigned int lpm_count;
	
	struct hideep_mt_t touch_evt[HIDEEP_MT_MAX];

#ifdef HIDEEP_SUPPORT_KEY
	struct hideep_key_t key_evt[HIDEEP_KEY_MAX];
	int key_codes[HIDEEP_KEY_MAX];
#endif

#ifdef CONFIG_HIDEEP_AULU_Z
	struct hideep_iio_t *h_iio;
	bool cal_enable;
#endif

	unsigned char i2c_buf[256];
	struct dwz_info_t *dwz_info;

	bool manually_update;
};

extern unsigned int logflags;

/*************************************************************************
 * function define
 *************************************************************************/
int hideep_debug_init(struct hideep_t *ts);
void hideep_debug_uninit(void);

int hideep_sysfs_init(struct hideep_t *ts);
int hideep_sysfs_exit(struct hideep_t *ts);

void hideep_isp_init(struct hideep_t *ts);

int hideep_iio_register(struct hideep_t *ts);

/*************************************************************************
 * debug message
 *************************************************************************/
#define HIDEEP_LOG_DEBUG		(1 << 0)
#define HIDEEP_LOG_COORD		(1 << 1)
#define HIDEEP_LOG_I2C			(1 << 2)
#define HIDEEP_LOG_UPDATE		(1 << 3)
#define HIDEEP_LOG_IC_DBG		(1 << 4)
#define HIDEEP_LOG_POWER		(1 << 5)
#define HIDEEP_LOG_SETTING		(HIDEEP_LOG_IC_DBG | HIDEEP_LOG_POWER | HIDEEP_LOG_UPDATE)

//#define HIDEEP_LOG_SETTING		0x3f

#define ts_log_err(a, arg...)	\
	printk(KERN_ERR HIDEEP_DEV_NAME " %s:%d "a"\n", __FUNCTION__, __LINE__, ##arg)

#define ts_log_info(a, arg...)	\
	printk(KERN_INFO HIDEEP_DEV_NAME " %s:%d "a"\n", __FUNCTION__, __LINE__, ##arg)

#define ts_log_debug(a, arg...)	\
do {	\
	if (logflags & HIDEEP_LOG_DEBUG)	\
		printk(KERN_DEBUG HIDEEP_DEV_NAME " %s:%d "a"\n", __FUNCTION__, __LINE__, ##arg);	\
} while(0)

#define ts_log_coord(a, arg...)	\
do {	\
	if (logflags & HIDEEP_LOG_COORD)	\
		printk(KERN_ERR "[%s][%d]hdp:"a"\n", __FUNCTION__, __LINE__, ##arg);	\
} while(0)

#define ts_log_i2c(a, arg...)	\
do {	\
	if (logflags & HIDEEP_LOG_I2C)	\
		printk(KERN_DEBUG HIDEEP_DEV_NAME "_i2c %s:%d " a "\n", __FUNCTION__, __LINE__, ##arg);	\
} while(0)

#define ts_log_update(a, arg...)	\
do {	\
	if (logflags & HIDEEP_LOG_UPDATE)	\
		printk(KERN_DEBUG HIDEEP_DEV_NAME "_update %s:%d " a "\n", __FUNCTION__, __LINE__, ##arg);	\
} while(0)

#define ts_log_ic_dbg(a, arg...)	\
do {	\
	if (logflags & HIDEEP_LOG_IC_DBG)	\
		printk(KERN_DEBUG HIDEEP_DEV_NAME "_dbg %s:%d " a "\n", __FUNCTION__, __LINE__, ##arg);	\
} while(0)

#define ts_log_power(a, arg...)	\
do {	\
	if (logflags & HIDEEP_LOG_POWER)	\
		printk(KERN_DEBUG HIDEEP_DEV_NAME "_pwr %s:%d " a "\n", __FUNCTION__, __LINE__, ##arg);	\
} while(0)
	
#endif
