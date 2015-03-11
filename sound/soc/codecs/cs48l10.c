/*
 * Audio  * cs48L10.c  --  CS48L10 DSP driver
 *
 * Copyright 2010 Cirrus Logic, Inc.
 *
 * Author: Paul Handrigan <Paul.Handrigan@cirrus.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA
 * 02110-1301 USA
 *
 */
#define DEBUG 1

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/types.h>
#include <linux/fcntl.h>
#include <linux/interrupt.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/errno.h>
#include <linux/i2c.h>
#include <linux/init.h>
#include <linux/delay.h>
#include <linux/spi/spi.h>
#include <linux/firmware.h>
#include <linux/gpio/consumer.h>
#include <linux/irq.h>
#include <linux/wakelock.h>
#include <linux/time.h>
#include <linux/clk.h>

#include <linux/io.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <asm/uaccess.h>
#include <linux/hrtimer.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <sound/soc.h>
#include <sound/soc-dapm.h>

#include "cs48l10.h"

#define CS48L10_BOOT_ASSIST_PROJECT_NAME "boot_assist"
#define CS48L10_DEFAULT_PROJECT_ID	0

#define CS48L10_MALLOC_ERR 0x81000000
#define CS48L10_PLL_ERR 0x81000002

#define CS48L10_SPI_BUSY_WAIT_USEC	(100)	/* usec */
#define CS48L10_SPI_INT_WAIT_MSEC	(2)	/* msec */

#define PREKICKSTART_CFG        0x00
#define KICKSTART_CFG           0x01
#define INITIAL_CFG		0x02

/* Chas response codes */
#define CS48L10_BOOT_START 		0x00000001
#define CS48L10_BOOT_SUCCESS		0x00000002
#define CS48L10_APP_START 		0x00000004
#define CS48L10_BOOT_READY		0x00000005

#define CS48L10_MAX_SNAPSHOTS		100

#define FLASH_IMAGE_MARKER		0x1a2b3c4d

/* slots for OS/MPM/VPM/PPM */
#define MAX_ULDS_PER_SET 5

/** maximum number of characters that can be used for display names.
 *
 * MAX_DISPLAY_LENGTH%sizeof(u32) must == 0, for checksum calculation to be correct
 */
#define MAX_DISPLAY_LENGTH 15

/* Address offset for the version id of the firmware. */
#define FW_VERSION_OFFSET 0x20

/* DSP Boot Loader Write Messages */
static const u32 cs48l10_soft_boot[] = {0x81000009, 0x00000001};
static const u32 cs48l10_slave_boot[] = {0x80000000};
static const u32 cs48l10_soft_reset[] = {0x40000000};
static const u32 cs48l10_sleep_cmd[] = {0x81000009, 0x00000120};
static const u32 cs48l10_wakeup_cmd[] = {0x81000009, 0x00000000};

/* Mute Commands */
static const u32 cs48l10_mute_cmd[] = {0x83000001, 0x00000001};
static const u32 cs48l10_unmute_cmd[] = {0x83000001, 0x00000000};

/* a flash image pointer to a .cfg set of words. */
struct cfg_ptr {
	u32 cfg_length;
	u32 cfg_ptr;
};

struct uld_ptr {
	u32 uld_length;
	u32 uld_ptr;
};

struct project_str {
	u8 input_src;
	u8 input_fs;
	u8 output_fs;
	u8 reserved;
	struct uld_ptr uld_address[MAX_ULDS_PER_SET];
	u32 memory_configuration;
	u32 memory_map;
	/* first two snapshots are prekick and initial */
	struct cfg_ptr snapshot[];
};

struct project_master_list_str {
	u32 num_projects;
	u32 cfgs_per_project;
	u32 row_size;
};

/*
 * data structure containing the displayable name for the project and all
 * snapshots.
 *
 * Names for the prekick, kickstart, and initial snapshots are NOT considered
 * displayable.
 */
struct project_display {
	char project_name[MAX_DISPLAY_LENGTH + 1];
	char snapshot_name[CS48L10_MAX_SNAPSHOTS][MAX_DISPLAY_LENGTH + 1];
};

/* the project display text master list.  */
struct project_display_list {
	u32 num_projects;	/* should be the same as project_master_list.num_projects */
	u32 max_snapshot_names;	/* will be less than project master_list */
	u32 row_size;	/* bytes per row == bytes per project */
};

/* The initial index part of the flash image. */
struct flash_image_index {
	/* start marker of the flash image. */
	u32 start_marker;

	/* address of the end marker for the flash image. */
	u32 image_trailer_marker_ptr;

	u32 image_checksum;	/* not currently used. */

	/* master pointer list of all ULDs in flash. */
	u32 project_master_list_size;	/* in bytes */
	u32 project_master_list_ptr;

	/* address of text display structure. */
	u32 project_display_ptr;

	/*
	 * Words to use for HCMB boot message. If first word is zero,
	 * this is slave boot project.
	 */
	u32 hcmb_message[2];
	u32 fw_version_ptr;
};

struct cs48l10_firmware {
	u32 firmware_size;
	const u8 *firmware_data;
	int current_project;

