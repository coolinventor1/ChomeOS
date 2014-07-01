/*
 * Cypress APA trackpad with I2C interface
 *
 * Author: Dudley Du <dudl@cypress.com>
 * Further cleanup and restructuring by:
 *   Daniel Kurtz <djkurtz@chromium.org>
 *   Benson Leung <bleung@chromium.org>
 *
 * Copyright (C) 2011-2012 Cypress Semiconductor, Inc.
 * Copyright (C) 2011-2012 Google, Inc.
 *
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file COPYING in the main directory of this archive for
 * more details.
 */

#include <linux/debugfs.h>
#include <linux/delay.h>
#include <linux/i2c.h>
#include <linux/input.h>
#include <linux/input/mt.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/pm_runtime.h>
#include "cyapa.h"


#define CYAPA_ADAPTER_FUNC_NONE   0
#define CYAPA_ADAPTER_FUNC_I2C    1
#define CYAPA_ADAPTER_FUNC_SMBUS  2
#define CYAPA_ADAPTER_FUNC_BOTH   3

#define CYAPA_DEBUGFS_READ_FW	"read_fw"
#define CYAPA_DEBUGFS_RAW_DATA	"raw_data"
#define CYAPA_FW_NAME		"cyapa.bin"

const char unique_str[] = "CYTRA";

/* global root node of the cyapa debugfs directory. */
static struct dentry *cyapa_debugfs_root;


void cyapa_enable_irq(struct cyapa *cyapa)
{
	mutex_lock(&cyapa->irq_state_lock);
	if (!cyapa->irq_enabled)
		enable_irq(cyapa->irq);
	cyapa->irq_enabled = true;
	cyapa->prev_irq_enabled = true;
	mutex_unlock(&cyapa->irq_state_lock);
}

void cyapa_disable_irq(struct cyapa *cyapa)
{
	mutex_lock(&cyapa->irq_state_lock);
	if (cyapa->irq_enabled)
		disable_irq(cyapa->irq);
	cyapa->irq_enabled = false;
	cyapa->prev_irq_enabled = false;
	mutex_unlock(&cyapa->irq_state_lock);
}

void cyapa_enable_irq_save(struct cyapa *cyapa)
{
	mutex_lock(&cyapa->irq_state_lock);
	if (!cyapa->irq_enabled) {
		enable_irq(cyapa->irq);
		cyapa->irq_enabled = true;
	}
	mutex_unlock(&cyapa->irq_state_lock);
}

void cyapa_disable_irq_save(struct cyapa *cyapa)
{
	mutex_lock(&cyapa->irq_state_lock);
	if (cyapa->irq_enabled) {
		disable_irq(cyapa->irq);
		cyapa->irq_enabled = false;
	}
	mutex_unlock(&cyapa->irq_state_lock);
}

void cyapa_irq_restore(struct cyapa *cyapa)
{
	mutex_lock(&cyapa->irq_state_lock);
	if (cyapa->irq_enabled != cyapa->prev_irq_enabled) {
		if (cyapa->prev_irq_enabled) {
			enable_irq(cyapa->irq);
			cyapa->irq_enabled = true;
		} else {
			disable_irq(cyapa->irq);
			cyapa->irq_enabled = false;
		}
	}
	mutex_unlock(&cyapa->irq_state_lock);
}

bool cyapa_is_irq_enabled(struct cyapa *cyapa)
{
	bool enabled;

	mutex_lock(&cyapa->irq_state_lock);
	enabled = cyapa->irq_enabled;
	mutex_unlock(&cyapa->irq_state_lock);
	return enabled;
}

bool cyapa_state_sync_enter(struct cyapa *cyapa)
{
	mutex_lock(&cyapa->state_sync_lock);
	if (cyapa->in_syncing) {
		mutex_unlock(&cyapa->state_sync_lock);
		return false;
	}
	cyapa->in_syncing = true;
	mutex_unlock(&cyapa->state_sync_lock);
	return true;
}

void cyapa_state_sync_exit(struct cyapa *cyapa)
{
	mutex_lock(&cyapa->state_sync_lock);
	cyapa->in_syncing = false;
	mutex_unlock(&cyapa->state_sync_lock);
}

/* Returns the number of read bytes or a negative errno code. */
ssize_t cyapa_i2c_read(struct cyapa *cyapa, u8 reg, size_t len,
					u8 *values)
{
	int ret;
	struct i2c_client *client = cyapa->client;
	struct i2c_msg msgs[] = {
		{
			.addr = client->addr,
			.flags = 0,
			.len = 1,
			.buf = &reg,
		},
		{
			.addr = client->addr,
			.flags = I2C_M_RD,
			.len = len,
			.buf = values,
		},
	};

	ret = i2c_transfer(client->adapter, msgs, 2);

	return (ret == 2) ? len : ((ret < 0) ? ret : -EIO);
}

/**
 * cyapa_i2c_write - execute i2c block data write operation
 * @cyapa: Handle to this driver
 * @ret: Offset of the data to written in the register map
 * @len: the data length of bytes to written.
 * @values: Data to be written
 *
 * This executes returns a negative errno code else zero on success.
 */
ssize_t cyapa_i2c_write(struct cyapa *cyapa, u8 reg,
					 size_t len, const u8 *values)
{
	int ret;
	struct i2c_client *client = cyapa->client;
	char data[32], *buf;

	if (len > 31)
		buf = kzalloc(len + 1, GFP_KERNEL);
	else
		buf = &data[0];

	buf[0] = reg;
	memcpy(&buf[1], values, len);
	ret = i2c_master_send(client, buf, len + 1);

	if (buf != &data[0])
		kfree(buf);
	return (ret == (len + 1)) ? 0 : ((ret < 0) ? ret : -EIO);
}

void cyapa_default_irq_handler(struct cyapa *cyapa)
{
	bool cont;

	/* interrupt triggerred by command response in detecting. */
	cont = true;
	if (cyapa_gen3_ops.cyapa_irq_cmd_handler)
		cont = cyapa_gen3_ops.cyapa_irq_cmd_handler(cyapa);
	if (cont && cyapa_gen5_ops.cyapa_irq_cmd_handler)
		cont = cyapa_gen5_ops.cyapa_irq_cmd_handler(cyapa);
	if (!cont)
		return;

	/* do redetecting when device states is still unknown and
	 * interrupt envent is received from device. */
	async_schedule(cyapa_detect_async, cyapa);
}

const struct cyapa_dev_ops cyapa_default_ops = {
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,

	NULL,
	NULL,

	NULL,
	NULL,

	NULL,
	NULL,

	NULL,
	NULL,

	cyapa_default_irq_handler,
	NULL,
	NULL,

	NULL,
};


