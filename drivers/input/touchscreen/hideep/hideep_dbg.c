/*******************************************************************************
 * Copyright (C) 2014 HiDeep, Inc.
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
 *******************************************************************************/

#include "hideep.h"
#include "hideep_isp.h"
#include "hideep_dbg.h"

static struct hideep_debug_dev_t *hdd;


static int hideep_i2c_recv(unsigned int len)
{
    int ret = 0;
	int i;

	mutex_lock(&hdd->ts->i2c_mutex);
    ret = i2c_master_recv(hdd->ts->client, hdd->vr_buff, len);
	mutex_unlock(&hdd->ts->i2c_mutex);

    if (ret < 0)
        goto i2c_err;

    ts_log_info("(%d)", len);
	for (i = 0; i < len; i++) {
		printk("[%s][%d]0x%02X\n", __FUNCTION__, __LINE__, hdd->vr_buff[i]);
	}
    return ret;

i2c_err:
    ts_log_err("i2c_err");
    return ret;
}

static int hideep_i2c_send(unsigned int len)
{
    int ret = 0;       
	int i;
	unsigned char *buff = hdd->vr_buff;
	
    ts_log_info("(%d)", len);
	for (i = 0; i < len; i++) {
		printk("[%s][%d]0x%02X\n", __FUNCTION__, __LINE__, hdd->vr_buff[i]);
	}
	mutex_lock(&hdd->ts->i2c_mutex);
    ret = i2c_master_send(hdd->ts->client, buff, len);
	mutex_unlock(&hdd->ts->i2c_mutex);
    if (ret < 0)
        goto i2c_err;
    return ret;

i2c_err:
    ts_log_err("i2c_err");
    return ret;
}

static int hideep_get_vreg(unsigned int addr, unsigned int len)
{
	int ret = 0;
	int i;
	
	ret = hdd->ts->hideep_api->i2c_read(hdd->ts, addr, len, hdd->vr_buff);
	if (ret < 0)
		goto i2c_err;

	ts_log_ic_dbg("(0x%02x:%d)", addr, len);
	for (i = 0; i < len; i++) {
		printk("[%s][%d]0x%02X\n", __FUNCTION__, __LINE__, hdd->vr_buff[i]);
	}
	return ret;

i2c_err:
	ts_log_err("i2c_err");
	return ret;
}

static int hideep_set_vreg(unsigned int addr, unsigned int len)
{
	int ret = 0;	
	int wr_remain = len;
	int vr_addr = addr;
	int wr_len = len;
	int i;
	unsigned char *buff = hdd->vr_buff;

	ts_log_ic_dbg("(0x%02x:%d)", addr, len);
	for (i = 0; i < len; i++) {
		printk("[%s][%d]0x%02X\n", __FUNCTION__, __LINE__, hdd->vr_buff[i]);
	}
	
	do {
		if (wr_remain >=  MAX_VR_BUFF) {
			wr_len = MAX_VR_BUFF;
		} else {
			wr_len = wr_remain;
		}

		ret = hdd->ts->hideep_api->i2c_write(hdd->ts, vr_addr, wr_len, buff);
		if (ret < 0)
			goto i2c_err;

		wr_remain -= MAX_VR_BUFF;
		vr_addr += MAX_VR_BUFF;
		buff += MAX_VR_BUFF;
	} while(wr_remain > 0);

	ts_log_ic_dbg("(0x%02x:%d)", addr, len);
	return ret;

i2c_err:
	ts_log_err("i2c_err");
	return ret;
}

static int hideep_download_uc(const char __user *uc, size_t count, int offset)
{
	int ret;
	unsigned char *ucode;
	int len = offset;

	ts_log_ic_dbg("count = %zu", count);

	len += count;
	if (len > DATA_SIZE) {
		ts_log_err("over size data!!!");
		return -1;
	}

	ucode = kmalloc(count, GFP_KERNEL);

	ret = copy_from_user(ucode + offset, uc, count);
	if (ret < 0) {
		ts_log_err("ADDR_UC : copy_to_user");
		kfree(ucode);
		return 0;
	}

	disable_irq(hdd->ts->client->irq);
	hdd->ts->dev_state = state_updating;
	hdd->ts->hideep_api->update_part(hdd->ts, ucode, count, offset, false);
	enable_irq(hdd->ts->client->irq);
	kfree(ucode);

	ts_log_ic_dbg("Download_uc(%zu)", count);

	return count;
}