	/*
	 * Structure of flash addresses to DSP code (.uld) and
	 * configurations (.cfg)
	 */
	struct project_master_list_str *pmaster_list;
	struct project_str *projects;
	struct project_display_list *pdisplay_list;
	struct project_display* project_names;
};

struct unsol_message {
	u32 data[2];
	unsigned int timestamp_us;
	struct list_head link;
};

static int cs48l10_busy(struct cs48l10 *cs48l10)
{
	int retry = 100;

	while (retry--) {
		if (gpiod_get_value(cs48l10->gpio_busy) == 0)
			return 0;

		udelay(CS48L10_SPI_BUSY_WAIT_USEC);
	}

	dev_err(cs48l10->dev,"%s exhausted retries while waiting", __func__);
	return -ETIMEDOUT;
}

static int cs48l10_write_word(struct cs48l10 *cs48l10, u32 val)
{
	u32 dsp_word = cpu_to_be32(val);

	dev_dbg(cs48l10->dev,"%s %08x\n", __func__, val);

	cs48l10_busy(cs48l10);

	return cs48l10->ops->write_word(cs48l10, &dsp_word);
}

static int cs48l10_read_word(struct cs48l10 *cs48l10, u32 *val)
{
	u32 dsp_word;
	int ret;

	ret = cs48l10->ops->read_word(cs48l10, &dsp_word);
	*val = be32_to_cpu(dsp_word);
	dev_dbg(cs48l10->dev,"%s %08x\n", __func__, *val);

	return ret;
}

static int cs48l10_write_buf(struct cs48l10 *cs48l10, const u8 *buf, int len)
{
	const u32 *word_buf = (const u32 *)buf;
	unsigned int i;
	int ret;

	for (i = 0; i < len / 4; i++) {
		cs48l10_busy(cs48l10);

		ret = cs48l10->ops->write_word(cs48l10, word_buf + i);
		if (ret < 0)
			return ret;
	}

	return 0;
}

static int cs48l10_write_then_read(struct cs48l10* cs48l10,
				   const u32 *txwords, int txlen,
				   u32 *rxwords, int rxlen)
{
	int ret, rxread = 0;
	unsigned long flags;

	cs48l10->rx_data_available = 0;

	/*Increment the sol count to show the isr how many soliciated
	 messages are expecting */
	spin_lock_irqsave(&cs48l10->sol_spinlock, flags);
	cs48l10->sol_count++;
	spin_unlock_irqrestore(&cs48l10->sol_spinlock, flags);

	dev_dbg(cs48l10->dev,"%s wcnt %d txw %08x\n", __func__, txlen, txlen ? *txwords : 0);

        /* Send the DSP command words */
	while (txlen--) {
		if ((ret = cs48l10_write_word(cs48l10, *txwords)) < 0)
			return ret;
		txwords ++;
	}
	/* Wait for nINT */
	ret = wait_event_interruptible_timeout(cs48l10->rx_data_wait,
				!gpiod_get_value(cs48l10->gpio_int), 1 *  HZ);
	if (ret < 0) {
		dev_err(cs48l10->dev,
				"%s(): Waiting for DSP response failed with err %d\n",
				__func__, ret);
		//return ret;
	}

	if (!ret) {
		dev_err(cs48l10->dev,
				"%s(): Timeout while waiting for dsp response\n",
				__FUNCTION__);
		//return -ETIMEDOUT;
	}
	//dev_dbg(cs48l10->dev,"%s got responce\n", __func__);

        /* Read DSP response */
	while (rxlen --) {
		cs48l10_read_word(cs48l10, rxwords);
		rxwords ++; rxread ++;
		if (gpiod_get_value(cs48l10->gpio_int))
		    break;
	}

	/*Decrement the sol count to show the isr how many soliciated messages
	are expecting */
	spin_lock_irqsave(&cs48l10->sol_spinlock, flags);
	cs48l10->sol_count--;
	spin_unlock_irqrestore(&cs48l10->sol_spinlock, flags);

	cs48l10->rx_data_available = 0;

	dev_dbg(cs48l10->dev,"%s rcnt %d rxw %08x\n", __func__, rxread, rxread ? *(--rxwords) : 0);

	return rxread;
}

/* CS48L10_nINT irq handler */
static irqreturn_t cs48l10_int_handler(int irq, void *data)
{
	struct cs48l10 *cs48l10 = (struct cs48l10 *)data;
	unsigned long flags;
	int sol;

	spin_lock_irqsave(&cs48l10->sol_spinlock, flags);
	sol = cs48l10->sol_count;
	spin_unlock_irqrestore(&cs48l10->sol_spinlock, flags);


	cs48l10->rx_data_available = !gpiod_get_value(cs48l10->gpio_int);
	dev_dbg(cs48l10->dev, "INT sc=%d %s\n", sol, cs48l10->rx_data_available ? "":"NO DATA!?");
	//WARN_ON(!cs48l10->rx_data_available);

	/* Checks to see if the message is soliciated or not.  If not,
	 * schedule the unsol message task.
	*/
	if (sol == 0)
		schedule_work(&cs48l10->unsol_work);
	else
		wake_up_interruptible(&cs48l10->rx_data_wait);

	return IRQ_HANDLED;
}