static u8 cyapa_check_adapter_functionality(struct i2c_client *client)
{
	u8 ret = CYAPA_ADAPTER_FUNC_NONE;

	if (i2c_check_functionality(client->adapter, I2C_FUNC_I2C))
		ret |= CYAPA_ADAPTER_FUNC_I2C;
	if (i2c_check_functionality(client->adapter, I2C_FUNC_SMBUS_BYTE_DATA |
				     I2C_FUNC_SMBUS_BLOCK_DATA |
				     I2C_FUNC_SMBUS_I2C_BLOCK))
		ret |= CYAPA_ADAPTER_FUNC_SMBUS;
	return ret;
}

static int cyapa_create_input_dev(struct cyapa *cyapa)
{
	struct device *dev = &cyapa->client->dev;
	int ret;
	struct input_dev *input;

	if (!cyapa->physical_size_x || !cyapa->physical_size_y)
		return -EINVAL;

	input = cyapa->input = input_allocate_device();
	if (!input) {
		dev_err(dev, "allocate memory for input device failed\n");
		return -ENOMEM;
	}

	input->name = CYAPA_NAME;
	input->phys = cyapa->phys;
	input->id.bustype = BUS_I2C;
	input->id.version = 1;
	input->id.product = 0;  /* means any product in eventcomm. */
	input->dev.parent = &cyapa->client->dev;

	input_set_drvdata(input, cyapa);

	__set_bit(EV_ABS, input->evbit);

	/* finger position */
	input_set_abs_params(input, ABS_MT_POSITION_X, 0, cyapa->max_abs_x, 0,
			     0);
	input_set_abs_params(input, ABS_MT_POSITION_Y, 0, cyapa->max_abs_y, 0,
			     0);
	input_set_abs_params(input, ABS_MT_PRESSURE, 0, cyapa->max_z, 0, 0);
	if (cyapa->gen > CYAPA_GEN3) {
		input_set_abs_params(input, ABS_MT_TOUCH_MAJOR, 0, 255, 0, 0);
		input_set_abs_params(input, ABS_MT_TOUCH_MINOR, 0, 255, 0, 0);
		/* orientation is the angle between the vertial axis and
		 * the major axis of the contact ellipse.
		 * The range is -127 to 127.
		 * the positive direction is clockwise form the vertical axis.
		 * If the ellipse of contact degenerates into a circle,
		 * orientation is reported as 0.
		 *
		 * Also, for Gen5 trackpad the accurate of this orientation
		 * value is value + (-30 ~ 30).
		 */
		input_set_abs_params(input, ABS_MT_ORIENTATION,
				-127, 127, 0, 0);
	}
	if (cyapa->gen >= CYAPA_GEN5) {
		input_set_abs_params(input, ABS_MT_WIDTH_MAJOR, 0, 255, 0, 0);
		input_set_abs_params(input, ABS_MT_WIDTH_MINOR, 0, 255, 0, 0);
	}

	input_abs_set_res(input, ABS_MT_POSITION_X,
			  cyapa->max_abs_x / cyapa->physical_size_x);
	input_abs_set_res(input, ABS_MT_POSITION_Y,
			  cyapa->max_abs_y / cyapa->physical_size_y);

	if (cyapa->btn_capability & CAPABILITY_LEFT_BTN_MASK)
		__set_bit(BTN_LEFT, input->keybit);
	if (cyapa->btn_capability & CAPABILITY_MIDDLE_BTN_MASK)
		__set_bit(BTN_MIDDLE, input->keybit);
	if (cyapa->btn_capability & CAPABILITY_RIGHT_BTN_MASK)
		__set_bit(BTN_RIGHT, input->keybit);

	if (cyapa->btn_capability == CAPABILITY_LEFT_BTN_MASK)
		__set_bit(INPUT_PROP_BUTTONPAD, input->propbit);

	/* handle pointer emulation and unused slots in core */
	ret = input_mt_init_slots(input, CYAPA_MAX_MT_SLOTS,
				  INPUT_MT_POINTER | INPUT_MT_DROP_UNUSED);
	if (ret) {
		dev_err(dev, "allocate memory for MT slots failed, %d\n", ret);
		goto err_free_device;
	}

	/* Register the device in input subsystem */
	ret = input_register_device(input);
	if (ret) {
		dev_err(dev, "input device register failed, %d\n", ret);
		goto err_free_device;
	}
	return 0;

err_free_device:
	input_free_device(input);
	cyapa->input = NULL;
	return ret;
}

/*
 * Check if device is operational.
 *
 * An operational device is responding, has exited bootloader, and has
 * firmware supported by this driver.
 *
 * Returns:
 *   -EBUSY  no device or in bootloader
 *   -EIO    failure while reading from device
 *   -EAGAIN device is still in bootloader
 *           if ->state = CYAPA_STATE_BL_IDLE, device has invalid firmware
 *   -EINVAL device is in operational mode, but not supported by this driver
 *   0       device is supported
 */
static int cyapa_check_is_operational(struct cyapa *cyapa)
{
	int ret;

	ret = cyapa_poll_state(cyapa, 4000);
	if (ret)
		return ret;

	switch (cyapa->gen) {
	case CYAPA_GEN5:
		cyapa->ops = &cyapa_gen5_ops;
		break;
	case CYAPA_GEN3:
		cyapa->ops = &cyapa_gen3_ops;
		break;
	default:
		cyapa->ops = &cyapa_default_ops;
		cyapa->gen = CYAPA_GEN_UNKNOWN;
		break;
	}

	if (cyapa->ops->cyapa_operational_check)
		ret = cyapa->ops->cyapa_operational_check(cyapa);
	else
		ret = -EBUSY;

	return ret;
}


static irqreturn_t cyapa_irq(int irq, void *dev_id)
{
	struct cyapa *cyapa = dev_id;
	struct device *dev = &cyapa->client->dev;
	struct input_dev *input = cyapa->input;
	bool cont;

	pm_runtime_get_sync(dev);
	pm_runtime_mark_last_busy(dev);

	if (device_may_wakeup(dev))
		pm_wakeup_event(dev, 0);

	/* interrupt event maybe cuased by host command to trackpad device. */
	cont = true;
	if (cyapa->ops->cyapa_irq_cmd_handler)
		cont = cyapa->ops->cyapa_irq_cmd_handler(cyapa);

	/* interrupt event maybe from trackpad device input reporting. */
	if (cont && cyapa->ops->cyapa_irq_handler) {
		if (!cyapa_state_sync_enter(cyapa)) {
			if (cyapa->ops->cyapa_sort_empty_output_data)
				cyapa->ops->cyapa_sort_empty_output_data(cyapa,
					NULL, NULL, NULL);
			goto out;
		}

		if (!input && cyapa->ops->cyapa_sort_empty_output_data) {
			cyapa->ops->cyapa_sort_empty_output_data(cyapa,
				NULL, NULL, NULL);
			goto out;
		}

		cyapa->ops->cyapa_irq_handler(cyapa);

		cyapa_state_sync_exit(cyapa);
	}

	pm_runtime_put_sync_autosuspend(dev);
out:
	return IRQ_HANDLED;
}

