/*
 * Copyright (c) 2015--2017 Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version
 * 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/delay.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/pm_runtime.h>
#include <linux/regulator/consumer.h>
#include <media/v4l2-ctrls.h>
#include <media/v4l2-device.h>
#include <linux/acpi.h>
#include <media/intel-acpi-camera.h>

#define DW9714_NAME		"dw9714"
#define DW9714_MAX_FOCUS_POS	1023
#define DW9714_CTRL_STEPS	16	/* Keep this value power of 2 */
#define DW9714_CTRL_DELAY_US	1000
#define VCM_DEFAULT_S 0x0
#define VCM_VAL(data, s) (u16)((data) << 4 | (s))

struct dw9714_power_seq_entity {
	enum intel_acpi_camera_pwr_type type;
	char ent_name[32];
	unsigned int val;
	unsigned int delay; /* delay in micro seconds */
	struct regulator *regulator_priv; /* R/W */
};

/* dw9714 device structure */
struct dw9714_device {
	struct i2c_client *client;
	struct v4l2_ctrl_handler ctrls_vcm;
	struct v4l2_subdev sd;
	u16 current_val;
	struct dw9714_power_seq_entity *pwr_entity;
	int pwr_entity_num;
};

#define to_dw9714_vcm(_ctrl)	\
	container_of(_ctrl->handler, struct dw9714_device, ctrls_vcm)

static int dw9714_i2c_write(struct i2c_client *client, u16 data)
{
	const int num_msg = 1;
	int ret;
	u16 val = cpu_to_be16(data);
	struct i2c_msg msg = {
		.addr = client->addr,
		.flags = 0,
		.len = sizeof(val),
		.buf = (u8 *) &val,
	};

	ret = i2c_transfer(client->adapter, &msg, num_msg);

	/*One retry */
	if (ret != num_msg)
		ret = i2c_transfer(client->adapter, &msg, num_msg);

	if (ret != num_msg) {
		dev_err(&client->dev, "I2C write fail fail\n");
		return -EIO;
	} else {
		return 0;
	}
}

static int dw9714_t_focus_vcm(struct dw9714_device *dw9714_dev, u16 val)
{
	struct i2c_client *client = dw9714_dev->client;
	int ret = -EINVAL;

	dev_dbg(&client->dev, "Setting new value VCM: %d\n", val);
	dw9714_dev->current_val = val;

	ret = dw9714_i2c_write(client, VCM_VAL(val, VCM_DEFAULT_S));
	return ret;
}

static int dw9714_set_ctrl(struct v4l2_ctrl *ctrl)
{
	struct dw9714_device *dev_vcm = to_dw9714_vcm(ctrl);

	if (ctrl->id == V4L2_CID_FOCUS_ABSOLUTE)
		return dw9714_t_focus_vcm(dev_vcm, ctrl->val);
	else
		return -EINVAL;
}

static const struct v4l2_ctrl_ops dw9714_vcm_ctrl_ops = {
	.s_ctrl = dw9714_set_ctrl,
};

static int dw9714_init_controls(struct dw9714_device *dev_vcm)
{
	struct v4l2_ctrl_handler *hdl = &dev_vcm->ctrls_vcm;
	const struct v4l2_ctrl_ops *ops = &dw9714_vcm_ctrl_ops;
	struct i2c_client *client = dev_vcm->client;

	v4l2_ctrl_handler_init(hdl, 1);

	v4l2_ctrl_new_std(hdl, ops, V4L2_CID_FOCUS_ABSOLUTE,
			  0, DW9714_MAX_FOCUS_POS, 1, 0);

	if (hdl->error)
		dev_err(&client->dev, "dw9714_init_controls fail\n");
	dev_vcm->sd.ctrl_handler = hdl;
	return hdl->error;
}

static void dw9714_subdev_cleanup(struct dw9714_device *dw9714_dev)
{
	v4l2_ctrl_handler_free(&dw9714_dev->ctrls_vcm);
	v4l2_async_unregister_subdev(&dw9714_dev->sd);
	v4l2_device_unregister_subdev(&dw9714_dev->sd);
	media_entity_cleanup(&dw9714_dev->sd.entity);
}

static int dw9714_open(struct v4l2_subdev *sd, struct v4l2_subdev_fh *fh)
{
	struct dw9714_device *dw9714_dev = container_of(sd,
							struct dw9714_device,
							sd);
	struct device *dev = &dw9714_dev->client->dev;
	int rval;

	rval = pm_runtime_get_sync(dev);
	dev_dbg(dev, "%s rval = %d\n", __func__, rval);

	return rval;
}