#define CS48L10_MAX_UNSOL_MESS 1
#define CS48L10_MAX_LIST_SIZE 50
/* Back end task for handling unsolicited messages on interrupt */
static void unsol_dsp_mess(struct work_struct *work)
{
	int i;
	u32 dsp_data1 = -1;
	u32 dsp_data2 = -1;
	struct unsol_message *umsg;
	struct unsol_message *del_umsg;

	struct cs48l10 *cs48l10 =
                container_of(work, struct cs48l10, unsol_work);

	dev_dbg(cs48l10->dev,"%s\n", __func__);

	mutex_lock(&cs48l10->lock);

	for(i = 0; i < CS48L10_MAX_UNSOL_MESS && !gpiod_get_value(cs48l10->gpio_int); i++) {
		umsg = kzalloc(sizeof(struct unsol_message),
							GFP_KERNEL);
		if (umsg == NULL) {
			dev_err(cs48l10->dev,
				"Cannot allocate memory in %s\n", __FUNCTION__);
			return;
		}

		umsg->timestamp_us = jiffies_to_msecs(jiffies);

		/* Unsolicited messages are two 32 bit words. */
		cs48l10_read_word(cs48l10, &dsp_data1);
		if (!gpiod_get_value(cs48l10->gpio_int))
			cs48l10_read_word(cs48l10, &dsp_data2);

		umsg->data[0] = dsp_data1;
		umsg->data[1] = dsp_data2;

		dev_dbg(cs48l10->dev,"%s dsp_w1 %08x dsp_w2 %08x\n", __func__, dsp_data1, dsp_data2);

		if(cs48l10->unsol_length >= CS48L10_MAX_LIST_SIZE) {
			/*Remove the first element */
			WARN_ON(list_empty(&cs48l10->unsol_list));
			if (!list_empty(&cs48l10->unsol_list)) {
				del_umsg = list_first_entry(&cs48l10->unsol_list,
								struct unsol_message, link);
				list_del(&del_umsg->link);
				kfree(del_umsg);
			}
		} else {
			cs48l10->unsol_length++;
		}
		list_add_tail(&umsg->link, &cs48l10->unsol_list);
	}
	mutex_unlock(&cs48l10->lock);
}

/* DSP hardware reset */
static int cs48l10_dsp_reset(struct cs48l10 *cs48l10)
{
	int ret;
	u32 dsp_result;
	unsigned long flags;

	dev_dbg(cs48l10->dev, "%s RESET\n", __func__);

	/* Increment the sol count to show the isr how many soliciated messages
	 * are expecting
	 */
	spin_lock_irqsave(&cs48l10->sol_spinlock, flags);
	cs48l10->sol_count++;
	spin_unlock_irqrestore(&cs48l10->sol_spinlock, flags);

	gpiod_set_value(cs48l10->gpio_reset, 1);

	gpiod_direction_output(cs48l10->gpio_busy, 0);

	udelay(400);

	gpiod_set_value(cs48l10->gpio_reset, 0);

	gpiod_direction_input(cs48l10->gpio_busy);

	ret = wait_event_interruptible_timeout(cs48l10->rx_data_wait,
			!gpiod_get_value(cs48l10->gpio_int), 5 * HZ);
	if (ret < 0) {
		dev_err(cs48l10->dev,
			"%s(): Waiting for BOOT_READY failed with err %d\n",
			__func__, ret);
		return ret;
	}
	if (!ret) {
		dev_err(cs48l10->dev,
			"%s(): Timeout while waiting for BOOT_READY (%08x)\n",
			__FUNCTION__, CS48L10_BOOT_READY);
		return -ETIMEDOUT;
	}

	/* Decrement the sol count to show the isr how many soliciated
	 * messages are expecting.
	 */
	spin_lock_irqsave(&cs48l10->sol_spinlock, flags);
	cs48l10->sol_count--;
	spin_unlock_irqrestore(&cs48l10->sol_spinlock, flags);

	cs48l10_read_word(cs48l10, &dsp_result);

	/* BOOT_READY expected  */
	if (dsp_result != CS48L10_BOOT_READY) {
		dev_err(cs48l10->dev,
			"%s DSP result = 0x%08x, expected %08x\n",
			__func__, dsp_result, CS48L10_BOOT_READY);
		return -EIO;
	}

	return 0;
}

static inline bool fw_range_is_valid(struct cs48l10_firmware *fw, u32 base,
				     u32 len)
{
	return base < fw->firmware_size && (base + len) <= fw->firmware_size &&
		(base + len) > base;
}

static inline struct project_display *
fw_get_project_display(struct cs48l10_firmware *fw, int index)
{
	u32 row_size = be32_to_cpu(fw->pdisplay_list->row_size);

	return (struct project_display *)((u8 *)fw->project_names +
					  row_size * index);
}

static inline struct project_str *
fw_get_project(struct cs48l10_firmware *fw, int index)
{
	u32 row_size = be32_to_cpu(fw->pmaster_list->row_size);

	return (struct project_str *)((u8 *) fw->projects +
				      row_size * index);
}

