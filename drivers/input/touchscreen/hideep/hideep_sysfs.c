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

static ssize_t write_fw(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
	struct hideep_t *ts = dev_get_drvdata(dev);
	int mode, ret;
	char *fw_name;

	sscanf(buf, "%d", &mode);

	if (mode == 1) {
		disable_irq(ts->client->irq);
		ts->dev_state = state_updating;
		ts->manually_update = true;
		fw_name = kasprintf(GFP_KERNEL, "hideep_ts_%04x.bin", ts->dwz_info->product_id);
		if (fw_name) {
			ret = ts->hideep_api->update_all(ts, fw_name);
			kfree(fw_name);
		} else {
			ts_log_err("can't allocate memory");
			ts->dev_state = state_normal; 
		}
		enable_irq(ts->client->irq);

		if (ret) {
			ts_log_err("The firmware update failed(%d)", ret);
		}
	}
	
	return count;
}

static ssize_t logflag_show(struct device *dev, struct device_attribute *attr, char *buf) 
{
	ssize_t len; 
 
	ts_log_info("enter"); 
	len = scnprintf(buf, PAGE_SIZE, "Debug\t= 0x01\nCoord\t= 0x02\n \
		I2C\t= 0x04\nUpdate\t= 0x08\nIC Debug = 0x10\nPower\t= 0x20\n \
		Log Flag = 0x%02x\n", logflags);
	ts_log_debug("logflag = 0x%02x ", logflags);

	return len;
}

static ssize_t logflag_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
	struct hideep_t *ts = dev_get_drvdata(dev);
	int temp;
	
	mutex_lock(&ts->dev_mutex);	

	sscanf (buf,"%02x", &temp);
	ts_log_info("temp flag =%02x", temp);

	logflags &= 0x00;

	if (temp & HIDEEP_LOG_DEBUG)
		logflags |= HIDEEP_LOG_DEBUG;
	if (temp & HIDEEP_LOG_COORD)
		logflags |= HIDEEP_LOG_COORD;
	if (temp & HIDEEP_LOG_I2C)
		logflags |= HIDEEP_LOG_I2C;
	if (temp & HIDEEP_LOG_UPDATE)
		logflags |= HIDEEP_LOG_UPDATE;
	if (temp & HIDEEP_LOG_IC_DBG)
		logflags |= HIDEEP_LOG_IC_DBG;
	if (temp & HIDEEP_LOG_POWER)
		logflags |= HIDEEP_LOG_POWER;

	ts_log_info("enter, logflag =%02x", logflags);
	mutex_unlock(&ts->dev_mutex); 
	
	return count;
}

static ssize_t fw_version_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	int len = 0;

	struct hideep_t *ts = dev_get_drvdata(dev);

	ts_log_info("release version : %04x", ts->dwz_info->release_ver);

	mutex_lock(&ts->dev_mutex);
	len = scnprintf(buf, PAGE_SIZE, "%04x\n", ts->dwz_info->release_ver);
	mutex_unlock(&ts->dev_mutex);
	return len;
}

static ssize_t product_id_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	int len = 0;

	struct hideep_t *ts = dev_get_drvdata(dev);

	ts_log_info("product id : %04x", ts->dwz_info->product_id);

	mutex_lock(&ts->dev_mutex);
	len = scnprintf(buf, PAGE_SIZE, "%04x\n", ts->dwz_info->product_id);
	mutex_unlock(&ts->dev_mutex);
	return len;
}

static ssize_t ic_info_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	int len = 0;

	struct hideep_t *ts = dev_get_drvdata(dev);

	mutex_lock(&ts->dev_mutex);
	len = scnprintf(buf, PAGE_SIZE, "factory id : %02x\nD/D ver : %d.%02d\nDescription : %s\n",
		ts->dwz_info->release_ver, HIDEEP_DD_VERSION_MAJOR,
		HIDEEP_DD_VERSION_MINOR, HIDEEP_DD_DESCRIPTION);
	mutex_unlock(&ts->dev_mutex);
	return len;
}

static ssize_t power_status(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct hideep_t *ts = dev_get_drvdata(dev);
	int len;
	
	len = scnprintf(buf, PAGE_SIZE, "power status : %s\n", (ts->dev_state == state_init) ? "off" : "on");
	
	return len;
}

static ssize_t power_control(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
	struct hideep_t *ts = dev_get_drvdata(dev);
	int on;
    
	sscanf(buf, "%d", &on);
	if (on) {
		ts->hideep_api->power(ts, on);
		ts->dev_state = state_normal;
		ts->hideep_api->reset_ic(ts);
	} else {
		ts->hideep_api->power(ts, on);
		ts->dev_state = state_init;
	}
	
	return count;
}