static int dw9714_close(struct v4l2_subdev *sd, struct v4l2_subdev_fh *fh)
{
	struct dw9714_device *dw9714_dev = container_of(sd,
							struct dw9714_device,
							sd);
	struct device *dev = &dw9714_dev->client->dev;

	dev_dbg(dev, "%s\n", __func__);
	pm_runtime_put(dev);

	return 0;
}

static const struct v4l2_subdev_internal_ops dw9714_int_ops = {
	.open = dw9714_open,
	.close = dw9714_close,
};

static const struct v4l2_subdev_ops dw9714_ops = { };

static void dw9714_powerdown_entities(struct dw9714_device *dw9714_dev,
					int entity_index)
{
	struct dw9714_power_seq_entity *entity;
	int idx;
	struct device *dev;

	if ((!dw9714_dev) || (!dw9714_dev->client))
		return;

	idx = entity_index;
	if (!idx)
		return;
	dev = &dw9714_dev->client->dev;

	for (; idx >= 0; idx--) {
		entity = &dw9714_dev->pwr_entity[idx];
		dev_dbg(dev, "%s power type %d index %d\n",
				__func__, entity->type, idx);

		switch (entity->type) {
		case INTEL_ACPI_CAMERA_REGULATOR:
			if (!entity->regulator_priv)
				break;
			regulator_disable(entity->regulator_priv);
			break;
		default:
			dev_err(dev, "%s Invalid power entity type\n",
				__func__);
			break;
		}

		if (entity->delay)
			usleep_range(entity->delay, entity->delay + 10);
	}
}

static int dw9714_powerup_entities(struct dw9714_device *dw9714_dev)
{
	struct dw9714_power_seq_entity *entity;
	int idx, rval;
	struct device *dev;

	if ((!dw9714_dev) || (!dw9714_dev->pwr_entity_num) ||
		(!dw9714_dev->client))
		return 0;

	dev = &dw9714_dev->client->dev;
	for (idx = 0; idx < dw9714_dev->pwr_entity_num; idx++) {
		entity = &dw9714_dev->pwr_entity[idx];
		dev_dbg(dev,
			"%s power type %d index %d value %d delay %d\n",
			__func__, entity->type, idx,
			entity->val, entity->delay);

		switch (entity->type) {
		case INTEL_ACPI_CAMERA_REGULATOR:
			if (!entity->regulator_priv) {
				dev_err(dev, "no regulator acquired\n");
				break;
			}

			rval = regulator_enable(entity->regulator_priv);
			if (rval) {
				dev_err(dev,
					"Regulator enable failed: %d\n", rval);
				devm_regulator_put(entity->regulator_priv);
				entity->regulator_priv = NULL;
				goto error;
			}
			if (regulator_set_voltage(entity->regulator_priv,
						  entity->val, entity->val)) {
				dev_err(dev, "failed to set reg\n");
				break;
			}
			break;
		default:
			dev_err(dev, "Invalid power type\n");
			rval = -ENODEV;
			goto error;
		}
		if (entity->delay)
			usleep_range(entity->delay, entity->delay + 10);
	}
	return 0;
error:
	dev_err(dev, "Error: Powerup entities failed\n");
	if (idx > 0)
		dw9714_powerdown_entities(dw9714_dev, idx - 1);

	return rval;
}

/*
 * This function retrieves the ACPI data related to the VCM
 * and configures the regulator appropriately
 */