/* Loads a configuration/snapshot using the number specified. */
static int cs48l10_fw_load_config(struct cs48l10 *cs48l10, int cfg)
{
	struct cs48l10_firmware *fw = cs48l10->fw;
	struct project_str *proj = fw_get_project(fw, fw->current_project);
	u32 cfg_ptr, bufsize;
	struct cfg_ptr *pcfg;
	int ret;

	/*
	 * Get Snapshot[cfg] ptr and address from flash, only 1 snapshot ptr and
	 * address is saved in the MCU RAM.
	 */
	pcfg = &proj->snapshot[cfg];
	if (!fw_range_is_valid(fw, (u8 *)pcfg - fw->firmware_data,
			       sizeof(*pcfg)))
		return -EINVAL;

	cfg_ptr = be32_to_cpu(pcfg->cfg_ptr);
	bufsize = be32_to_cpu(pcfg->cfg_length);
	if (!fw_range_is_valid(fw, cfg_ptr, bufsize))
		return -EINVAL;

	if (bufsize && cfg_ptr) {
		ret = cs48l10_write_buf(cs48l10, fw->firmware_data + cfg_ptr,
					bufsize);
		if (ret < 0)
			return ret;
	}

	dev_dbg(cs48l10->dev, "CFG[%d] for project[%d] %d bytes [OK]\n",
		cfg, fw->current_project, bufsize);
	return 0;
}

/* This function boots the uld at the specified firmware offset. */
static int cs48l10_fw_slave_boot_uld(struct cs48l10 *cs48l10, u32 addr,
					u32 size)
{
	struct cs48l10_firmware *fw = cs48l10->fw;
	u32 dsp_result;
	unsigned long flags;
	int ret;

	spin_lock_irqsave(&cs48l10->sol_spinlock, flags);
	cs48l10->sol_count++;
	spin_unlock_irqrestore(&cs48l10->sol_spinlock, flags);

	/* Send SLAVE_BOOT message */
	ret = cs48l10_write_then_read(cs48l10, cs48l10_slave_boot,
				      ARRAY_SIZE(cs48l10_slave_boot),
				      &dsp_result, 1);
	if (ret < 0)
		return ret;

	/* BOOT_START expected  */
	if (dsp_result != CS48L10_BOOT_START) {
		dev_err(cs48l10->dev,
			"DSP result = 0x%08x, expected %08x\n", dsp_result,
			CS48L10_BOOT_START);
		return -EIO;
	}

	dev_dbg(cs48l10->dev, "\t@ %08x, size %d\n", addr, size);

	if (!fw_range_is_valid(fw, addr, size))
		return -EINVAL;

	cs48l10->rx_data_available = 0;

	ret = cs48l10_write_buf(cs48l10, fw->firmware_data + addr, size);
	if (ret < 0)
		return ret;

	ret = wait_event_interruptible_timeout(cs48l10->rx_data_wait,
                        cs48l10->rx_data_available, 5 * HZ);
	if (ret < 0) {
		dev_err(cs48l10->dev,
			"Waiting for DSP response failed with err %d\n", ret);
		return ret;
	}
	if (!ret) {
		dev_err(cs48l10->dev,
			"Timeout while waiting for dsp response\n");
		return -ETIMEDOUT;
	}

	/* Decrement the sol count to show the isr how many soliciated
	 * messages are expecting.
	 */
	spin_lock_irqsave(&cs48l10->sol_spinlock, flags);
	cs48l10->sol_count--;
	spin_unlock_irqrestore(&cs48l10->sol_spinlock, flags);

	/* Read DSP response */
	ret = cs48l10_read_word(cs48l10, &dsp_result);
	if (ret < 0)
		return ret;

	/* BOOT_SUCCESS expected  */
	if (dsp_result != CS48L10_BOOT_SUCCESS) {
		dev_err(cs48l10->dev,
			"DSP result = 0x%08x, expected %08x\n", dsp_result,
			CS48L10_BOOT_SUCCESS);
		return -EIO;
	}

	dev_dbg(cs48l10->dev, "\t@ %08x, size %d [OK]\n", addr, size);

	return 0;
}

static int cs48l10_fw_load_project(struct cs48l10 *cs48l10, int project_id,
				   int snapshot_id)
{
	struct cs48l10_firmware *fw = cs48l10->fw;
	struct project_str *proj = fw_get_project(fw, project_id);
	struct project_display *pd = fw_get_project_display(fw, project_id);
	u32 dsp_result;
	unsigned int i;
	int ret;

	dev_dbg(cs48l10->dev, "Project[%d] %s\n", project_id, pd->project_name);
	dev_dbg(cs48l10->dev, "Project Input Src %02x\n", proj->input_src);
	dev_dbg(cs48l10->dev, "Project Input FS %02x\n", proj->input_fs);
	dev_dbg(cs48l10->dev, "Project Output FS %02x\n", proj->output_fs);

	for (i = 0; i < MAX_ULDS_PER_SET; i++) {
		struct uld_ptr *uld = &proj->uld_address[i];

		if (uld->uld_length == 0)
			continue;

		dev_dbg(cs48l10->dev, "ULD[%d]\n", i);
		ret = cs48l10_fw_slave_boot_uld(cs48l10,
						be32_to_cpu(uld->uld_ptr),
						be32_to_cpu(uld->uld_length));
		if (ret < 0)
			return ret;
	}

	/* Send SOFT_RESET message */
	ret = cs48l10_write_then_read(cs48l10, cs48l10_soft_reset,
				      ARRAY_SIZE(cs48l10_soft_reset),
				      &dsp_result, 1);
	if (ret < 0)
		return ret;

	if (dsp_result == CS48L10_BOOT_READY && cs48l10->boot_assist == true) {
		/* We are in boot assist.  We are done here.*/
		return 0;
	} else if (dsp_result != CS48L10_APP_START) {
		dev_err(cs48l10->dev,
			"DSP result = 0x%08x, expected %08x\n", dsp_result,
			CS48L10_APP_START);
		return -EIO;
	}

	/* Load the appropriate project. */
	fw->current_project = project_id;

	cs48l10->ops->set_state(cs48l10, CS48L10_RUNTIME);

	ret = cs48l10_fw_load_config(cs48l10, PREKICKSTART_CFG);
	if (ret < 0)
		return ret;
	ret = cs48l10_fw_load_config(cs48l10, INITIAL_CFG);
	if (ret < 0)
		return ret;
	if (snapshot_id != INITIAL_CFG) {
		ret = cs48l10_fw_load_config(cs48l10, snapshot_id);
		if (ret < 0)
			return ret;
	}
	ret = cs48l10_fw_load_config(cs48l10, KICKSTART_CFG);
	if (ret < 0)
		return ret;

	usleep_range(5000, 6000);

	dev_dbg(cs48l10->dev, "Project[%d] %s Snapshot[%d] [OK]\n", project_id,
		pd->project_name, snapshot_id);

	return 0;
}