/*
 * Query device for its current operating state.
 *
 */
static int cyapa_get_state(struct cyapa *cyapa)
{
	int ret;
	u8 status[BL_STATUS_SIZE];
	u8 cmd[32];
	/* The i2c address of gen4 and gen5 trackpad device must be even. */
	bool even_addr = ((cyapa->client->addr & 0x0001) == 0);
	bool smbus = false;
	int retires = 2;

	cyapa->state = CYAPA_STATE_NO_DEVICE;

	/*
	 * Get trackpad status by reading 3 registers starting from 0.
	 * If the device is in the bootloader, this will be BL_HEAD.
	 * If the device is in operation mode, this will be the DATA regs.
	 *
	 */
	ret = cyapa_i2c_reg_read_block(cyapa, BL_HEAD_OFFSET, BL_STATUS_SIZE,
				       status);

	/*
	 * On smbus systems in OP mode, the i2c_reg_read will fail with
	 * -ETIMEDOUT.  In this case, try again using the smbus equivalent
	 * command.  This should return a BL_HEAD indicating CYAPA_STATE_OP.
	 */
	if (cyapa->smbus && (ret == -ETIMEDOUT || ret == -ENXIO)) {
		if (!even_addr)
			ret = cyapa_read_block(cyapa,
					CYAPA_CMD_BL_STATUS, status);
		smbus = true;
	}
	if (ret != BL_STATUS_SIZE)
		goto error;

	/*
	 * detect trackpad protocol based on characristic registers and bits.
	 */
	do {
		cyapa->status[REG_OP_STATUS] = status[REG_OP_STATUS];
		cyapa->status[REG_BL_STATUS] = status[REG_BL_STATUS];
		cyapa->status[REG_BL_ERROR] = status[REG_BL_ERROR];

		if (cyapa->gen == CYAPA_GEN_UNKNOWN ||
				cyapa->gen == CYAPA_GEN3) {
			ret = cyapa_gen3_ops.cyapa_state_parse(cyapa,
					status, BL_STATUS_SIZE);
			if (ret == 0)
				goto out_detected;
		}
		if ((cyapa->gen == CYAPA_GEN_UNKNOWN ||
				cyapa->gen == CYAPA_GEN5) &&
			!smbus && even_addr) {
			ret = cyapa_gen5_ops.cyapa_state_parse(cyapa,
					status, BL_STATUS_SIZE);
			if (ret == 0)
				goto out_detected;
		}

		/*
		 * cannot detect communication protocol based on current
		 * charateristic registers and bits.
		 * So write error command to do further detection.
		 * this method only valid on I2C bus.
		 * for smbus interface, it won't have overwrite issue.
		 */
		if (!smbus) {
			cmd[0] = 0x00;
			cmd[1] = 0x00;
			ret = cyapa_i2c_write(cyapa, 0x00, 2, cmd);
			if (ret)
				goto error;

			msleep(50);

			ret = cyapa_i2c_read(cyapa, BL_HEAD_OFFSET,
					BL_STATUS_SIZE,	status);
			if (ret != BL_STATUS_SIZE)
				goto error;
		}
	} while (--retires > 0 && !smbus);

	goto error;

out_detected:
	return 0;

error:
	return (ret < 0) ? ret : -EAGAIN;
}

/*
 * Poll device for its status in a loop, waiting up to timeout for a response.
 *
 * When the device switches state, it usually takes ~300 ms.
 * However, when running a new firmware image, the device must calibrate its
 * sensors, which can take as long as 2 seconds.
 *
 * Note: The timeout has granularity of the polling rate, which is 100 ms.
 *
 * Returns:
 *   0 when the device eventually responds with a valid non-busy state.
 *   -ETIMEDOUT if device never responds (too many -EAGAIN)
 *   < 0    other errors
 */
int cyapa_poll_state(struct cyapa *cyapa, unsigned int timeout)
{
	int ret;
	int tries = timeout / 100;

	ret = cyapa_get_state(cyapa);
	while ((ret || cyapa->state >= CYAPA_STATE_BL_BUSY) && tries--) {
		msleep(100);
		ret = cyapa_get_state(cyapa);
	}

	return (ret == -EAGAIN || ret == -ETIMEDOUT) ? -ETIMEDOUT : ret;
}

static void cyapa_detect(struct cyapa *cyapa)
{
	struct device *dev = &cyapa->client->dev;
	char *envp[2] = {"ERROR=1", NULL};
	int ret;

	ret = cyapa_check_is_operational(cyapa);
	if (ret == -ETIMEDOUT)
		dev_err(dev, "no device detected, %d\n", ret);
	else if (ret)
		dev_err(dev, "device detected, but not operational, %d\n", ret);

	if (ret) {
		kobject_uevent_env(&dev->kobj, KOBJ_CHANGE, envp);
		return;
	}

	if (!cyapa->input) {
		ret = cyapa_create_input_dev(cyapa);
		if (ret)
			dev_err(dev, "create input_dev instance failed, %d\n",
				ret);

		cyapa_enable_irq(cyapa);

		/*
		 * On some systems, a system crash / warm boot does not reset
		 * the device's current power mode to FULL_ACTIVE.
		 * If such an event happens during suspend, after the device
		 * has been put in a low power mode, the device will still be
		 * in low power mode on a subsequent boot, since there was
		 * never a matching resume().
		 * Handle this by always forcing full power here, when a
		 * device is first detected to be in operational mode.
		 */
		if (cyapa->ops->cyapa_set_power_mode) {
			ret = cyapa->ops->cyapa_set_power_mode(cyapa,
					PWR_MODE_FULL_ACTIVE, 0);
			if (ret)
				dev_warn(dev, "set active power failed, %d\n",
						ret);
		}
	}
}