static int dw9714_init_power_resources(struct dw9714_device *dw9714_dev)
{
	struct acpi_buffer buf = { ACPI_ALLOCATE_BUFFER, NULL };
	struct intel_acpi_camera_pwdb *pwdb;
	union acpi_object *obj;
	int ret, i;
	int pwr_entry_num;
	struct device *dev = &dw9714_dev->client->dev;

	ret = acpi_evaluate_object(ACPI_HANDLE(dev), "PWDB", NULL, &buf);
	if (ACPI_FAILURE(ret) || !buf.pointer)
		return -EINVAL;

	obj = buf.pointer;
	if (obj->type != ACPI_TYPE_BUFFER ||
		obj->buffer.length < sizeof(*pwdb)) {
		ret = -EINVAL;
		goto error;
	}

	pwr_entry_num = obj->buffer.length / sizeof(*pwdb);
	if (!pwr_entry_num) {
		ret = -EINVAL;
		goto error;
	}

	dw9714_dev->pwr_entity_num = pwr_entry_num;

	dw9714_dev->pwr_entity = devm_kzalloc(dev,
				sizeof(struct dw9714_power_seq_entity) *
				pwr_entry_num, GFP_KERNEL);
	if (!dw9714_dev->pwr_entity) {
		dev_err(dev, "No power entries are found\n");
		ret = -ENOMEM;
		goto error;
	}

	pwdb = (struct intel_acpi_camera_pwdb *)obj->buffer.pointer;

	for (i = 0; i < pwr_entry_num; i++) {
		struct dw9714_power_seq_entity *entity =
				&dw9714_dev->pwr_entity[i];
		struct intel_acpi_camera_pwdb *acpi_entry =
				&pwdb[i];

		strncpy(entity->ent_name, acpi_entry->name,
			sizeof(dw9714_dev->pwr_entity[i].ent_name));
		entity->val = acpi_entry->value;
		entity->type = acpi_entry->entry_type;
		entity->delay = acpi_entry->delay;
		dev_dbg(dev, "%s: name %s value 0x%x delay 0x%x\n",
			__func__, entity->ent_name,
			entity->val, entity->delay);

		switch (acpi_entry->entry_type) {
		case INTEL_ACPI_CAMERA_REGULATOR:
			entity->regulator_priv =
			devm_regulator_get(dev, entity->ent_name);
			if (IS_ERR(entity->regulator_priv)) {
				entity->regulator_priv = NULL;
				ret = -ENODEV;
				goto error;
			}
			break;
		default:
			dev_err(dev, "Unknown power entry type: %d\n",
				entity->type);
			break;
		}
	}
error:
	ACPI_FREE(obj);
	return ret;
}

static int dw9714_probe(struct i2c_client *client,
			const struct i2c_device_id *devid)
{
	struct dw9714_device *dw9714_dev;
	int rval;

	dw9714_dev = devm_kzalloc(&client->dev, sizeof(*dw9714_dev),
				  GFP_KERNEL);

	if (dw9714_dev == NULL)
		return -ENOMEM;

	dw9714_dev->client = client;

	rval = dw9714_init_power_resources(dw9714_dev);
	if (rval)
		return rval != -ENODEV ? rval : -EPROBE_DEFER;

	v4l2_i2c_subdev_init(&dw9714_dev->sd, client, &dw9714_ops);
	dw9714_dev->sd.flags |= V4L2_SUBDEV_FL_HAS_DEVNODE;
	dw9714_dev->sd.internal_ops = &dw9714_int_ops;

	snprintf(dw9714_dev->sd.name,
		 sizeof(dw9714_dev->sd.name),
		 DW9714_NAME " %d-%4.4x", i2c_adapter_id(client->adapter),
		 client->addr);

	rval = dw9714_init_controls(dw9714_dev);
	if (rval)
		goto err_cleanup;
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	rval = media_entity_init(&dw9714_dev->sd.entity, 0, NULL, 0);
#else
	rval = media_entity_pads_init(&dw9714_dev->sd.entity, 0, NULL);
#endif
	if (rval < 0)
		goto err_cleanup;
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	dw9714_dev->sd.entity.type = MEDIA_ENT_T_V4L2_SUBDEV_LENS;
#else
	dw9714_dev->sd.entity.function = MEDIA_ENT_F_LENS;
#endif

	rval = v4l2_async_register_subdev(&dw9714_dev->sd);
	if (rval < 0)
		goto err_cleanup;

	pm_runtime_enable(&client->dev);

	return 0;

err_cleanup:
	dw9714_subdev_cleanup(dw9714_dev);
	dev_err(&client->dev, "Probe failed: %d\n", rval);
	return rval;
}

static int dw9714_remove(struct i2c_client *client)
{
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct dw9714_device *dw9714_dev = container_of(sd,
							struct dw9714_device,
							sd);

	pm_runtime_disable(&client->dev);
	dw9714_subdev_cleanup(dw9714_dev);

	return 0;
}

#ifdef CONFIG_PM

static int dw9714_runtime_suspend(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct dw9714_device *dw9714_dev = container_of(sd,
							struct dw9714_device,
							sd);

	dw9714_powerdown_entities(dw9714_dev, dw9714_dev->pwr_entity_num - 1);
	return 0;
}

static int dw9714_runtime_resume(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct dw9714_device *dw9714_dev = container_of(sd,
							struct dw9714_device,
							sd);
	return dw9714_powerup_entities(dw9714_dev);
}

