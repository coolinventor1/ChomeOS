// SPDX-License-Identifier: GPL-2.0
/*
 * MediaTek Camera EEPROM Driver
 *
 * Features:
 * 1. Runtime PM for safe Bus Power (dovdd) control.
 * 2. System suspend/resume for complete power management.
 * 3. Optional preload support (via DT) for fast camera initialization.
 * 4. Legacy "eeprom" sysfs file for libcamera compatibility.
 */

#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/pm_runtime.h>
#include <linux/regulator/consumer.h>
#include <linux/nvmem-provider.h>
#include <linux/delay.h>
#include <linux/sysfs.h>
#include <linux/slab.h>
#include <linux/property.h>

/* Adjust based on actual EEPROM size (e.g., 24C64 = 8192) */
#define MTK_EEPROM_SIZE 8192

struct mtk_eeprom_data {
	struct i2c_client *client;
	struct regulator *vcc_reg;
	struct regulator *dovdd_reg;
	struct nvmem_config nvmem_config;
	struct nvmem_device *nvmem;
	struct bin_attribute eeprom_attr;
	u8 *preloaded_buffer; /* Cache for fast access */
};

/* --- Power Management --- */

static int mtk_eeprom_runtime_resume(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct mtk_eeprom_data *data = i2c_get_clientdata(client);
	int ret;

	ret = regulator_enable(data->vcc_reg);
	if (ret) {
		dev_err(dev, "Failed to enable vcc: %d\n", ret);
		return ret;
	}

	if (data->dovdd_reg) {
		ret = regulator_enable(data->dovdd_reg);
		if (ret) {
			dev_err(dev, "Failed to enable dovdd: %d\n", ret);
			regulator_disable(data->vcc_reg);
			return ret;
		}
	}

	usleep_range(1000, 2000);
	return 0;
}

static int mtk_eeprom_runtime_suspend(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct mtk_eeprom_data *data = i2c_get_clientdata(client);

	if (data->dovdd_reg)
		regulator_disable(data->dovdd_reg);

	regulator_disable(data->vcc_reg);
	return 0;
}

static int mtk_eeprom_suspend(struct device *dev)
{
	return pm_runtime_force_suspend(dev);
}

static int mtk_eeprom_resume(struct device *dev)
{
	return pm_runtime_force_resume(dev);
}

/* --- Read Logic (With Preload Support) --- */

static int mtk_eeprom_read(void *priv, unsigned int offset, void *val, size_t bytes)
{
	struct mtk_eeprom_data *data = priv;
	struct i2c_client *client = data->client;
	size_t bytes_read, chunk;
	u8 *buf = val;
	int ret;

	/* Optimization: If preloaded, return data from RAM directly */
	if (data->preloaded_buffer) {
		if (offset + bytes > MTK_EEPROM_SIZE)
			return -EINVAL;

		memcpy(val, data->preloaded_buffer + offset, bytes);
		return 0;
	}

	/* Fallback: Physical I2C Read (with Power Management) */
	ret = pm_runtime_resume_and_get(&client->dev);
	if (ret < 0)
		return ret;

	/* Read in chunks (I2C_SMBUS_BLOCK_MAX = 32 bytes) */
	bytes_read = 0;
	while (bytes_read < bytes) {
		chunk = min_t(size_t, bytes - bytes_read, I2C_SMBUS_BLOCK_MAX);

		ret = i2c_smbus_read_i2c_block_data(client, offset + bytes_read,
						    chunk, buf + bytes_read);
		if (ret < 0)
			goto out_pm;

		if (ret != chunk) {
			ret = -EIO;
			goto out_pm;
		}

		bytes_read += ret;
	}

	ret = 0;

out_pm:
	pm_runtime_mark_last_busy(&client->dev);
	pm_runtime_put_autosuspend(&client->dev);
	return ret;
}

/* --- Sysfs Legacy Interface --- */

static ssize_t mtk_eeprom_attr_read(struct file *filp, struct kobject *kobj,
				    struct bin_attribute *bin_attr,
				    char *buf, loff_t off, size_t count)
{
	struct device *dev = kobj_to_dev(kobj);
	struct i2c_client *client = to_i2c_client(dev);
	struct mtk_eeprom_data *data = i2c_get_clientdata(client);
	int ret;

	ret = mtk_eeprom_read(data, off, buf, count);
	return ret ? ret : count;
}

/* --- Driver Probe --- */