static int cyapa_firmware(struct cyapa *cyapa, const char *fw_name)
{
	struct device *dev = &cyapa->client->dev;
	int ret;
	const struct firmware *fw;

	ret = request_firmware(&fw, fw_name, dev);
	if (ret) {
		dev_err(dev, "Could not load firmware from %s, %d\n",
			fw_name, ret);
		return ret;
	}

	if (cyapa->ops->cyapa_check_fw) {
		ret = cyapa->ops->cyapa_check_fw(cyapa, fw);
		if (ret) {
			dev_err(dev, "Invalid CYAPA firmware image: %s\n",
					fw_name);
			goto done;
		}
	} else {
		dev_err(dev, "Unknown status, operation forbidden, gen=%d\n",
			cyapa->gen);
		ret = -EPERM;
		goto done;
	}

	/*
	 * Resume the potentially suspended device because doing FW
	 * update on a device not in the FULL mode has a chance to
	 * fail.
	 */
	pm_runtime_get_sync(dev);

	if (cyapa->ops->cyapa_bl_enter) {
		ret = cyapa->ops->cyapa_bl_enter(cyapa);
		if (ret)
			goto err_detect;
	}

	if (cyapa->ops->cyapa_bl_activate) {
		ret = cyapa->ops->cyapa_bl_activate(cyapa);
		if (ret)
			goto err_detect;
	}

	if (cyapa->ops->cyapa_bl_initiate) {
		ret = cyapa->ops->cyapa_bl_initiate(cyapa, fw);
		if (ret)
			goto err_detect;
	}

	if (cyapa->ops->cyapa_update_fw) {
		ret = cyapa->ops->cyapa_update_fw(cyapa, fw);
		if (ret)
			goto err_detect;
	}

	if (cyapa->ops->cyapa_bl_verify_app_integrity) {
		ret = cyapa->ops->cyapa_bl_verify_app_integrity(cyapa);
		if (ret)
			goto err_detect;
	}

err_detect:
	pm_runtime_put_noidle(dev);

done:
	release_firmware(fw);
	return ret;
}

/*
 **************************************************************
 * debugfs interface
 **************************************************************
*/
static int cyapa_debugfs_open(struct inode *inode, struct file *file)
{
	struct cyapa *cyapa = inode->i_private;
	int ret;

	if (!cyapa)
		return -ENODEV;

	ret = mutex_lock_interruptible(&cyapa->debugfs_mutex);
	if (ret)
		return ret;

	if (!kobject_get(&cyapa->client->dev.kobj)) {
		ret = -ENODEV;
		goto out;
	}

	file->private_data = cyapa;

	if (cyapa->read_fw_image) {
		ret = 0;
		goto out;
	}

	if (!cyapa_state_sync_enter(cyapa))
		return -EBUSY;
	/*
	 * If firmware hasn't been read yet, read it all in one pass.
	 * Subsequent opens will reuse the data in this same buffer.
	 */
	if (cyapa->ops->cyapa_read_fw)
		ret = cyapa->ops->cyapa_read_fw(cyapa);
	else
		ret = -EPERM;
	cyapa_state_sync_exit(cyapa);

	/* redetect trackpad device states. */
	cyapa_detect_async(cyapa, 0);

out:
	mutex_unlock(&cyapa->debugfs_mutex);
	return ret;
}

static int cyapa_debugfs_release(struct inode *inode, struct file *file)
{
	struct cyapa *cyapa = file->private_data;
	int ret;

	if (!cyapa)
		return 0;

	ret = mutex_lock_interruptible(&cyapa->debugfs_mutex);
	if (ret)
		return ret;
	file->private_data = NULL;
	kobject_put(&cyapa->client->dev.kobj);
	mutex_unlock(&cyapa->debugfs_mutex);

	return 0;
}

/* Return some bytes from the buffered firmware image, starting from *ppos */
static ssize_t cyapa_debugfs_read_fw(struct file *file, char __user *buffer,
				     size_t count, loff_t *ppos)
{
	struct cyapa *cyapa = file->private_data;

	if (!cyapa->read_fw_image)
		return -EINVAL;

	if (*ppos >= cyapa->read_fw_image_size)
		return 0;

	if (count + *ppos > cyapa->read_fw_image_size)
		count = cyapa->read_fw_image_size - *ppos;

	if (copy_to_user(buffer, &cyapa->read_fw_image[*ppos], count))
		return -EFAULT;

	*ppos += count;
	return count;
}

static const struct file_operations cyapa_read_fw_fops = {
	.open = cyapa_debugfs_open,
	.release = cyapa_debugfs_release,
	.read = cyapa_debugfs_read_fw
};

static int cyapa_debugfs_raw_data_open(struct inode *inode, struct file *file)
{
	struct cyapa *cyapa = inode->i_private;
	int ret;

	if (!cyapa)
		return -ENODEV;

	ret = mutex_lock_interruptible(&cyapa->debugfs_mutex);
	if (ret)
		return ret;

	if (!kobject_get(&cyapa->client->dev.kobj)) {
		ret = -ENODEV;
		goto out;
	}

	file->private_data = cyapa;

	if (!cyapa_state_sync_enter(cyapa)) {
		ret = -EBUSY;
		goto out;
	}
	if (cyapa->ops->cyapa_read_raw_data)
		ret = cyapa->ops->cyapa_read_raw_data(cyapa);
	else
		ret = -EPERM;
	cyapa_state_sync_exit(cyapa);
out:
	mutex_unlock(&cyapa->debugfs_mutex);
	return ret;
}

static int cyapa_debugfs_raw_data_release(struct inode *inode,
				struct file *file)
{
	struct cyapa *cyapa = file->private_data;
	int ret;

	if (!cyapa)
		return 0;

	ret = mutex_lock_interruptible(&cyapa->debugfs_mutex);
	if (ret)
		return ret;
	file->private_data = NULL;
	kobject_put(&cyapa->client->dev.kobj);
	mutex_unlock(&cyapa->debugfs_mutex);

	return 0;
}

/* Always return the sensors' latest raw data from trackpad device. */
static ssize_t cyapa_debugfs_read_raw_data(struct file *file,
				     char __user *buffer,
				     size_t count, loff_t *ppos)
{
	struct cyapa *cyapa = file->private_data;

	if (!cyapa->tp_raw_data)
		return -EINVAL;

	if (*ppos >= cyapa->tp_raw_data_size)
		return 0;

	if (count + *ppos > cyapa->tp_raw_data_size)
		count = cyapa->tp_raw_data_size - *ppos;

	if (copy_to_user(buffer, &cyapa->tp_raw_data[*ppos], count))
		return -EFAULT;

	*ppos += count;
	return count;
}

static const struct file_operations cyapa_read_raw_data_fops = {
	.open = cyapa_debugfs_raw_data_open,
	.release = cyapa_debugfs_raw_data_release,
	.read = cyapa_debugfs_read_raw_data
};

