/* Marvell Bluetooth driver: sysfs related functions
 *
 * Copyright (C) 2015, Marvell International Ltd.
 *
 * This software file (the "File") is distributed by Marvell International
 * Ltd. under the terms of the GNU General Public License Version 2, June 1991
 * (the "License").  You may use, redistribute and/or modify this File in
 * accordance with the terms and conditions of the License, a copy of which
 * is available on the worldwide web at
 * http://www.gnu.org/licenses/old-licenses/gpl-2.0.txt.
 *
 * THE FILE IS DISTRIBUTED AS-IS, WITHOUT WARRANTY OF ANY KIND, AND THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE
 * ARE EXPRESSLY DISCLAIMED.  The License provides additional details about
 * this warranty disclaimer.
 */

#include <net/bluetooth/bluetooth.h>
#include <net/bluetooth/hci_core.h>
#include "btmrvl_drv.h"

bool mfg_mode;
EXPORT_SYMBOL_GPL(mfg_mode);
char mfg_firmware[32];
EXPORT_SYMBOL_GPL(mfg_firmware);

static ssize_t
btmrvl_sysfs_get_mfg_mode(struct device *dev, struct device_attribute *attr,
			  char *buf)
{
	struct btmrvl_private *priv = hci_get_drvdata(to_hci_dev(dev));

	return snprintf(buf, PAGE_SIZE, "%d\n", priv->adapter->mfg_mode);
}

static ssize_t
btmrvl_sysfs_set_mfg_mode(struct device *dev, struct device_attribute *attr,
			  const char *buf, size_t count)
{
	bool res;

	if (strtobool(buf, &res))
		return -EINVAL;

	mfg_mode = res;

	return count;
}

static DEVICE_ATTR(mfg_mode, S_IRUGO | S_IWUSR,
		   btmrvl_sysfs_get_mfg_mode,
		   btmrvl_sysfs_set_mfg_mode);

static ssize_t btmrvl_sysfs_show_mfg_firmware(struct device *dev,
					      struct device_attribute *attr,
					      char *buf)
{
	return snprintf(buf, PAGE_SIZE, "%s\n", mfg_firmware);
}

static ssize_t btmrvl_sysfs_store_mfg_firmware(struct device *dev,
					       struct device_attribute *attr,
					       const char *buf, size_t count)
{
	int len;

	len = strlen(buf);
	if (len > sizeof(mfg_firmware))
		return -EINVAL;

	strcpy(mfg_firmware, buf);
	mfg_firmware[len - 1] = '\0';

	return count;
}
static DEVICE_ATTR(mfg_firmware, S_IRUGO | S_IWUSR,
		   btmrvl_sysfs_show_mfg_firmware,
		   btmrvl_sysfs_store_mfg_firmware);

int btmrvl_sysfs_register(struct hci_dev *hdev)
{
	int ret;

	/* Create sysfs file to control manufacturing mode feature*/
	ret = device_create_file(&hdev->dev, &dev_attr_mfg_mode);
	if (ret)
		BT_ERR("%s failed to create sysfs file mfg_mode", hdev->name);

	/* Create sysfs file to store manufacturing firmware name */
	ret = device_create_file(&hdev->dev, &dev_attr_mfg_firmware);
	if (ret)
		BT_ERR("%s failed to create sysfs file mfg_firmware",
		       hdev->name);

	return ret;
}

void btmrvl_sysfs_unregister(struct hci_dev *hdev)
{
	device_remove_file(&hdev->dev, &dev_attr_mfg_mode);
	device_remove_file(&hdev->dev, &dev_attr_mfg_firmware);
}