/* This function sets the vcm position, so it consumes least current */
static int dw9714_vcm_suspend(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct dw9714_device *dw9714_dev = container_of(sd,
							struct dw9714_device,
							sd);
	int ret, val;

	for (val = dw9714_dev->current_val & ~(DW9714_CTRL_STEPS - 1);
	     val >= 0; val -= DW9714_CTRL_STEPS) {
		ret = dw9714_i2c_write(client,
				       VCM_VAL((u16) val, VCM_DEFAULT_S));
		if (ret)
			dev_err(dev, "%s I2C failure: %d", __func__, ret);
		usleep_range(DW9714_CTRL_DELAY_US, DW9714_CTRL_DELAY_US + 10);
	}
	return 0;
}

static int dw9714_suspend(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct dw9714_device *dw9714_dev = container_of(sd,
							struct dw9714_device,
							sd);
	dev_dbg(dev, "%s\n", __func__);

	dw9714_vcm_suspend(dev);
	dw9714_powerdown_entities(dw9714_dev, dw9714_dev->pwr_entity_num - 1);

	return 0;
}

/*
 * This function sets the vcm position, so the focus position is set
 * closer to the camera
 */
static int dw9714_vcm_resume(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct dw9714_device *dw9714_dev = container_of(sd,
							struct dw9714_device,
							sd);
	int ret, val;

	for (val = dw9714_dev->current_val % DW9714_CTRL_STEPS;
	     val < dw9714_dev->current_val + DW9714_CTRL_STEPS - 1;
	     val += DW9714_CTRL_STEPS) {
		ret = dw9714_i2c_write(client,
				       VCM_VAL((u16) val, VCM_DEFAULT_S));
		if (ret)
			dev_err(dev, "%s I2C failure: %d", __func__, ret);
		usleep_range(DW9714_CTRL_DELAY_US, DW9714_CTRL_DELAY_US + 10);
	}
	return 0;
}

static int dw9714_resume(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct dw9714_device *dw9714_dev = container_of(sd,
							struct dw9714_device,
							sd);
	int ret;

	ret = dw9714_powerup_entities(dw9714_dev);
	if (ret)
		goto error;

	dw9714_vcm_resume(dev);

	/* restore v4l2 control values */
	ret = v4l2_ctrl_handler_setup(&dw9714_dev->ctrls_vcm);
error:
	dev_dbg(dev, "%s rval = %d\n", __func__, ret);
	return ret;
}

#else

#define dw9714_suspend	NULL
#define dw9714_resume	NULL
#define dw9714_vcm_suspend	NULL
#define dw9714_vcm_resume	NULL
#define dw9714_runtime_suspend	NULL
#define dw9714_runtime_resume	NULL

#endif /* CONFIG_PM */

#ifdef CONFIG_ACPI
static const struct acpi_device_id dw9714_acpi_match[] = {
	{"DW9714", 0},
	{},
};
MODULE_DEVICE_TABLE(acpi, dw9714_acpi_match);
#endif

static const struct i2c_device_id dw9714_id_table[] = {
	{DW9714_NAME, 0},
	{}
};

MODULE_DEVICE_TABLE(i2c, dw9714_id_table);

static const struct dev_pm_ops dw9714_pm_ops = {
	.suspend = dw9714_suspend,
	.resume = dw9714_resume,
	.runtime_suspend = dw9714_runtime_suspend,
	.runtime_resume = dw9714_runtime_resume,
};

static struct i2c_driver dw9714_i2c_driver = {
	.driver = {
		.name = DW9714_NAME,
		.pm = &dw9714_pm_ops,
#ifdef CONFIG_ACPI
		.acpi_match_table = ACPI_PTR(dw9714_acpi_match),
#endif
	},
	.probe = dw9714_probe,
	.remove = dw9714_remove,
	.id_table = dw9714_id_table,
};

module_i2c_driver(dw9714_i2c_driver);

MODULE_AUTHOR("Tianshu Qiu <tian.shu.qiu@intel.com>");
MODULE_AUTHOR("Jian Xu Zheng <jian.xu.zheng@intel.com>");
MODULE_AUTHOR("Yuning Pu <yuning.pu@intel.com>");
MODULE_AUTHOR("Jouni Ukkonen <jouni.ukkonen@intel.com>");
MODULE_AUTHOR("Tommi Franttila <tommi.franttila@intel.com>");
MODULE_DESCRIPTION("DW9714 VCM driver");
MODULE_LICENSE("GPL");