static int cs48l10_fw_boot_project(struct cs48l10 *cs48l10, int project_id,
				   int snapshot_id)
{
	struct cs48l10_firmware *fw = cs48l10->fw;
	int ret;

	if (project_id >= be32_to_cpu(fw->pmaster_list->num_projects)) {
		dev_err(cs48l10->dev, "Project %d not found\n", project_id);
		return -EINVAL;
	}

	cs48l10->ops->set_state(cs48l10, CS48L10_PREBOOT);

	ret = cs48l10_dsp_reset(cs48l10);
	if (ret < 0) {
		dev_err(cs48l10->dev, "DSP reset failed: %d\n", ret);
		return ret;
	}

	return cs48l10_fw_load_project(cs48l10, project_id, snapshot_id);
}

/*
 * Performs a hard reset, loads the boot assist project, and loads the
 * default project.
 */
static int cs48l10_fw_bootassist_project(struct cs48l10 *cs48l10,
					 int project_id, int snapshot_id)
{
	struct cs48l10_firmware *fw = cs48l10->fw;
	int ret;

	if (project_id >= be32_to_cpu(fw->pmaster_list->num_projects)) {
		dev_err(cs48l10->dev, "Project %d not found\n", project_id);
		return -EINVAL;
	}

	 /*
	  * The initial spi speed should be set as a fraction of the
	  * reference clock speed.
	  */
	cs48l10->ops->set_state(cs48l10, CS48L10_PREBOOT);

	ret = cs48l10_dsp_reset(cs48l10);
	if (ret < 0) {
		dev_err(cs48l10->dev, "DSP reset failed: %d\n", ret);
		return ret;
	}

	/* Load the boot assist project */
	ret = cs48l10_fw_load_project(cs48l10, cs48l10->boot_assist_project,
				      INITIAL_CFG);
	if (ret < 0)
		return ret;

	/*
	 * The PLL in the dsp should be locked.  We now can use the max
	 * frequency of the SPI bus.
	 */
	cs48l10->ops->set_state(cs48l10, CS48L10_BOOT);

	cs48l10->boot_assist = false;

	/* Now, load the required project */
	return cs48l10_fw_load_project(cs48l10, project_id, snapshot_id);
}