static int cyapa_debugfs_init(struct cyapa *cyapa)
{
	struct device *dev = &cyapa->client->dev;

	if (!cyapa_debugfs_root)
		return -ENODEV;

	cyapa->dentry_dev = debugfs_create_dir(kobject_name(&dev->kobj),
					       cyapa_debugfs_root);

	if (!cyapa->dentry_dev)
		return -ENODEV;

	mutex_init(&cyapa->debugfs_mutex);

	debugfs_create_file(CYAPA_DEBUGFS_READ_FW, S_IRUSR, cyapa->dentry_dev,
			    cyapa, &cyapa_read_fw_fops);

	debugfs_create_file(CYAPA_DEBUGFS_RAW_DATA, S_IRUSR, cyapa->dentry_dev,
			    cyapa, &cyapa_read_raw_data_fops);
	return 0;
}

/*
 * Sysfs Interface.
 */

/*
 * cyapa_sleep_time_to_pwr_cmd and cyapa_pwr_cmd_to_sleep_time
 *
 * These are helper functions that convert to and from integer idle
 * times and register settings to write to the PowerMode register.
 * The trackpad supports between 20ms to 1000ms scan intervals.
 * The time will be increased in increments of 10ms from 20ms to 100ms.
 * From 100ms to 1000ms, time will be increased in increments of 20ms.
 *
 * When Idle_Time < 100, the format to convert Idle_Time to Idle_Command is:
 *   Idle_Command = Idle Time / 10;
 * When Idle_Time >= 100, the format to convert Idle_Time to Idle_Command is:
 *   Idle_Command = Idle Time / 20 + 5;
 */
u8 cyapa_sleep_time_to_pwr_cmd(u16 sleep_time)
{
	if (sleep_time < 20)
		sleep_time = 20;     /* minimal sleep time. */
	else if (sleep_time > 1000)
		sleep_time = 1000;   /* maximal sleep time. */

	if (sleep_time < 100)
		return ((sleep_time / 10) << 2) & PWR_MODE_MASK;
	else
		return ((sleep_time / 20 + 5) << 2) & PWR_MODE_MASK;
}

u16 cyapa_pwr_cmd_to_sleep_time(u8 pwr_mode)
{
	u8 encoded_time = pwr_mode >> 2;

	return (encoded_time < 10) ? encoded_time * 10
				   : (encoded_time - 5) * 20;
}

#ifdef CONFIG_PM_SLEEP
static ssize_t cyapa_show_suspend_scanrate(struct device *dev,
					   struct device_attribute *attr,
					   char *buf)
{
	struct cyapa *cyapa = dev_get_drvdata(dev);
	u8 pwr_cmd = cyapa->suspend_power_mode;
	u16 sleep_time;
	int len;

	if (pwr_cmd == PWR_MODE_BTN_ONLY)
		len = scnprintf(buf, PAGE_SIZE, "%s\n", BTN_ONLY_MODE_NAME);
	else if (pwr_cmd == PWR_MODE_OFF)
		len = scnprintf(buf, PAGE_SIZE, "%s\n", OFF_MODE_NAME);
	else {
		if (cyapa->gen == CYAPA_GEN3)
			sleep_time = cyapa_pwr_cmd_to_sleep_time(pwr_cmd);
		else
			sleep_time = cyapa->suspend_sleep_time;
		len = scnprintf(buf, PAGE_SIZE, "%u\n", sleep_time);
	}

	return len;
}

static int cyapa_sleep_time_check(u16 sleep_time)
{
	if (sleep_time > 1000)
		sleep_time = 1000;
	return sleep_time;
}

static ssize_t cyapa_update_suspend_scanrate(struct device *dev,
					     struct device_attribute *attr,
					     const char *buf, size_t count)
{
	struct cyapa *cyapa = dev_get_drvdata(dev);
	u16 sleep_time;

	if (buf == NULL || count == 0)
		goto invalidparam;

	if (sysfs_streq(buf, BTN_ONLY_MODE_NAME))
		cyapa->suspend_power_mode = PWR_MODE_BTN_ONLY;
	else if (sysfs_streq(buf, OFF_MODE_NAME))
		cyapa->suspend_power_mode = PWR_MODE_OFF;
	else if (!kstrtou16(buf, 10, &sleep_time)) {
		cyapa->suspend_sleep_time = cyapa_sleep_time_check(sleep_time);
		cyapa->suspend_power_mode =
			cyapa_sleep_time_to_pwr_cmd(cyapa->suspend_sleep_time);
	} else
		goto invalidparam;

	return count;

invalidparam:
	dev_err(dev, "invalid suspend scanrate ms parameters\n");
	return -EINVAL;
}

static DEVICE_ATTR(suspend_scanrate_ms, S_IRUGO|S_IWUSR,
		   cyapa_show_suspend_scanrate,
		   cyapa_update_suspend_scanrate);

static struct attribute *cyapa_power_wakeup_entries[] = {
	&dev_attr_suspend_scanrate_ms.attr,
	NULL,
};

static const struct attribute_group cyapa_power_wakeup_group = {
	.name = power_group_name,
	.attrs = cyapa_power_wakeup_entries,
};
#endif /* CONFIG_PM_SLEEP */

#ifdef CONFIG_PM_RUNTIME
static ssize_t cyapa_show_rt_suspend_scanrate(struct device *dev,
					      struct device_attribute *attr,
					      char *buf)
{
	struct cyapa *cyapa = dev_get_drvdata(dev);
	u8 pwr_cmd = cyapa->runtime_suspend_power_mode;

	if (cyapa->gen == CYAPA_GEN3)
		return scnprintf(buf, PAGE_SIZE, "%u\n",
			cyapa_pwr_cmd_to_sleep_time(pwr_cmd));
	else
		return scnprintf(buf, PAGE_SIZE, "%u\n",
			cyapa->runtime_suspend_sleep_time);
}

static ssize_t cyapa_update_rt_suspend_scanrate(struct device *dev,
						struct device_attribute *attr,
						const char *buf, size_t count)
{
	struct cyapa *cyapa = dev_get_drvdata(dev);
	u16 time;

	if (buf == NULL || count == 0 || kstrtou16(buf, 10, &time)) {
		dev_err(dev, "invalid runtime suspend scanrate ms parameter\n");
		return -EINVAL;
	}

	/*
	 * When the suspend scanrate is changed, pm_runtime_get to resume
	 * a potentially suspended device, update to the new pwr_cmd
	 * and then pm_runtime_put to suspend into the new power mode.
	 */
	pm_runtime_get_sync(dev);
	cyapa->runtime_suspend_sleep_time = cyapa_sleep_time_check(time);
	cyapa->runtime_suspend_power_mode =
		cyapa_sleep_time_to_pwr_cmd(cyapa->runtime_suspend_sleep_time);
	pm_runtime_put_sync_autosuspend(dev);
	return count;
}

