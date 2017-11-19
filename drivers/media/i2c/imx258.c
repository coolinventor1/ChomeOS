/*
 * Copyright (c) 2017 Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version
 * 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 */

#include <linux/acpi.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/pm_runtime.h>
#include <media/v4l2-ctrls.h>
#include <media/v4l2-device.h>

#ifndef V4L2_CID_DIGITAL_GAIN
#define V4L2_CID_DIGITAL_GAIN V4L2_CID_GAIN
#endif

/* Chip ID */
#define IMX258_REG_CHIP_ID	0x0016
#define IMX258_CHIP_ID		0x0258

#define IMX_REG_VALUE_08BIT	1
#define IMX_REG_VALUE_16BIT	2
#define IMX_REG_VALUE_24BIT	3

#define IMX_SHORT_MAX		16
#define I2C_MSG_LENGTH		0x2
#define I2C_RETRY_COUNT		5
#define IMX_8BIT		0x1
#define IMX_16BIT		0x2
#define IMX_BYTE_MAX		32

/* imx device structure */
struct imx_device {
	struct v4l2_subdev sd;
	struct media_pad pad;
	struct v4l2_mbus_framefmt format;
	struct camera_sensor_platform_data *platform_data;
	struct mutex mutex; /* serialize sensor's ioctl */
	int fmt_idx;
	int status;
	int streaming;
	int power;
	int run_mode;
	int vt_pix_clk_freq_mhz;
	int fps_index;
	u32 focus;
	u16 sensor_id;			/* Sensor id from registers */
	u16 i2c_id;			/* Sensor id from i2c_device_id */
	u16 coarse_itg;
	u16 fine_itg;
	u16 digital_gain;
	u16 gain;
	u16 pixels_per_line;
	u16 lines_per_frame;
	u8 targetfps;
	u8 fps;
	const struct imx_reg *regs;
	u8 res;
	u8 type;
	u8 sensor_revision;
	u8 *otp_data;
	struct imx_settings *mode_tables;
	struct imx_vcm *vcm_driver;
	struct imx_otp *otp_driver;
	const struct imx_resolution *curr_res_table;
	int entries_curr_table;
	const struct firmware *fw;
	struct imx_reg_addr *reg_addr;
	const struct imx_reg *param_hold;
	const struct imx_reg *param_update;

	/* used for h/b blank tuning */
	struct v4l2_ctrl_handler ctrl_handler;
	struct v4l2_ctrl *pixel_rate;
	struct v4l2_ctrl *h_blank;
	struct v4l2_ctrl *v_blank;
	struct v4l2_ctrl *link_freq;
	struct v4l2_ctrl *h_flip;
	struct v4l2_ctrl *v_flip;

	/* Test pattern control */
	struct v4l2_ctrl *tp_mode;
	struct v4l2_ctrl *tp_r;
	struct v4l2_ctrl *tp_gr;
	struct v4l2_ctrl *tp_gb;
	struct v4l2_ctrl *tp_b;
};

#define to_imx(_sd)	container_of(_sd, struct imx_device, sd)

static const struct v4l2_subdev_core_ops imx_core_ops = {
	//ToDo
};

static const struct v4l2_subdev_video_ops imx_video_ops = {
	//ToDo
};

static const struct v4l2_subdev_pad_ops imx_pad_ops = {
	//ToDo
};

static const struct v4l2_subdev_sensor_ops imx_sensor_ops = {
	//ToDo
};

static const struct v4l2_subdev_ops imx_ops = {
	.core = &imx_core_ops,
	.video = &imx_video_ops,
	.pad = &imx_pad_ops,
	.sensor = &imx_sensor_ops,
};

static int
imx_read_reg(struct i2c_client *client, u16 len, u16 reg, u16 *val)
{
	struct i2c_msg msg[2];
	u16 data[IMX_SHORT_MAX];
	int ret, i;
	int retry = 0;

	if (len > IMX_BYTE_MAX) {
		dev_err(&client->dev, "%s error, invalid data length\n",
			__func__);
		return -EINVAL;
	}

	do {
		memset(msg, 0, sizeof(msg));
		memset(data, 0, sizeof(data));

		msg[0].addr = client->addr;
		msg[0].flags = 0;
		msg[0].len = I2C_MSG_LENGTH;
		msg[0].buf = (u8 *)data;
		/* high byte goes first */
		data[0] = cpu_to_be16(reg);

		msg[1].addr = client->addr;
		msg[1].len = len;
		msg[1].flags = I2C_M_RD;
		msg[1].buf = (u8 *)data;

		ret = i2c_transfer(client->adapter, msg, 2);
		if (ret != 2) {
			dev_err(&client->dev,
			  "retrying i2c read from offset 0x%x error %d... %d\n",
			  reg, ret, retry);
			//msleep(20);
		}
	} while (ret != 2 && retry++ < I2C_RETRY_COUNT);

	if (ret != 2)
		return -EIO;

	/* high byte comes first */
	if (len == IMX_8BIT) {
		*val = (u8)data[0];
	} else {
		/* 16-bit access is default when len > 1 */
		for (i = 0; i < (len >> 1); i++)
			val[i] = be16_to_cpu(data[i]);
	}

	return 0;
}