static int cs48l10_fw_parse_firmware(struct cs48l10 *cs48l10)
{
	struct cs48l10_firmware *fw = cs48l10->fw;
	struct flash_image_index *index;
	u32 ptr, len, image_marker;

	fw->firmware_data = cs48l10->osfw->data;
	fw->firmware_size = cs48l10->osfw->size;

	index = (struct flash_image_index *)fw->firmware_data;
	if (!fw_range_is_valid(fw, 0, sizeof(*index)))
		return -EINVAL;

	dev_dbg(cs48l10->dev, "Start Marker:			%08x\n",
		be32_to_cpu(index->start_marker));
	if (be32_to_cpu(index->start_marker) != FLASH_IMAGE_MARKER) {
		dev_dbg(cs48l10->dev, "Bad start marker\n");
		return -EINVAL;
	}

	ptr = be32_to_cpu(index->image_trailer_marker_ptr);
	if (!fw_range_is_valid(fw, ptr, sizeof(image_marker)))
		return -EINVAL;
	image_marker = *(u32 *)(fw->firmware_data + ptr);
	if (be32_to_cpu(image_marker) != FLASH_IMAGE_MARKER) {
		dev_err(cs48l10->dev, "Bad trailer marker: %#x\n",
			 be32_to_cpu(image_marker));
		return -EINVAL;
	}

	dev_dbg(cs48l10->dev, "Trailer Marker Ptr:		%08x\n",
		 be32_to_cpu(index->image_trailer_marker_ptr));
	dev_dbg(cs48l10->dev, "Image Chekcsum:			%08x\n",
		 be32_to_cpu(index->image_checksum));
	dev_dbg(cs48l10->dev, "Project Master List Size:	%08x\n",
		 be32_to_cpu(index->project_master_list_size));
	dev_dbg(cs48l10->dev, "Project Master Ptr:		%08x\n",
		 be32_to_cpu(index->project_master_list_ptr));
	dev_dbg(cs48l10->dev, "Project Text Display Ptr:	%08x\n",
		 be32_to_cpu(index->project_display_ptr));
	dev_dbg(cs48l10->dev, "HCMB[0,1]:			%08x, %08x\n",
		 be32_to_cpu(index->hcmb_message[0]),
		 be32_to_cpu(index->hcmb_message[1]));

	ptr = be32_to_cpu(index->project_master_list_ptr);
	if (!fw_range_is_valid(fw, ptr, sizeof(*fw->pmaster_list)))
		return -EINVAL;
	fw->pmaster_list = (struct project_master_list_str *)
		(fw->firmware_data + ptr);

	dev_dbg(cs48l10->dev, "Master List\n");
	dev_dbg(cs48l10->dev, "Number of Projects:	%d\n",
		 be32_to_cpu(fw->pmaster_list->num_projects));
	dev_dbg(cs48l10->dev, "Max Cfgs per Project:	%d\n",
		 be32_to_cpu(fw->pmaster_list->cfgs_per_project));
	dev_dbg(cs48l10->dev, "Row size:		%d\n",
		 be32_to_cpu(fw->pmaster_list->row_size));

	ptr = be32_to_cpu(index->project_display_ptr); 
	if (!fw_range_is_valid(fw, ptr, sizeof(*fw->pdisplay_list)))
		return -EINVAL;
	fw->pdisplay_list = (struct project_display_list *)
		(fw->firmware_data + ptr);

	dev_dbg(cs48l10->dev, "Display List\n");
	dev_dbg(cs48l10->dev, "Number of Projects(display):	%d\n",
		 be32_to_cpu(fw->pdisplay_list->num_projects));
	dev_dbg(cs48l10->dev, "Max snapshots per Project:	%d\n",
		 be32_to_cpu(fw->pdisplay_list->max_snapshot_names));
	dev_dbg(cs48l10->dev, "Row size:		%d\n",
		 be32_to_cpu(fw->pdisplay_list->row_size));

	ptr = be32_to_cpu(index->project_master_list_ptr) +
		sizeof(*fw->pmaster_list);
	len = be32_to_cpu(fw->pmaster_list->row_size) *
		be32_to_cpu(fw->pmaster_list->num_projects);
	if (!fw_range_is_valid(fw, ptr, len))
		return -EINVAL;
	fw->projects = (struct project_str *)(fw->firmware_data + ptr);

	ptr = be32_to_cpu(index->project_display_ptr) +
		sizeof(*fw->pdisplay_list);
	len = be32_to_cpu(fw->pdisplay_list->row_size) *
		be32_to_cpu(fw->pdisplay_list->num_projects);
	if (!fw_range_is_valid(fw, ptr, len))
		return -EINVAL;
	fw->project_names = (struct project_display *)(fw->firmware_data +
						       ptr);

	return 0;
}

/* Microcondenser Firmware Loader */
static int cs48l10_fw_load(struct cs48l10 *cs48l10)
{
	struct cs48l10_firmware *fw;
	unsigned int i;
	int ret;

	fw = devm_kzalloc(cs48l10->dev, sizeof(*cs48l10->fw), GFP_KERNEL);
	if (!fw)
		return -ENOMEM;
	cs48l10->fw = fw;

	ret = cs48l10_fw_parse_firmware(cs48l10);
	if (ret < 0)
		return ret;

	dev_dbg(cs48l10->dev, "firmware (%u bytes) parsed successfully\n",
		cs48l10->osfw->size);

	cs48l10->boot_assist_project = -1;
	cs48l10->boot_assist = false;
	for (i = 0; i < be32_to_cpu(fw->pmaster_list->num_projects); i++) {
		struct project_display *pd = fw_get_project_display(fw, i);

		if (!memcmp(pd->project_name, CS48L10_BOOT_ASSIST_PROJECT_NAME,
			    strlen(CS48L10_BOOT_ASSIST_PROJECT_NAME))) {
			cs48l10->boot_assist = true;
			cs48l10->boot_assist_project = i;
			break;
		}
	}
	if (cs48l10->boot_assist_project == CS48L10_DEFAULT_PROJECT_ID) {
		dev_err(cs48l10->dev, "Invalid boot assist project\n");
		return -EINVAL;
	}

	if (cs48l10->boot_assist)
		ret = cs48l10_fw_bootassist_project(cs48l10,
						    CS48L10_DEFAULT_PROJECT_ID,
						    INITIAL_CFG);
	else
		ret = cs48l10_fw_boot_project(cs48l10,
					      CS48L10_DEFAULT_PROJECT_ID,
					      INITIAL_CFG);

	return ret;
}

static int cs48l10_dsp_pwr_event(struct snd_soc_dapm_widget *w,
	struct snd_kcontrol *kcontrol, int event)
{
	struct snd_soc_codec *codec = w->codec;
	struct cs48l10 *cs48l10 = snd_soc_codec_get_drvdata(codec);
	u32 dsp_result;
	unsigned int i;
	int ret;