static DEVICE_ATTR(runtime_suspend_scanrate_ms, S_IRUGO|S_IWUSR,
		   cyapa_show_rt_suspend_scanrate,
		   cyapa_update_rt_suspend_scanrate);

static struct attribute *cyapa_power_runtime_entries[] = {
	&dev_attr_runtime_suspend_scanrate_ms.attr,
	NULL,
};

static const struct attribute_group cyapa_power_runtime_group = {
	.name = power_group_name,
	.attrs = cyapa_power_runtime_entries,
};

static void cyapa_start_runtime(struct cyapa *cyapa)
{
	struct device *dev = &cyapa->client->dev;

	cyapa->runtime_suspend_power_mode = PWR_MODE_IDLE;
	cyapa->runtime_suspend_sleep_time =
		cyapa_pwr_cmd_to_sleep_time(cyapa->runtime_suspend_power_mode);
	if (sysfs_merge_group(&dev->kobj, &cyapa_power_runtime_group))
		dev_warn(dev, "error creating wakeup runtime entries.\n");
	pm_runtime_set_active(dev);
	pm_runtime_use_autosuspend(dev);
	pm_runtime_set_autosuspend_delay(dev, AUTOSUSPEND_DELAY);
	pm_runtime_enable(dev);
}
#else
static void cyapa_start_runtime(struct cyapa *cyapa) {}
#endif /* CONFIG_PM_RUNTIME */

static ssize_t cyapa_show_fm_ver(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
	int ret;
	struct cyapa *cyapa = dev_get_drvdata(dev);

	if (!cyapa_state_sync_enter(cyapa))
		return -EBUSY;

	ret = scnprintf(buf, PAGE_SIZE, "%d.%d\n", cyapa->fw_maj_ver,
			 cyapa->fw_min_ver);
	cyapa_state_sync_exit(cyapa);
	return ret;
}

static ssize_t cyapa_show_product_id(struct device *dev,
				     struct device_attribute *attr, char *buf)
{
	int ret;
	struct cyapa *cyapa = dev_get_drvdata(dev);

	if (!cyapa_state_sync_enter(cyapa))
		return -EBUSY;

	ret = scnprintf(buf, PAGE_SIZE, "%s\n", cyapa->product_id);
	cyapa_state_sync_exit(cyapa);
	return ret;
}

static ssize_t cyapa_update_fw_store(struct device *dev,
				     struct device_attribute *attr,
				     const char *buf, size_t count)
{
	struct cyapa *cyapa = dev_get_drvdata(dev);
	const char *fw_name;
	int ret;

	/* Do not allow paths that step out of /lib/firmware  */
	if (strstr(buf, "../") != NULL)
		return -EINVAL;

	fw_name = !strncmp(buf, "1", count) ||
		  !strncmp(buf, "1\n", count) ? CYAPA_FW_NAME : buf;

	if (!cyapa_state_sync_enter(cyapa))
		return -EBUSY;

	ret = cyapa_firmware(cyapa, fw_name);
	if (ret)
		dev_err(dev, "firmware update failed, %d\n", ret);
	else
		dev_dbg(dev, "firmware update succeeded\n");

	cyapa_state_sync_exit(cyapa);

	/* redetect trackpad device states. */
	cyapa_detect_async(cyapa, 0);

	return ret ? ret : count;
}

static ssize_t cyapa_calibrate_store(struct device *dev,
				     struct device_attribute *attr,
				     const char *buf, size_t count)
{
	struct cyapa *cyapa = dev_get_drvdata(dev);
	int ret;

	if (!cyapa_state_sync_enter(cyapa))
		return -EBUSY;

	if (!cyapa->ops->cyapa_calibrate_store) {
		cyapa_state_sync_exit(cyapa);
		dev_err(dev, "Calibrate operation not permitted.\n");
		return -EPERM;
	}
	ret = cyapa->ops->cyapa_calibrate_store(dev, attr, buf, count);

	cyapa_state_sync_exit(cyapa);
	return ret < 0 ? ret : count;
}

static ssize_t cyapa_show_baseline(struct device *dev,
				   struct device_attribute *attr, char *buf)
{
	struct cyapa *cyapa = dev_get_drvdata(dev);
	ssize_t ret;

	if (!cyapa_state_sync_enter(cyapa))
		return -EBUSY;

	if (!cyapa->ops->cyapa_show_baseline) {
		cyapa_state_sync_exit(cyapa);
		dev_err(dev, "Calibrate operation not permitted.\n");
		return -EPERM;
	}
	ret = cyapa->ops->cyapa_show_baseline(dev, attr, buf);

	cyapa_state_sync_exit(cyapa);
	return ret;
}

static DEVICE_ATTR(firmware_version, S_IRUGO, cyapa_show_fm_ver, NULL);
static DEVICE_ATTR(product_id, S_IRUGO, cyapa_show_product_id, NULL);
static DEVICE_ATTR(update_fw, S_IWUSR, NULL, cyapa_update_fw_store);
static DEVICE_ATTR(baseline, S_IRUGO, cyapa_show_baseline, NULL);
static DEVICE_ATTR(calibrate, S_IWUSR, NULL, cyapa_calibrate_store);

static struct attribute *cyapa_sysfs_entries[] = {
	&dev_attr_firmware_version.attr,
	&dev_attr_product_id.attr,
	&dev_attr_update_fw.attr,
	&dev_attr_baseline.attr,
	&dev_attr_calibrate.attr,
	NULL,
};

static const struct attribute_group cyapa_sysfs_group = {
	.attrs = cyapa_sysfs_entries,
};


/*
 * We rely on EV_SW and SW_LID bits to identify a LID device, and hook
 * up our filter to listen for SW_LID events to enable/disable touchpad when
 * LID is open/closed.
 */
static const struct input_device_id lid_device_ids[] = {
	{
		.flags = INPUT_DEVICE_ID_MATCH_EVBIT |
			 INPUT_DEVICE_ID_MATCH_SWBIT,
		.evbit = { BIT_MASK(EV_SW) },
		.swbit = { BIT_MASK(SW_LID) },
	},
	{ },
};

static int lid_device_connect(struct input_handler *handler,
			      struct input_dev *dev,
			      const struct input_device_id *id)
{
	struct input_handle *lid_handle;
	int error;

	pr_info("cyapa: LID device: '%s' connected\n", dev->name);
	lid_handle = kzalloc(sizeof(struct input_handle), GFP_KERNEL);
	if (!lid_handle)
		return -ENOMEM;

	lid_handle->dev = dev;
	lid_handle->handler = handler;
	lid_handle->name = "lid_event_handler";
	lid_handle->private = handler->private;

	error = input_register_handle(lid_handle);
	if (error) {
		pr_err("Failed to register lid_event_handler, error %d\n",
		       error);
		goto err_free;
	}

	error = input_open_device(lid_handle);
	if (error) {
		pr_err("Failed to open input device, error %d\n", error);
		goto err_unregister;
	}

	return 0;
err_unregister:
	input_unregister_handle(lid_handle);
err_free:
	kfree(lid_handle);
	return error;
}