static int __maybe_unused imx_suspend(struct device *dev)
{
	return 0;
}

static int __maybe_unused imx_resume(struct device *dev)
{
	return 0;
}

/* Verify chip ID */
static int imx_identify_module(struct imx_device *imx)
{
	struct i2c_client *client = v4l2_get_subdevdata(&imx->sd);
	int ret;
	u16 val;

	ret = imx_read_reg(client, IMX_16BIT,
			       IMX258_REG_CHIP_ID, &val);

	pr_info("[IMX] read chip_id = %x, IMX258_CHIP_ID = %x\n",
		val, IMX258_CHIP_ID);

	if (ret)
		return ret;

	if (val != IMX258_CHIP_ID) {
		dev_err(&client->dev, "[IMX] chip id mismatch: %x!=%x\n",
			IMX258_CHIP_ID, val);
		return -EIO;
	}

	return 0;
}

static int imx_probe(struct i2c_client *client,
			 const struct i2c_device_id *devid)
{
	struct imx_device *imx258;
	int ret;
	u32 val = 0;

	device_property_read_u32(&client->dev, "clock-frequency", &val);
	if (val != 19200000)
		return -EINVAL;

	imx258 = devm_kzalloc(&client->dev, sizeof(*imx258), GFP_KERNEL);
	if (!imx258)
		return -ENOMEM;

	v4l2_i2c_subdev_init(&(imx258->sd), client, &imx_ops);

	/* Check module identity */
	ret = imx_identify_module(imx258);
	if (ret) {
		dev_err(&client->dev, "failed to find sensor: %d\n", ret);
		return ret;
	}

	/* Initialize source pad */
	imx258->pad.flags = MEDIA_PAD_FL_SOURCE;
	ret = media_entity_init(&imx258->sd.entity, 1, &imx258->pad, 0);
	if (ret) {
		dev_err(&client->dev, "%s failed:%d\n", __func__, ret);
		goto error_handler_free;
	}

	ret = v4l2_async_register_subdev_sensor_common(&imx258->sd);
	if (ret < 0)
		goto error_media_entity;

	/*
	 * Device is already turned on by i2c-core with ACPI domain PM.
	 * Enable runtime PM and turn off the device.
	 */
	pm_runtime_get_noresume(&client->dev);
	pm_runtime_set_active(&client->dev);
	pm_runtime_enable(&client->dev);
	pm_runtime_put(&client->dev);

	pr_info("[IMX] %s done!\n", __func__);

	return 0;

error_media_entity:
	media_entity_cleanup(&imx258->sd.entity);

error_handler_free:
	dev_err(&client->dev, "%s failed:%d\n", __func__, ret);

	return ret;
}

static int imx_remove(struct i2c_client *client)
{
	return 0;
}

static const struct i2c_device_id imx_id_table[] = {
	{"imx258", 0},
	{},
};

MODULE_DEVICE_TABLE(i2c, imx_id_table);

static const struct dev_pm_ops imx_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(imx_suspend, imx_resume)
};

#ifdef CONFIG_ACPI
static const struct acpi_device_id imx_acpi_ids[] = {
	{"SONY258A"},
	{ /* sentinel */ }
};

MODULE_DEVICE_TABLE(acpi, imx_acpi_ids);
#endif

static struct i2c_driver imx_i2c_driver = {
	.driver = {
		.name = "imx258",
		.owner = THIS_MODULE,
		.pm = &imx_pm_ops,
		.acpi_match_table = ACPI_PTR(imx_acpi_ids),
	},
	.probe = imx_probe,
	.remove = imx_remove,
	.id_table = imx_id_table,
};

module_i2c_driver(imx_i2c_driver);

MODULE_DESCRIPTION("Sony IMX258 sensor driver");
MODULE_LICENSE("GPL v2");