static int hideep_debug_open(struct inode *inode, struct file *file)
{	
	hdd->release_flag = false;

	file->private_data = hdd;
	ts_log_ic_dbg("hideep_debug_open");

	return 0;
}

static int hideep_debug_release(struct inode *inode, struct file *file)
{
	ts_log_ic_dbg("");
	if (!hdd->release_flag)
		return -1;
	hdd->release_flag = false;
	file->private_data = NULL;
	return 0;
}

static unsigned int hideep_debug_poll(struct file *file, struct poll_table_struct *wait)
{
	unsigned int mask = 0;
	struct hideep_debug_dev_t *drv_info;

	if (file->private_data == NULL)
		return 0;

	drv_info = file->private_data;

	poll_wait(file, &drv_info->i_packet, wait);

	if (drv_info->ready) {
		mask |= POLLIN | POLLRDNORM;
		drv_info->ready = 0;
	}

	return mask;
}

static ssize_t hideep_debug_read(struct file *file, char __user *buf, size_t count, loff_t *offset)
{
	int ret = -1;
	ssize_t rd_len = 0;	
	unsigned char *rd_buffer = NULL;
	unsigned char *data = NULL;
	struct hideep_debug_dev_t *drv_info = file->private_data;

	ts_log_ic_dbg("count = %zu", count);

	if (file->private_data == NULL)
		return 0;

	drv_info->vr_size = count;
	rd_len = count;

	data = kmalloc(rd_len, GFP_KERNEL);

	if (*offset < HIDEEP_VR_ADDR_LEN) {
		if (*offset == HIDEEP_RAW_DATA_ADDR) {
			if (drv_info->debug_enable == true) {
				mutex_lock(&drv_info->ts->dev_mutex);
				drv_info->vr_size = count;
				rd_buffer = drv_info->img_buff;
				rd_len = count;
				ret = 0;
				mutex_unlock(&drv_info->ts->dev_mutex);
			} else {
				ret = hideep_get_vreg(*offset, rd_len);
				rd_buffer = drv_info->vr_buff;
			}
		} else {
			ret = hideep_get_vreg(*offset, rd_len);
			rd_buffer = drv_info->vr_buff;
		}
		if (ret < 0)
			rd_len = 0;
	}  else if (*offset & (HIDEEP_I2C_BYPASS)) {
        ret = hideep_i2c_recv(rd_len);
        if (ret < 0){
			ts_log_err("ret = %d",ret);
	        rd_len = 0;
		}else{
			rd_buffer = drv_info->vr_buff;
		}
 	} 	else if (*offset & HIDEEP_NVM_DOWNLOAD) {
		rd_len = count;
		memset(data, 0x0, rd_len);

		disable_irq(drv_info->ts->client->irq);
		mutex_lock(&drv_info->ts->dev_mutex);
		mutex_lock(&drv_info->ts->i2c_mutex);

		drv_info->ts->hideep_api->sp_func(drv_info->ts, data, rd_len, *offset & 0xfffff);

		mutex_unlock(&drv_info->ts->dev_mutex);
		mutex_unlock(&drv_info->ts->i2c_mutex);
		enable_irq(drv_info->ts->client->irq);

		rd_buffer = data;
	} else {
		ts_log_err("undefined address");
		kfree(data);
		return 0;
	}

	ret = copy_to_user(buf, rd_buffer, rd_len);

	if (ret < 0) {
		ts_log_err("error : copy_to_user");
		kfree(data);
		return -EFAULT;
	}

	kfree(data);
	return rd_len;
}