#ifdef CONFIG_HIDEEP_AULU_Z
static ssize_t calibration_status(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct hideep_t *ts = dev_get_drvdata(dev);
	int len;
	
	len = scnprintf(buf, PAGE_SIZE, "calibration mode enable : %s\n", (ts->cal_enable == false) ? "off" : "on");
	
	return len;
}

static ssize_t calibration_enable(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
	struct hideep_t *ts = dev_get_drvdata(dev);
	int on;
    
	sscanf(buf, "%d", &on);

	if (on) {
		ts->cal_enable = true;
	} else {
		ts->cal_enable = false;
	}
	
	return count;
}
#endif

#ifdef CONFIG_HIDEEP_STYLUS
static ssize_t stylus_status(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct hideep_t *ts = dev_get_drvdata(dev);
	int len;
	unsigned char status[1];

	ts->hideep_api->i2c_read(ts, 0xB00C, 1, status)	;

	len = scnprintf(buf, PAGE_SIZE, "stylus mode enable : %s\n", (status[0] == 0x00) ? "off" : "on");
	
	return len;
}

static ssize_t stylus_enable(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
	struct hideep_t *ts = dev_get_drvdata(dev);
	int on;
	unsigned char data[2];
    
	sscanf(buf, "%d", &on);

	data[0] = 0x04;

	if (on) {
		data[1] = 0x01;
		ts->hideep_api->i2c_write(ts, HIDEEP_SWTICH_CMD, 2, data);
	} else {
		data[1] = 0x00;
		ts->hideep_api->i2c_write(ts, HIDEEP_SWTICH_CMD, 2, data);
	}
	
	return count;
}
#endif

static ssize_t debug_status(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct hideep_t *ts = dev_get_drvdata(dev);
	int len;
	
	len = scnprintf(buf, PAGE_SIZE, "debug mode : %s\n", (ts->debug_dev.debug_enable == 0) ? "off" : "on");
	
	return len;
}

static ssize_t debug_mode(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
	struct hideep_t *ts = dev_get_drvdata(dev);
	int on;
	unsigned char data[2];
    
	sscanf(buf, "%d", &on);
	if (on) {
		ts->debug_dev.debug_enable = 1;
		ts->dev_state = state_debugging;
	} else {
		ts->debug_dev.debug_enable = 0;
		ts->dev_state = state_normal;
		/* set touch mode */
		data[0] = 0x00;
		data[1] = 0x00;
		ts->hideep_api->i2c_write(ts, HIDEEP_OPMODE_CMD, 2, data);
	}
	
	return count;
}

static DEVICE_ATTR(update_fw, 0664, NULL, write_fw);
static DEVICE_ATTR(version, 0664, fw_version_show, NULL);
static DEVICE_ATTR(product_id, 0664, product_id_show, NULL);
static DEVICE_ATTR(info, 0664, ic_info_show, NULL);
static DEVICE_ATTR(logflag, 0664, logflag_show, logflag_store);
static DEVICE_ATTR(power_en, 0664, power_status, power_control);
static DEVICE_ATTR(debug_en, 0664, debug_status, debug_mode);
#ifdef CONFIG_HIDEEP_AULU_Z
static DEVICE_ATTR(cal_en, 0664, calibration_status, calibration_enable);
#endif
#ifdef CONFIG_HIDEEP_STYLUS
static DEVICE_ATTR(stylus_en, 0664, stylus_status, stylus_enable);
#endif

static struct attribute *hideep_ts_sysfs_entries[] = {
	&dev_attr_update_fw.attr,
	&dev_attr_version.attr,
	&dev_attr_product_id.attr,
	&dev_attr_info.attr,
	&dev_attr_logflag.attr,
	&dev_attr_power_en.attr,
	&dev_attr_debug_en.attr,
#ifdef CONFIG_HIDEEP_AULU_Z
	&dev_attr_cal_en.attr,
#endif
#ifdef CONFIG_HIDEEP_STYLUS
	&dev_attr_stylus_en.attr,
#endif
	NULL
};

static struct attribute_group hideep_ts_attr_group = {
	.attrs  = hideep_ts_sysfs_entries,
};

int hideep_sysfs_init(struct hideep_t *ts)
{
	int ret;
	struct  i2c_client *client = ts->client;

	/* Create the files associated with this kobject */
	ret = sysfs_create_group(&client->dev.kobj, &hideep_ts_attr_group);

	ts_log_info("device : %s ", client->dev.kobj.name);
	ret = sysfs_create_link(NULL, &client->dev.kobj, "hideep");
	
	if (ret) {
		ts_log_err("%s: Fail create link error = %d\n", __func__, ret);
	}
	
	return ret;
}

int hideep_sysfs_exit(struct hideep_t *ts)
{
	struct  i2c_client *client = ts->client;

	sysfs_remove_link(NULL, "hideep");    
	sysfs_remove_group(&client->dev.kobj, &hideep_ts_attr_group);

	return 0;
}