	dev_dbg(codec->dev, "%s evt %d\n", __func__, event);

	switch (event) {
	case SND_SOC_DAPM_PRE_PMU:
		ret = cs48l10_write_then_read(cs48l10, cs48l10_wakeup_cmd,
					      ARRAY_SIZE(cs48l10_wakeup_cmd),
					      &dsp_result, 1);
		if (ret < 0)
			return ret;
		if (dsp_result != CS48L10_APP_START) {
			dev_err(codec->dev, "failed to wake up device\n");
			return -EIO;
		}
		break;
	case SND_SOC_DAPM_POST_PMD:
		for (i = 0; i < ARRAY_SIZE(cs48l10_sleep_cmd); i++) {
			ret = cs48l10_write_word(cs48l10, cs48l10_sleep_cmd[i]);
			if (ret < 0)
				return ret;
		}
		break;
	default:
		break;
	}

	return 0;
}

static const struct snd_soc_dapm_widget cs48l10_dapm_widgets[] = {
	SND_SOC_DAPM_AIF_IN_E("DAI0", "DAI0 Playback", 0, SND_SOC_NOPM, 0, 0,
			 cs48l10_dsp_pwr_event,
			 SND_SOC_DAPM_PRE_PMU | SND_SOC_DAPM_POST_PMD),
	SND_SOC_DAPM_AIF_IN_E("DAI1", "DAI1 Playback", 0, SND_SOC_NOPM, 0, 0,
			 cs48l10_dsp_pwr_event,
			 SND_SOC_DAPM_PRE_PMU | SND_SOC_DAPM_POST_PMD),
	SND_SOC_DAPM_AIF_OUT_E("DAO0", "DAO0 Capture", 0, SND_SOC_NOPM, 0, 0,
			cs48l10_dsp_pwr_event,
			SND_SOC_DAPM_PRE_PMU | SND_SOC_DAPM_POST_PMD),
	SND_SOC_DAPM_AIF_OUT_E("DAO1", "DAO1 Capture", 0, SND_SOC_NOPM, 0, 0,
			cs48l10_dsp_pwr_event,
			SND_SOC_DAPM_PRE_PMU | SND_SOC_DAPM_POST_PMD),
	SND_SOC_DAPM_MIXER_E("DAO_Mixer", SND_SOC_NOPM, 0, 0, NULL, 0,
			cs48l10_dsp_pwr_event,
			SND_SOC_DAPM_PRE_PMU | SND_SOC_DAPM_POST_PMD),
	SND_SOC_DAPM_MIXER_E("DAI_Mixer", SND_SOC_NOPM, 0, 0, NULL, 0,
			cs48l10_dsp_pwr_event,
			SND_SOC_DAPM_PRE_PMU | SND_SOC_DAPM_POST_PMD),
};

static const struct snd_soc_dapm_route cs48l10_dapm_routes[] = {
	{"DAO0", NULL, "DAI0"},
	{"DAO1", NULL, "DAI0"},
	{"DAO0", NULL, "DAI1"},
	{"DAO1", NULL, "DAI1"},
};

static int cs48l10_codec_probe(struct snd_soc_codec *codec)
{
	dev_dbg(codec->dev, "%s codec\n", __func__);
	return 0;
}

static int cs48l10_set_sysclk(struct snd_soc_dai *dai,
			      int clk_id, unsigned int freq, int dir)
{
	struct snd_soc_codec *codec = dai->codec;
	struct cs48l10 *cs48l10 = snd_soc_codec_get_drvdata(codec);

	/* Changing the system clock will require rebooting the DSP */
	return cs48l10->mclk_rate == freq ? 0 : -EINVAL;
}

static int cs48l10_set_dai_fmt(struct snd_soc_dai *dai, unsigned int format)
{
	return 0;
}

static struct snd_soc_codec_driver soc_codec_cs48l10 = {
	.probe = cs48l10_codec_probe,
	.dapm_widgets = cs48l10_dapm_widgets,
	.num_dapm_widgets = ARRAY_SIZE(cs48l10_dapm_widgets),
	.dapm_routes = cs48l10_dapm_routes,
	.num_dapm_routes = ARRAY_SIZE(cs48l10_dapm_routes),
};

static const struct snd_soc_dai_ops cs48l10_dai_ops = {
	.set_sysclk	= cs48l10_set_sysclk,
	.set_fmt	= cs48l10_set_dai_fmt,
};

#define CS48L10_RATES (SNDRV_PCM_RATE_16000 | SNDRV_PCM_RATE_44100 |\
		       SNDRV_PCM_RATE_48000)
#define CS48L10_FORMATS (SNDRV_PCM_FMTBIT_S8 | SNDRV_PCM_FMTBIT_S16_LE |\
                        SNDRV_PCM_FMTBIT_S20_3LE | SNDRV_PCM_FMTBIT_S24_LE |\
                        SNDRV_PCM_FMTBIT_S32_LE)

