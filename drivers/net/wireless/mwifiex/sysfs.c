/* Marvell wireless LAN device driver: sysfs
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

#include "main.h"

bool mfg_mode;
char mfg_firmware[32];

static ssize_t
mwifiex_sysfs_get_mfg_mode(struct device *dev, struct device_attribute *attr,
			   char *buf)
{
	struct mwifiex_private *priv = to_net_dev(dev)->ml_priv;

	return snprintf(buf, PAGE_SIZE, "%d\n", priv->adapter->mfg_mode);
}

static ssize_t
mwifiex_sysfs_set_mfg_mode(struct device *dev, struct device_attribute *attr,
			   const char *buf, size_t count)
{
	bool res;

	if (strtobool(buf, &res))
		return -EINVAL;

	mfg_mode = res;

	return count;
}

static DEVICE_ATTR(mfg_mode, S_IRUGO | S_IWUSR,
		   mwifiex_sysfs_get_mfg_mode,
		   mwifiex_sysfs_set_mfg_mode);

static ssize_t mwifiex_sysfs_show_mfg_firmware(struct device *dev,
					       struct device_attribute *attr,
					       char *buf)
{
	return snprintf(buf, PAGE_SIZE, "%s\n", mfg_firmware);
}

static ssize_t mwifiex_sysfs_store_mfg_firmware(struct device *dev,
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
		   mwifiex_sysfs_show_mfg_firmware,
		   mwifiex_sysfs_store_mfg_firmware);

static ssize_t mwifiex_sysfs_show_hscfg(struct device *dev,
					struct device_attribute *attr,
					char *buf)
{
	struct mwifiex_private *priv = mwifiex_netdev_get_priv(to_net_dev(dev));
	struct mwifiex_ds_hs_cfg hscfg;

	mwifiex_set_hs_params(priv, HostCmd_ACT_GEN_GET,
			      MWIFIEX_SYNC_CMD, &hscfg);

	return snprintf(buf, PAGE_SIZE, "%u 0x%x 0x%x\n", hscfg.conditions,
			hscfg.gpio, hscfg.gap);
}

static ssize_t mwifiex_sysfs_store_hscfg(struct device *dev,
					 struct device_attribute *attr,
					 const char *buf, size_t count)
{
	struct mwifiex_private *priv = mwifiex_netdev_get_priv(to_net_dev(dev));
	struct mwifiex_ds_hs_cfg hscfg;
	int arg_num;
	int conditions = HS_CFG_COND_DEF;
	u32 gpio = HS_CFG_GPIO_DEF, gap = HS_CFG_GAP_DEF;

	arg_num = sscanf(buf, "%d %x %x", &conditions, &gpio, &gap);
	memset(&hscfg, 0, sizeof(struct mwifiex_ds_hs_cfg));

	if (arg_num > 3) {
		dev_err(priv->adapter->dev, "Too many arguments\n");
		return -EINVAL;
	}

	if (arg_num >= 1 && arg_num < 3)
		mwifiex_set_hs_params(priv, HostCmd_ACT_GEN_GET,
				      MWIFIEX_SYNC_CMD, &hscfg);

	if (arg_num) {
		if (conditions == HS_CFG_CANCEL) {
			mwifiex_cancel_hs(priv, MWIFIEX_ASYNC_CMD);
			return count;
		}
		hscfg.conditions = conditions;
	}
	if (arg_num >= 2)
		hscfg.gpio = gpio;
	if (arg_num == 3)
		hscfg.gap = gap;

	hscfg.is_invoke_hostcmd = false;
	mwifiex_set_hs_params(priv, HostCmd_ACT_GEN_SET,
			      MWIFIEX_SYNC_CMD, &hscfg);

	return count;
}
static DEVICE_ATTR(hscfg, S_IRUGO | S_IWUSR,
		   mwifiex_sysfs_show_hscfg,
		   mwifiex_sysfs_store_hscfg);

int mwifiex_sysfs_register(struct mwifiex_private *priv)
{
	int ret;

	/* Create sysfs file to control manufacturing mode feature*/
	ret = device_create_file(&priv->netdev->dev, &dev_attr_mfg_mode);
	if (ret)
		dev_err(priv->adapter->dev,
			"failed to create sysfs file mfg_mode\n");

	/* Create sysfs file for manufacturing firmware name */
	ret = device_create_file(&priv->netdev->dev, &dev_attr_mfg_firmware);
	if (ret)
		dev_err(priv->adapter->dev,
			"failed to create sysfs file mfg_firmware\n");

	/* Create sysfs file for host sleep configuration */
	ret = device_create_file(&priv->netdev->dev, &dev_attr_hscfg);
	if (ret)
		dev_err(priv->adapter->dev,
			"failed to create sysfs file hscfg\n");

	return ret;
}

void mwifiex_sysfs_unregister(struct mwifiex_private *priv)
{
	device_remove_file(&priv->netdev->dev, &dev_attr_mfg_mode);
	device_remove_file(&priv->netdev->dev, &dev_attr_mfg_firmware);
	device_remove_file(&priv->netdev->dev, &dev_attr_hscfg);
}