static void lid_device_disconnect(struct input_handle *handle)
{
	input_close_device(handle);
	input_unregister_handle(handle);
	kfree(handle);
}

static bool lid_event_filter(struct input_handle *handle,
			     unsigned int type, unsigned int code, int value)
{
	struct cyapa *cyapa = handle->private;
	struct device *dev = &cyapa->client->dev;

	if (type == EV_SW && code == SW_LID) {
		pr_info("cyapa %s: %s touch device\n",
			dev_name(&cyapa->client->dev),
			(value ? "disable" : "enable"));
		if (cyapa->suspended) {
			/*
			 * If the lid event filter is called while suspended,
			 * there is no guarantee that the underlying i2cs are
			 * resumed at this point, so it is not safe to issue
			 * the command to change power modes.
			 * Instead, rely on cyapa_resume to set us back to
			 * PWR_MODE_FULL_ACTIVE.
			 */
			pr_info("cyapa %s: skipping lid pm change in suspend\n",
				dev_name(&cyapa->client->dev));
			return false;
		}
		if (value == 0) {
			if (cyapa->ops->cyapa_set_power_mode)
				cyapa->ops->cyapa_set_power_mode(cyapa,
						PWR_MODE_FULL_ACTIVE, 0);
			pm_runtime_set_active(dev);
			pm_runtime_enable(dev);
		} else {
			pm_runtime_disable(dev);
			if (cyapa->ops->cyapa_set_power_mode)
				cyapa->ops->cyapa_set_power_mode(cyapa,
						PWR_MODE_OFF, 0);
		}
	}

	return false;
}

static void lid_event_register_handler(struct cyapa *cyapa)
{
	int error;
	struct input_handler *lid_handler = &cyapa->lid_handler;

	if (cyapa->lid_handler_registered) {
		pr_err("lid handler is registered already\n");
		return;
	}

	lid_handler->filter	= lid_event_filter;
	lid_handler->connect	= lid_device_connect;
	lid_handler->disconnect	= lid_device_disconnect;
	lid_handler->name	= "cyapa_lid_event_handler";
	lid_handler->id_table	= lid_device_ids;
	lid_handler->private	= cyapa;

	error = input_register_handler(lid_handler);
	if (error) {
		pr_err("Failed to register lid handler(%d)\n", error);
		return;
	}
	cyapa->lid_handler_registered = true;
}

static void lid_event_unregister_handler(struct cyapa *cyapa)
{
	if (cyapa->lid_handler_registered) {
		input_unregister_handler(&cyapa->lid_handler);
		cyapa->lid_handler_registered = false;
	}
}

void cyapa_detect_async(void *data, async_cookie_t cookie)
{
	struct cyapa *cyapa = (struct cyapa *)data;

	if (!cyapa_state_sync_enter(cyapa))
		return;

	/* keep synchnized with sys interface process threads. */
	cyapa_detect(cyapa);

	cyapa_state_sync_exit(cyapa);
}

static void cyapa_detect_and_start(void *data, async_cookie_t cookie)
{
	struct cyapa *cyapa = data;

	cyapa_detect_async(data, cookie);

	cyapa_start_runtime(cyapa);
	lid_event_register_handler(cyapa);
}

static int cyapa_probe(struct i2c_client *client,
		       const struct i2c_device_id *dev_id)
{
	int ret;
	u8 adapter_func;
	struct cyapa *cyapa;
	struct device *dev = &client->dev;
	union i2c_smbus_data dummy;
	int private_size;
	void *private_mem;

	adapter_func = cyapa_check_adapter_functionality(client);
	if (adapter_func == CYAPA_ADAPTER_FUNC_NONE) {
		dev_err(dev, "not a supported I2C/SMBus adapter\n");
		return -EIO;
	}

	/* Make sure there is something at this address */
	if (dev->of_node && i2c_smbus_xfer(client->adapter, client->addr, 0,
			I2C_SMBUS_READ, 0, I2C_SMBUS_BYTE, &dummy) < 0)
		return -ENODEV;

	private_size = 0;
	if (cyapa_gen3_ops.cyapa_get_private_size)
		private_size += cyapa_gen3_ops.cyapa_get_private_size();
	if (cyapa_gen5_ops.cyapa_get_private_size)
		private_size += cyapa_gen5_ops.cyapa_get_private_size();
	cyapa = kzalloc(sizeof(struct cyapa) + private_size, GFP_KERNEL);
	if (!cyapa) {
		dev_err(dev, "allocate memory for cyapa failed\n");
		return -ENOMEM;
	}

	cyapa->client = client;
	i2c_set_clientdata(client, cyapa);
	sprintf(cyapa->phys, "i2c-%d-%04x/input0", client->adapter->nr,
		client->addr);

	private_mem = (void *)cyapa + sizeof(struct cyapa);
	ret = 0;
	if (cyapa_gen3_ops.cyapa_private_init)
		ret = cyapa_gen3_ops.cyapa_private_init(cyapa, private_mem);
	if (!ret && cyapa_gen5_ops.cyapa_private_init) {
		if (cyapa_gen3_ops.cyapa_get_private_size)
			private_mem += cyapa_gen3_ops.cyapa_get_private_size();
		ret = cyapa_gen5_ops.cyapa_private_init(cyapa, private_mem);
	}
	if (ret)
		goto err_unregister_device;

	cyapa->ops = &cyapa_default_ops;
	cyapa->in_syncing = false;
	mutex_init(&cyapa->state_sync_lock);
	cyapa->gen = CYAPA_GEN_UNKNOWN;
	mutex_init(&cyapa->state_sync_lock);
	mutex_init(&cyapa->irq_state_lock);

	/* i2c isn't supported, use smbus */
	if (adapter_func == CYAPA_ADAPTER_FUNC_SMBUS)
		cyapa->smbus = true;
	cyapa->state = CYAPA_STATE_NO_DEVICE;
	/* set to hard code default, they will be updated with trackpad set
	 * default values after probe and initialized. */
	cyapa->suspend_power_mode = PWR_MODE_SLEEP;
	cyapa->suspend_sleep_time =
		cyapa_pwr_cmd_to_sleep_time(cyapa->suspend_power_mode);

	cyapa->irq = client->irq;
	cyapa->irq_enabled = true;
	ret = request_threaded_irq(cyapa->irq,
				   NULL,
				   cyapa_irq,
				   IRQF_TRIGGER_FALLING | IRQF_ONESHOT,
				   "cyapa",
				   cyapa);
	if (ret) {
		dev_err(dev, "IRQ request failed: %d\n, ", ret);
		goto err_unregister_device;
	}
	cyapa_disable_irq(cyapa);

	if (sysfs_create_group(&client->dev.kobj, &cyapa_sysfs_group))
		dev_warn(dev, "error creating sysfs entries.\n");

	/* Create a global debugfs root for all cyapa devices */
	cyapa_debugfs_root = debugfs_create_dir("cyapa", NULL);
	if (cyapa_debugfs_root == ERR_PTR(-ENODEV))
		cyapa_debugfs_root = NULL;
	if (cyapa_debugfs_init(cyapa))
		dev_warn(dev, "error creating debugfs entries.\n");

#ifdef CONFIG_PM_SLEEP
	if (device_can_wakeup(dev) &&
	    sysfs_merge_group(&client->dev.kobj, &cyapa_power_wakeup_group))
		dev_warn(dev, "error creating wakeup power entries.\n");
#endif /* CONFIG_PM_SLEEP */

	async_schedule(cyapa_detect_and_start, cyapa);
	return 0;

err_unregister_device:
	input_unregister_device(cyapa->input);
	i2c_set_clientdata(client, NULL);
	kfree(cyapa);

	return ret;
}