static ssize_t hideep_debug_write(struct file *file, const char __user *buf, size_t count, loff_t *offset)
{
	int ret;
	struct hideep_debug_dev_t *drv_info = file->private_data;
	int wr_len = 0;

	ts_log_ic_dbg("count = %zu", count);
	if (file->private_data == NULL)
		return 0;
		
	if ((*offset & (HIDEEP_NVM_DOWNLOAD|HIDEEP_I2C_BYPASS)) == 0) {
        wr_len = count;

		ret = copy_from_user(drv_info->vr_buff, buf, wr_len);
		if (ret < 0) {
			ts_log_err("error : copy_to_user");
			return -EFAULT;
		}

		ret = hideep_set_vreg(*offset, wr_len);
		if(ret < 0)
			wr_len = 0;
	}  else if (*offset & (HIDEEP_I2C_BYPASS)) {
        wr_len = count;
		ret = copy_from_user(drv_info->vr_buff, buf, wr_len);
        ret = hideep_i2c_send(wr_len);
	} else if (*offset & HIDEEP_NVM_DOWNLOAD) {
		wr_len = hideep_download_uc(buf, count, *offset & 0xfffff);
    } else {
	    ts_log_err("hideep_write : undefined address, 0x%08x", (int)*offset);
		return 0;
    }

	return wr_len;
}

static loff_t hideep_debug_llseek(struct file *file, loff_t off, int whence)
{
	loff_t newpos;
	struct hideep_debug_dev_t *drv_info = file->private_data;

	ts_log_ic_dbg("off = 0x%08x, whence = %d", (unsigned int)off, whence);
	if(file->private_data == NULL)
		return -EFAULT;

	switch (whence) {
		/* SEEK_SET */
		case 0:
			newpos = off;
			break;
		/* SEEK_CUR */
		case 1:
			ts_log_ic_dbg("set mode off = 0x%08x", (unsigned int)off);
			if (off & HIDEEP_RELEASE_FLAG) {
				ts_log_ic_dbg("set release flag");
				drv_info->release_flag = true;
			}
			newpos = file->f_pos;
			break;
		/* SEEK_END */
		case 2:
			newpos = file->f_pos;
			break;
		default:
			return -EINVAL;
	}
	
	if (newpos < 0)
		return -EINVAL;

	file->f_pos = newpos;

	return newpos;
}

static const struct file_operations hideep_debug_fops = {
	.owner = THIS_MODULE,
	.open = hideep_debug_open,
	.poll = hideep_debug_poll,
	.release = hideep_debug_release,
	.read = hideep_debug_read,
	.write = hideep_debug_write,
	.llseek = hideep_debug_llseek,
};

static struct miscdevice hideep_debug_dev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = HIDEEP_DEBUG_DEVICE_NAME,
	.fops = &hideep_debug_fops
};

void hideep_debug_uninit()
{
	if(hdd->vr_buff)
		kfree(hdd->vr_buff);
	if (hdd->img_buff)
		kfree(hdd->img_buff);
	
	misc_deregister(&hideep_debug_dev);
	
	return;
}

int hideep_debug_init(struct hideep_t *ts)
{
	int ret = 0;
	hdd = &ts->debug_dev;
	
	ret = misc_register(&hideep_debug_dev);
	if (ret) {
		ts_log_err("hideep debug device register fail!!!");
		goto fail;
	}
	
	init_waitqueue_head(&hdd->i_packet);

	hdd->ts = ts;
	hdd->debug_enable = false;

	/* support max channel size.... */
	hdd->vr_size = MAX_RAW_SIZE;

	hdd->vr_buff = kmalloc(hdd->vr_size, GFP_KERNEL);
	hdd->img_buff = kmalloc(hdd->vr_size, GFP_KERNEL);

	memset(hdd->vr_buff, 0x0, MAX_VR_BUFF);
	memset(hdd->img_buff, 0x0, MAX_RAW_SIZE);
	
	if (!hdd->vr_buff || !hdd->img_buff) {
		goto fail;
	}

	ts_log_info("hideep_debug_init....");
	return 0;

fail:
	if (hdd->vr_buff)
		kfree(hdd->vr_buff);
	if (hdd->img_buff)
		kfree(hdd->img_buff);
	return ret;
}