static int mtk_eeprom_probe(struct i2c_client *client)
{
	struct mtk_eeprom_data *data;
	struct device *dev = &client->dev;
	int ret, i;

	/* Check I2C adapter capabilities */
	if (!i2c_check_functionality(client->adapter, I2C_FUNC_SMBUS_READ_I2C_BLOCK))
		return -EIO;

	data = devm_kzalloc(dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->client = client;
	i2c_set_clientdata(client, data);

	/* 1. Get Regulators */
	data->vcc_reg = devm_regulator_get(dev, "vcc");
	if (IS_ERR(data->vcc_reg))
		return dev_err_probe(dev, PTR_ERR(data->vcc_reg), "failed to get vcc\n");

	data->dovdd_reg = devm_regulator_get_optional(dev, "dovdd");
	if (IS_ERR(data->dovdd_reg)) {
		if (PTR_ERR(data->dovdd_reg) == -ENODEV)
			data->dovdd_reg = NULL;
		else
			return dev_err_probe(dev, PTR_ERR(data->dovdd_reg), "failed to get dovdd\n");
	}

	/* 2. Initialize Runtime PM - regulators are off at probe */
	pm_runtime_set_suspended(dev);
	pm_runtime_set_autosuspend_delay(dev, 1000);
	pm_runtime_use_autosuspend(dev);
	pm_runtime_enable(dev);

	/* 3. Optional Preload (configurable via device tree) */
	if (device_property_read_bool(dev, "mediatek,preload-eeprom")) {
		data->preloaded_buffer = devm_kzalloc(dev, MTK_EEPROM_SIZE, GFP_KERNEL);
		if (!data->preloaded_buffer) {
			dev_warn(dev, "Failed to allocate preload buffer\n");
			goto skip_preload;
		}

		/* Manually trigger power on for preload */
		ret = pm_runtime_resume_and_get(dev);
		if (ret < 0) {
			dev_warn(dev, "Failed to power on for preload: %d\n", ret);
			data->preloaded_buffer = NULL;
			goto skip_preload;
		}

		dev_info(dev, "Preloading EEPROM data...\n");
		/* Read entire EEPROM in chunks */
		for (i = 0; i < MTK_EEPROM_SIZE; i += 32) {
			int chunk = min(32, MTK_EEPROM_SIZE - i);
			ret = i2c_smbus_read_i2c_block_data(client, i, chunk, data->preloaded_buffer + i);
			if (ret != chunk) {
				dev_err(dev, "Preload failed at offset %d: %d\n", i, ret);
				/* Don't fail probe, just clear pointer and fall back to direct read */
				data->preloaded_buffer = NULL;
				break;
			}
		}

		pm_runtime_mark_last_busy(dev);
		pm_runtime_put_autosuspend(dev);

		if (data->preloaded_buffer)
			dev_info(dev, "Preloaded %d bytes\n", MTK_EEPROM_SIZE);
	}

skip_preload:

	/* 4. Create Legacy "eeprom" file */
	sysfs_bin_attr_init(&data->eeprom_attr);
	data->eeprom_attr.attr.name = "eeprom";
	data->eeprom_attr.attr.mode = 0444;
	data->eeprom_attr.read = mtk_eeprom_attr_read;
	data->eeprom_attr.size = MTK_EEPROM_SIZE;

	ret = sysfs_create_bin_file(&dev->kobj, &data->eeprom_attr);
	if (ret) {
		dev_err(dev, "Failed to create eeprom sysfs file: %d\n", ret);
		goto err_pm_disable;
	}

	/* 5. Setup NVMEM */
	data->nvmem_config.name = dev_name(dev);
	data->nvmem_config.dev = dev;
	data->nvmem_config.read_only = true;
	data->nvmem_config.root_only = true;
	data->nvmem_config.owner = THIS_MODULE;
	data->nvmem_config.reg_read = mtk_eeprom_read;
	data->nvmem_config.size = MTK_EEPROM_SIZE;
	data->nvmem_config.word_size = 1;
	data->nvmem_config.stride = 1;
	data->nvmem_config.priv = data;

	data->nvmem = devm_nvmem_register(dev, &data->nvmem_config);
	if (IS_ERR(data->nvmem)) {
		ret = PTR_ERR(data->nvmem);
		dev_err(dev, "Failed to register nvmem: %d\n", ret);
		goto err_sysfs_remove;
	}

	dev_info(dev, "Probe successful with Runtime PM\n");
	return 0;

err_sysfs_remove:
	sysfs_remove_bin_file(&dev->kobj, &data->eeprom_attr);
err_pm_disable:
	pm_runtime_dont_use_autosuspend(dev);
	pm_runtime_disable(dev);
	pm_runtime_set_suspended(dev);
	return ret;
}

static void mtk_eeprom_remove(struct i2c_client *client)
{
	struct mtk_eeprom_data *data = i2c_get_clientdata(client);
	struct device *dev = &client->dev;

	sysfs_remove_bin_file(&dev->kobj, &data->eeprom_attr);

	/* Disable PM without unnecessary power-on */
	pm_runtime_disable(dev);
	pm_runtime_dont_use_autosuspend(dev);

	/* If device is active, suspend it before exit */
	if (!pm_runtime_status_suspended(dev))
		mtk_eeprom_runtime_suspend(dev);

	pm_runtime_set_suspended(dev);
}

static const struct dev_pm_ops mtk_eeprom_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(mtk_eeprom_suspend, mtk_eeprom_resume)
	SET_RUNTIME_PM_OPS(mtk_eeprom_runtime_suspend,
			   mtk_eeprom_runtime_resume,
			   NULL)
};

static const struct i2c_device_id mtk_eeprom_id[] = {
	{ "mtk-camera-eeprom", 0 },
	{ }
};
MODULE_DEVICE_TABLE(i2c, mtk_eeprom_id);

static const struct of_device_id mtk_eeprom_of_match[] = {
	{ .compatible = "mediatek,camera-eeprom" },
	{ }
};
MODULE_DEVICE_TABLE(of, mtk_eeprom_of_match);

static struct i2c_driver mtk_eeprom_driver = {
	.driver = {
		.name = "mtk-camera-eeprom",
		.pm = &mtk_eeprom_pm_ops,
		.of_match_table = mtk_eeprom_of_match,
	},
	.probe_new = mtk_eeprom_probe,
	.remove = mtk_eeprom_remove,
	.id_table = mtk_eeprom_id,
};
module_i2c_driver(mtk_eeprom_driver);

MODULE_AUTHOR("Adlavinitha Reddy <adlavinitha.reddy@mediatek.com>");
MODULE_DESCRIPTION("MediaTek Camera EEPROM Driver with Runtime PM");
MODULE_LICENSE("GPL");