static int cyapa_remove(struct i2c_client *client)
{
	struct cyapa *cyapa = i2c_get_clientdata(client);

	pm_runtime_disable(&client->dev);
	sysfs_remove_group(&client->dev.kobj, &cyapa_sysfs_group);

#ifdef CONFIG_PM_SLEEP
	sysfs_unmerge_group(&client->dev.kobj, &cyapa_power_wakeup_group);
#endif

#ifdef CONFIG_PM_RUNTIME
	sysfs_unmerge_group(&client->dev.kobj, &cyapa_power_runtime_group);
#endif

	kfree(cyapa->read_fw_image);
	cyapa->read_fw_image = NULL;
	cyapa->read_fw_image_size = 0;
	kfree(cyapa->tp_raw_data);
	cyapa->tp_raw_data = NULL;
	cyapa->tp_raw_data_size = 0;
	free_irq(cyapa->irq, cyapa);

	debugfs_remove_recursive(cyapa->dentry_dev);
	debugfs_remove_recursive(cyapa_debugfs_root);
	mutex_destroy(&cyapa->debugfs_mutex);

	input_unregister_device(cyapa->input);
	lid_event_unregister_handler(cyapa);
	if (cyapa->ops->cyapa_set_power_mode)
		cyapa->ops->cyapa_set_power_mode(cyapa, PWR_MODE_OFF, 0);
	i2c_set_clientdata(client, NULL);
	kfree(cyapa);

	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int cyapa_suspend(struct device *dev)
{
	int ret;
	u8 power_mode;
	struct cyapa *cyapa = dev_get_drvdata(dev);

	cyapa_disable_irq(cyapa);
	cyapa->suspended = true;

	/*
	 * Set trackpad device to idle mode if wakeup is allowed,
	 * otherwise turn off.
	 */
	power_mode = device_may_wakeup(dev) ? cyapa->suspend_power_mode
					    : PWR_MODE_OFF;
	if (cyapa->ops->cyapa_set_power_mode) {
		ret = cyapa->ops->cyapa_set_power_mode(cyapa, power_mode,
				cyapa->suspend_sleep_time);
		if (ret < 0)
			dev_err(dev, "suspend set power mode failed, %d\n",
					ret);
	}

	if (device_may_wakeup(dev))
		cyapa->irq_wake = (enable_irq_wake(cyapa->irq) == 0);
	return 0;
}

static int cyapa_resume(struct device *dev)
{
	int ret;
	struct cyapa *cyapa = dev_get_drvdata(dev);

	if (device_may_wakeup(dev) && cyapa->irq_wake)
		disable_irq_wake(cyapa->irq);
	cyapa_enable_irq(cyapa);

	if (cyapa->ops->cyapa_set_power_mode) {
		ret = cyapa->ops->cyapa_set_power_mode(cyapa,
			PWR_MODE_FULL_ACTIVE, 0);
		if (ret)
			dev_warn(dev, "resume active power failed, %d\n", ret);
	}

	async_schedule(cyapa_detect_async, cyapa);

	/* runtime set active to reflect active state. */
	pm_runtime_disable(dev);
	pm_runtime_set_active(dev);
	pm_runtime_enable(dev);
	cyapa->suspended = false;
	return 0;
}
#endif /* CONFIG_PM_SLEEP */

#ifdef CONFIG_PM_RUNTIME
static int cyapa_runtime_suspend(struct device *dev)
{
	int ret;
	struct cyapa *cyapa = dev_get_drvdata(dev);

	if (cyapa->ops->cyapa_set_power_mode) {
		/* set trackpad device to idle mode */
		ret = cyapa->ops->cyapa_set_power_mode(cyapa,
				cyapa->runtime_suspend_power_mode,
				cyapa->runtime_suspend_sleep_time);
		if (ret)
			dev_err(dev, "runtime suspend failed, %d\n", ret);
		return ret;
	}

	return 0;
}

static int cyapa_runtime_resume(struct device *dev)
{
	int ret;
	struct cyapa *cyapa = dev_get_drvdata(dev);

	if (cyapa->ops->cyapa_set_power_mode) {
		/* resume to full active mode */
		ret = cyapa->ops->cyapa_set_power_mode(cyapa,
				PWR_MODE_FULL_ACTIVE, 0);
		if (ret)
			dev_err(dev, "runtime resume failed, %d\n", ret);
		return ret;
	}

	return 0;
}
#endif /* CONFIG_PM_RUNTIME */

static const struct dev_pm_ops cyapa_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(cyapa_suspend, cyapa_resume)
	SET_RUNTIME_PM_OPS(cyapa_runtime_suspend, cyapa_runtime_resume, NULL)
};

static const struct i2c_device_id cyapa_id_table[] = {
	{ "cyapa", 0 },
	{ },
};
MODULE_DEVICE_TABLE(i2c, cyapa_id_table);

static struct i2c_driver cyapa_driver = {
	.driver = {
		.name = "cyapa",
		.owner = THIS_MODULE,
		.pm = &cyapa_pm_ops,
	},

	.probe = cyapa_probe,
	.remove = cyapa_remove,
	.id_table = cyapa_id_table,
};

module_i2c_driver(cyapa_driver);

MODULE_DESCRIPTION("Cypress APA I2C Trackpad Driver");
MODULE_AUTHOR("Dudley Du <dudl@cypress.com>");
MODULE_LICENSE("GPL");