static struct snd_soc_dai_driver cs48l10_dai[] = {
	{
		.name = "cs48l10-dai0",
		.playback = {
			.stream_name = "DAI0 Playback",
			.channels_min = 1,
			.channels_max = 8,
			.rates = CS48L10_RATES,
			.formats = CS48L10_FORMATS,
		},
		.ops = &cs48l10_dai_ops,
	},
	{
		.name = "cs48l10-dao0",
		.capture = {
			 .stream_name = "DAO0 Capture",
			 .channels_min = 1,
			 .channels_max = 8,
			 .rates = CS48L10_RATES,
			 .formats = CS48L10_FORMATS,
		 },
		.ops = &cs48l10_dai_ops,
	},
	{
		.name = "cs48l10-dai1",
		.playback = {
			.stream_name = "DAI1 Playback",
			.channels_min = 1,
			.channels_max = 8,
			.rates = CS48L10_RATES,
			.formats = CS48L10_FORMATS,
		},
		.ops = &cs48l10_dai_ops,
	},
	{
		.name = "cs48l10-dao1",
		.capture = {
			 .stream_name = "DAO1 Capture",
			 .channels_min = 1,
			 .channels_max = 8,
			 .rates = CS48L10_RATES,
			 .formats = CS48L10_FORMATS,
		 },
		.ops = &cs48l10_dai_ops,
	},
};

int cs48l10_probe(struct device *dev, const struct cs48l10_ops *ops)
{
	struct cs48l10 *cs48l10;
	int ret;

	cs48l10 = devm_kzalloc(dev, sizeof(*cs48l10), GFP_KERNEL);
	if (cs48l10 == NULL)
		return -ENOMEM;
	cs48l10->dev = dev;
	dev_set_drvdata(dev, cs48l10);
	cs48l10->ops = ops;

	mutex_init(&cs48l10->lock);
	init_waitqueue_head(&cs48l10->rx_data_wait);
	INIT_LIST_HEAD(&cs48l10->unsol_list);
	INIT_WORK(&cs48l10->unsol_work, unsol_dsp_mess);

	cs48l10->sol_spinlock = __SPIN_LOCK_UNLOCKED(cs48l10->sol_spinlock);

	cs48l10->mclk = devm_clk_get(dev, "mclk");
	if (IS_ERR(cs48l10->mclk)) {
		ret = PTR_ERR(cs48l10->mclk);
		dev_err(dev, "Failed to get master clock: error %d\n", ret);
		return ret;
	}
	ret = clk_prepare_enable(cs48l10->mclk);
	if (ret) {
		dev_err(dev, "Failed to enable master clock: error %d\n", ret);
		return ret;
	}
	cs48l10->mclk_rate = clk_get_rate(cs48l10->mclk);
	if (!cs48l10->mclk_rate) {
		dev_err(dev, "Failed to read master clock rate\n");
		return -EINVAL;
	}

	cs48l10->gpio_int = devm_gpiod_get(dev, "int");
	if (IS_ERR(cs48l10->gpio_int))
		return PTR_ERR(cs48l10->gpio_int);
	cs48l10->irq = gpiod_to_irq(cs48l10->gpio_int);
	if (cs48l10->irq < 0)
		return cs48l10->irq;
	ret = devm_request_irq(dev, cs48l10->irq, cs48l10_int_handler,
			       IRQF_TRIGGER_FALLING, dev_name(dev), cs48l10);
	if (ret < 0)
		return ret;

	cs48l10->gpio_busy = devm_gpiod_get(dev, "busy");
	if (IS_ERR(cs48l10->gpio_busy))
		return PTR_ERR(cs48l10->gpio_busy);

	cs48l10->gpio_reset = devm_gpiod_get(dev, "reset");
	if (IS_ERR(cs48l10->gpio_reset))
		return PTR_ERR(cs48l10->gpio_reset);
	gpiod_direction_output(cs48l10->gpio_reset, 1);

	cs48l10->ops->set_state(cs48l10, CS48L10_PREBOOT);

	ret = request_firmware(&cs48l10->osfw, "cs48l10.bin", dev);
	if (ret < 0) {
		dev_err(dev, "Failed to request firmware: %d\n", ret);
		return ret;
	}

	ret = cs48l10_fw_load(cs48l10);
	if (ret < 0) {
		dev_err(dev, "Failed to load firmware: %d\n", ret);
		goto release_fw;
	}
	dev_info(dev, "Firmware loaded successfully\n");

	ret = snd_soc_register_codec(dev, &soc_codec_cs48l10, cs48l10_dai,
				     ARRAY_SIZE(cs48l10_dai));
	if (ret < 0) {
		dev_err(dev, "Failed to register codec: %d\n", ret);
		goto release_fw;
	}

	return 0;

release_fw:
	release_firmware(cs48l10->osfw);
	return ret;
}
EXPORT_SYMBOL_GPL(cs48l10_probe);

void cs48l10_remove(struct device *dev)
{
	struct cs48l10 *cs48l10 = dev_get_drvdata(dev);

	snd_soc_unregister_codec(dev);
	release_firmware(cs48l10->osfw);
}
EXPORT_SYMBOL_GPL(cs48l10_remove);

MODULE_AUTHOR("Georgi Vlaev, Nucleus Systems, Ltd, <joe@nucleusys.com>");
MODULE_AUTHOR("Paul Handrigan, Cirrus Logic Inc., <phandrigan@cirrus.com>");
MODULE_DESCRIPTION("Cirrus Logic CS48L10 DSP driver");
MODULE_LICENSE("GPL v2");
