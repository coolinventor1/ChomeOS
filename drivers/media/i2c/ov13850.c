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

#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/pm_runtime.h>
#include <linux/regmap.h>
#include <linux/regulator/consumer.h>
#include <media/intel-acpi-camera.h>
#include <media/v4l2-device.h>
#include "ov13850.h"

/* Read registers upto 4 at a time */
int ov13850_read_reg(struct ov13850_sensor *sensor, u16 reg, u8 len, u32 *val)
{
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	int i, ret;
	unsigned int data;

	*val = 0;
	for (i = 0; i < len; i++) {
		ret = regmap_read(sensor->regmap, reg++, &data);
		if (ret) {
			dev_err_ratelimited(&client->dev,
				    "Failed to read reg 0x%4.4x. error = %d\n",
				    reg, ret);
			return ret;
		}
		*val |= data << ((len - 1 - i) * 8);
	}

	return 0;
}

/* Write registers upto 4 at a time */
int ov13850_write_reg(struct ov13850_sensor *sensor, u16 reg, u8 len, u32 val)
{
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	int i, ret;

	for (i = 0; i < len; i++) {
		ret = regmap_write(sensor->regmap, reg++,
				   val >> ((len - 1 - i) * 8));
		if (ret) {
			dev_err_ratelimited(&client->dev,
				"Failed to write reg 0x%4.4x. error = %d\n",
				reg, ret);
			return ret;
		}
	}

	return 0;
}

/* Write a list of registers */
int ov13850_write_regs(struct ov13850_sensor *sensor,
		       const struct ov13850_register_rep *regs, int len)
{
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	int i, ret;

	for (i = 0; i < len; i++) {
		ret = regmap_write(sensor->regmap, regs[i].address,
				   regs[i].val);
		if (ret) {
			dev_err_ratelimited(&client->dev,
				"Failed to write reg 0x%4.4x. error = %d\n",
				regs[i].address, ret);
			return ret;
		}
	}

	return 0;
}


/* Open sub-device */
static int ov13850_open(struct v4l2_subdev *sd, struct v4l2_subdev_fh *fh)
{
	struct ov13850_subdev *ssd = to_ov13850_subdev(sd);
	struct ov13850_sensor *sensor = ssd->sensor;
	u32 mbus_code = MEDIA_BUS_FMT_SBGGR10_1X10;
	unsigned int i;
	int rval = 0;

	mutex_lock(&sensor->mutex);

	/* Initialize try_fmt/crop/comp */
	for (i = 0; i < ssd->npads; i++) {
		struct v4l2_mbus_framefmt *try_fmt =
				v4l2_subdev_get_try_format(sd, fh->pad, i);
		struct v4l2_rect *try_crop =
				v4l2_subdev_get_try_crop(sd, fh->pad, i);
		struct v4l2_rect *try_comp;

		try_fmt->width = OV13850_LIMIT_X_ADDR_MAX;
		try_fmt->height = OV13850_LIMIT_Y_ADDR_MAX;
		try_fmt->code = mbus_code;

		try_crop->top = 0;
		try_crop->left = 0;
		try_crop->width = try_fmt->width;
		try_crop->height = try_fmt->height;

		if (ssd != &sensor->pixel_array)
			continue;

		/* Pixel array has compose */
		try_comp = v4l2_subdev_get_try_compose(sd, fh->pad, i);
		*try_comp = *try_crop;
	}

	mutex_unlock(&sensor->mutex);

	return rval;
}

static const struct v4l2_subdev_ops ov13850_ops;
static const struct media_entity_operations ov13850_entity_ops;
static const struct v4l2_subdev_internal_ops ov13850_internal_ops;

static int ov13850_init_subdev(struct ov13850_subdev *sd,
			       struct ov13850_sensor *sensor, int npads,
			       char *name)
{
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	int rval;

	if (sd != sensor->src)
		v4l2_subdev_init(&sd->sd, &ov13850_ops);

	sd->sensor = sensor;
	sd->npads = npads;

	/* Source pad 1 is for binner */
	if (sd != &sensor->pixel_array)
		sd->source_pad = 1;

	snprintf(sd->sd.name, sizeof(sd->sd.name), "%s %d-%4.4x",
		 name, i2c_adapter_id(client->adapter), client->addr);

	sd->sink_fmt.width = OV13850_LIMIT_X_ADDR_MAX;
	sd->sink_fmt.height = OV13850_LIMIT_Y_ADDR_MAX;
	sd->compose.width = sd->sink_fmt.width;
	sd->compose.height = sd->sink_fmt.height;
	sd->crop[sd->source_pad] = sd->compose;
	sd->pads[sd->source_pad].flags = MEDIA_PAD_FL_SOURCE;
	if (sd != &sensor->pixel_array) {
		sd->crop[sd->sink_pad] = sd->compose;
		sd->pads[sd->sink_pad].flags = MEDIA_PAD_FL_SINK;
	}

	sd->sd.entity.ops = &ov13850_entity_ops;

	/* If binner is already registered, nothing to do */
	if (sd == sensor->src)
		return 0;

	sd->sd.flags |= V4L2_SUBDEV_FL_HAS_DEVNODE;
	sd->sd.internal_ops = &ov13850_internal_ops;
	sd->sd.owner = THIS_MODULE;
	v4l2_set_subdevdata(&sd->sd, client);

#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	rval = media_entity_init(&sd->sd.entity, sd->npads, sd->pads, 0);
#else
	rval = media_entity_pads_init(&sd->sd.entity, sd->npads, sd->pads);
#endif
	if (rval) {
		dev_err(&client->dev, "%s failed\n", __func__);
		return rval;
	}

	/* Register pixel array sub-device */
	rval = v4l2_device_register_subdev(sensor->src->sd.v4l2_dev, &sd->sd);
	if (rval) {
		dev_err(&client->dev, "v4l2_device_register_subdev failed\n");
		return rval;
	}

	return 0;
}

static int ov13850_init_subdevs(struct v4l2_subdev *subdev)
{
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	int rval = 0;

	rval = ov13850_init_subdev(&sensor->binner, sensor, 2,
				   "ov13850 binner");
	if (rval)
		return rval;
	rval = ov13850_init_subdev(&sensor->pixel_array, sensor, 1,
				   "ov13850 pixel array");
	if (rval)
		return rval;

#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	rval = media_entity_create_link(&sensor->pixel_array.sd.entity,
					sensor->pixel_array.source_pad,
					&sensor->binner.sd.entity,
					sensor->binner.sink_pad,
					MEDIA_LNK_FL_ENABLED |
					MEDIA_LNK_FL_IMMUTABLE);
#else
	rval = media_create_pad_link(&sensor->pixel_array.sd.entity,
				     sensor->pixel_array.source_pad,
				     &sensor->binner.sd.entity,
				     sensor->binner.sink_pad,
				     MEDIA_LNK_FL_ENABLED |
				     MEDIA_LNK_FL_IMMUTABLE);
#endif
	if (rval) {
		dev_err(&client->dev, "%s failed (%d)\n", __func__, rval);
		return rval;
	}

	return rval;
}

/* v4l2 controls */

/*
 * Get the data format index from the configuration definition data
 */
static int __ov13850_get_data_fmt_index(struct ov13850_sensor *sensor, u32 code)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(ov13850_ov13850_csi_data_fmt); i++) {
		if (ov13850_ov13850_csi_data_fmt[i].code == code)
			return i;
	}

	return -EINVAL;
}

/* Flip control - Default should return GRBG */
static int ov13850_update_flip_ctrl(struct ov13850_sensor *sensor,
				    struct v4l2_ctrl *ctrl)
{
	u8 bpp = ov13850_ov13850_csi_data_fmt[sensor->fmt_index].bits_per_pixel;
	int i, ret = 0;
	u8 pixel_order;
	u32 val;

	ret = ov13850_read_reg(sensor, OV13850_REG_FLIP_CTRL,
			       OV13850_REG_LEN_16BIT, &val);
	if (ret)
		return ret;

	if (ctrl->id == V4L2_CID_VFLIP) {
		val &= ~OV13850_REG_FLIP_V_MASK;
		val |= ctrl->val ? OV13850_FLIP_H_ENABLE :
							OV13850_FLIP_H_DISABLE;
	} else {
		val &= ~OV13850_REG_FLIP_H_MASK;
		val |= ctrl->val ? OV13850_FLIP_V_ENABLE :
							OV13850_FLIP_V_DISABLE;
	}

	/* bayer order is always same */
	pixel_order = OV13850_PIXEL_ORDER_GRBG;

	for (i = 0; i < ARRAY_SIZE(ov13850_ov13850_csi_data_fmt); i++) {
		struct ov13850_csi_data_fmt *f =
		    &ov13850_ov13850_csi_data_fmt[i];

		if (f->pixel_order == pixel_order && f->bits_per_pixel == bpp) {
			sensor->fmt_index = i;
			break;
		}
	}

	return ov13850_write_reg(sensor, OV13850_REG_FLIP_CTRL,
				 OV13850_REG_LEN_16BIT, val);
}

/* Searches for register address and gets it's configured value */
static int ov13850_get_pll_config_data(struct ov13850_sensor *sensor,
				       u32 reg_addr, u32 *value)
{
	int ret = -EINVAL;
	u32 i = 0;
	u32 pll_i = sensor->pll_index;

	while (i < ov13850_pll_config[pll_i].pll_regs_items) {
		if (ov13850_pll_config[pll_i].pll_regs[i].address == reg_addr) {
			*value = ov13850_pll_config[pll_i].pll_regs[i].val;
			ret = 0;
			break;
		}
		i++;
	}
	return ret;
}

/* Calculate MIPI-CSI interface pixel rate */
static int ov13850_get_pixel_rate(struct ov13850_sensor *sensor,
				  s32 *pixel_rate)
{
	int ret;
	u32 data_rate = 2;	/* Bits per clock per lane */
	u32 mipi_lanes;
	u32 bits_per_pixel;
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);

	/* Get MIPI lanes */
	ret = ov13850_get_pll_config_data(sensor, OV13850_REG_MIPI_SC_CTRL0,
					  &mipi_lanes);
	if (ret) {
		dev_err(&client->dev,
			"Unknown register:%x\n", OV13850_REG_MIPI_SC_CTRL0);
		goto err_ret;
	}
	mipi_lanes = (mipi_lanes & 0xF0) >> 4;

	/* Get bits per pixels */
	ret = ov13850_get_pll_config_data(sensor, OV13850_REG_MIPI_SC,
					  &bits_per_pixel);
	if (ret) {
		dev_err(&client->dev,
			"Unknown register:%x\n", OV13850_REG_MIPI_SC);
		goto err_ret;
	}
	bits_per_pixel &= 0x03;
	if (bits_per_pixel == 3) {
		dev_err_ratelimited(&client->dev,
				    "Detected invalid bits per pixel config");
		ret = -EINVAL;
		goto err_ret;
	}
	bits_per_pixel = 8 + (bits_per_pixel * 2);

	*pixel_rate = (ov13850_op_sys_clock[sensor->pll_index] *
		       (u64)data_rate * (u64)mipi_lanes) / bits_per_pixel;
err_ret:
	return ret;
}

static int ov13850_g_volatile_ctrl(struct v4l2_ctrl *ctrl)
{
	int ret = -1;
	struct ov13850_sensor *sensor = container_of(ctrl->handler,
			   struct ov13850_subdev, ctrl_handler)->sensor;
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);

	switch (ctrl->id) {
	case V4L2_CID_LINK_FREQ:
		ctrl->val = sensor->pll_index;
		ret = 0;
		break;
	case V4L2_CID_PIXEL_RATE:
		ret = ov13850_get_pixel_rate(sensor, &ctrl->val);
		break;
	default:
		dev_info(&client->dev, "unknown control 0x%x\n", ctrl->id);
		ret = -EINVAL;
	}

	dev_dbg(&client->dev, "%s id:0x%x val:0x%x\n", __func__, ctrl->id,
		ctrl->val);
	return ret;
}

static int ov13850_apply_gain_exposure(struct ov13850_sensor *sensor)
{
	int rval = 0;
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);

	sensor->exp_ready = false;
	sensor->gain_ready = false;
	rval = ov13850_write_regs(sensor,
				ov13850_groupon_regs,
				ARRAY_SIZE(ov13850_groupon_regs));
	if (rval) {
		dev_err(&client->dev, "%s failed to set group on\n", __func__);
		return rval;
	}
	rval = ov13850_write_regs(sensor,
				sensor->ov13850_exposure_regs,
				ARRAY_SIZE(sensor->ov13850_exposure_regs));
	if (rval) {
		dev_err(&client->dev, "%s failed to set exposure\n", __func__);
		return rval;
	}
	rval = ov13850_write_regs(sensor,
				sensor->ov13850_gain_regs,
				ARRAY_SIZE(sensor->ov13850_gain_regs));
	if (rval) {
		dev_err(&client->dev, "%s failed to set gain\n", __func__);
		return rval;
	}
	rval = ov13850_write_regs(sensor,
				ov13850_groupoff_regs,
				ARRAY_SIZE(ov13850_groupoff_regs));
	if (rval) {
		dev_err(&client->dev, "%s failed to set group off\n", __func__);
		return rval;
	}

	return 0;
}

static int ov13850_set_exposure(struct ov13850_sensor *sensor, u32 exp_time)
{
	sensor->exp_ready = true;
	sensor->ov13850_exposure_regs[0].address = OV13850_REG_EXPOSURE;
	sensor->ov13850_exposure_regs[0].val = (exp_time >> 12) & 0x0f;
	sensor->ov13850_exposure_regs[1].address = OV13850_REG_EXPOSURE + 1;
	sensor->ov13850_exposure_regs[1].val = (exp_time >> 4) & 0xff;
	sensor->ov13850_exposure_regs[2].address = OV13850_REG_EXPOSURE + 2;
	sensor->ov13850_exposure_regs[2].val = (exp_time << 4) & 0xf0;

	if (sensor->gain_ready)
		return ov13850_apply_gain_exposure(sensor);

	return 0;
}

static int ov13850_set_gain(struct ov13850_sensor *sensor, u32 gain)
{
	sensor->gain_ready = true;
	sensor->ov13850_gain_regs[0].address = OV13850_REG_ANALOG_GAIN;
	sensor->ov13850_gain_regs[0].val = (gain >> 8) & 0x07;
	sensor->ov13850_gain_regs[1].address = OV13850_REG_ANALOG_GAIN + 1;
	sensor->ov13850_gain_regs[1].val = gain & 0xff;

	if (sensor->exp_ready)
		return ov13850_apply_gain_exposure(sensor);

	return 0;
}

/* Initialize control handlers */
static int ov13850_set_ctrl(struct v4l2_ctrl *ctrl)
{
	struct ov13850_sensor *sensor = container_of(ctrl->handler,
				struct ov13850_subdev, ctrl_handler)->sensor;
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	u32 val = ctrl->val;
	u16 reg;

	dev_dbg(&client->dev, "%s id:0x%x val:0x%x\n", __func__, ctrl->id,
		ctrl->val);

	/* control values will be applied when power is up */
	if (sensor->power_count == 0)
		return 0;

	switch (ctrl->id) {
	case V4L2_CID_VBLANK:
		reg = OV13850_REG_VBLANK;
		val += sensor->pixel_array.crop[OV13850_PA_PAD_SRC].height;
		break;
	case V4L2_CID_HBLANK:
		reg = OV13850_REG_HBLANK;
		val += sensor->pixel_array.crop[OV13850_PA_PAD_SRC].width;
		break;
	case V4L2_CID_ANALOGUE_GAIN:
		return ov13850_set_gain(sensor, val);
	case V4L2_CID_EXPOSURE:
		return ov13850_set_exposure(sensor, val);
	case V4L2_CID_HFLIP:
	case V4L2_CID_VFLIP:
		return ov13850_update_flip_ctrl(sensor, ctrl);
	case V4L2_CID_LINK_FREQ:
		if (ctrl->val <= OV13850_MAX_LINK_FREQ_INDEX) {
			sensor->pll_index = ctrl->val;
			return 0;
		} else
			return -EINVAL;
	case V4L2_CID_PIXEL_RATE:
		return 0;
	default:
		dev_info(&client->dev, "unknown control 0x%x\n", ctrl->id);
		return 0;
	};

	return ov13850_write_reg(sensor, reg, OV13850_REG_LEN_16BIT, val);
}

static const struct v4l2_ctrl_ops ov13850_ctrl_ops = {
	.g_volatile_ctrl = ov13850_g_volatile_ctrl,
	.s_ctrl = ov13850_set_ctrl,
};

/* Initialize control handlers */
static int ov13850_init_controls(struct ov13850_sensor *sensor)
{
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	int rval;

	rval = v4l2_ctrl_handler_init(&sensor->src->ctrl_handler,
				      OV13850_BINNER_CTRL_NR);
	if (rval)
		return rval;
	sensor->src->ctrl_handler.lock = &sensor->mutex;

	rval = v4l2_ctrl_handler_init(&sensor->pixel_array.ctrl_handler,
				      OV13850_PIXELARRAY_CTRL_NR);
	if (rval)
		goto free_src;
	sensor->pixel_array.ctrl_handler.lock = &sensor->mutex;

	/* Set default PLL index */
	sensor->pll_index = 0;
	/* init binner / "src" controls */
	sensor->pixel_rate_pa = v4l2_ctrl_new_std(&sensor->binner.ctrl_handler,
			  &ov13850_ctrl_ops, V4L2_CID_PIXEL_RATE, 0, INT_MAX, 1,
			  ov13850_pll_config[sensor->pll_index].pixel_rate_pa);

	sensor->link_freq = v4l2_ctrl_new_int_menu(&sensor->binner.ctrl_handler,
						   &ov13850_ctrl_ops,
						   V4L2_CID_LINK_FREQ, 1,
						   sensor->pll_index,
						   ov13850_op_sys_clock);

	if (sensor->binner.ctrl_handler.error) {
		rval = sensor->binner.ctrl_handler.error;
		dev_err(&client->dev, "%s binner control init failed (%d)\n",
			__func__, rval);
		goto error;
	}
	sensor->link_freq->flags |= V4L2_CTRL_FLAG_VOLATILE;

	/* init pixel array controls */
	sensor->pixel_rate_csi =
	    v4l2_ctrl_new_std(&sensor->pixel_array.ctrl_handler,
			&ov13850_ctrl_ops, V4L2_CID_PIXEL_RATE, 0, INT_MAX, 1,
			ov13850_pll_config[sensor->pll_index].pixel_rate_csi);

	v4l2_ctrl_new_std(&sensor->pixel_array.ctrl_handler,
			  &ov13850_ctrl_ops, V4L2_CID_ANALOGUE_GAIN,
			  0, 224, 1, 0);

	v4l2_ctrl_new_std(&sensor->pixel_array.ctrl_handler,
			  &ov13850_ctrl_ops, V4L2_CID_EXPOSURE,
			  0, 65500, 1, 4500);

	v4l2_ctrl_new_std(&sensor->pixel_array.ctrl_handler,
			  &ov13850_ctrl_ops, V4L2_CID_HFLIP, 0, 1, 1, 0);

	v4l2_ctrl_new_std(&sensor->pixel_array.ctrl_handler,
			  &ov13850_ctrl_ops, V4L2_CID_VFLIP, 0, 1, 1, 0);

	sensor->vblank = v4l2_ctrl_new_std(&sensor->pixel_array.ctrl_handler,
					   &ov13850_ctrl_ops, V4L2_CID_VBLANK,
					   OV13850_LIMIT_FLL_MIN, 65535, 1,
					   OV13850_LIMIT_FLL_MIN);

	sensor->hblank = v4l2_ctrl_new_std(&sensor->pixel_array.ctrl_handler,
					   &ov13850_ctrl_ops, V4L2_CID_HBLANK,
					   OV13850_LIMIT_LLP_MIN, 65520, 1,
					   OV13850_LIMIT_LLP_MIN);

	if (sensor->pixel_array.ctrl_handler.error) {
		rval = sensor->pixel_array.ctrl_handler.error;
		dev_err(&client->dev, "%s pa control init failed (%d)\n",
			__func__, rval);
		goto error;
	}

	sensor->pixel_array.sd.ctrl_handler = &sensor->pixel_array.ctrl_handler;

	sensor->src->sd.ctrl_handler = &sensor->src->ctrl_handler;

	return rval;
error:
	v4l2_ctrl_handler_free(&sensor->pixel_array.ctrl_handler);
free_src:
	v4l2_ctrl_handler_free(&sensor->src->ctrl_handler);

	return rval;
}

static unsigned int __ov13850_get_mode_min_llp(struct ov13850_sensor *sensor)
{
	const struct ov13850_mode_rep *mode = sensor->current_mode;
	unsigned int min_llp;

	if (mode->min_llp)
		min_llp = mode->min_llp; /* mode specific limit */
	else
		min_llp = OV13850_LIMIT_LLP_MIN; /* sensor limit */

	return min_llp;
}

static unsigned  int __ov13850_get_mode_max_llp(struct ov13850_sensor *sensor)
{
	const struct ov13850_mode_rep *mode = sensor->current_mode;
	unsigned int max_llp;

	if (mode->max_llp)
		max_llp = mode->max_llp; /* mode specific limit */
	else
		max_llp = OV13850_LIMIT_LLP_MAX; /* sensor limit */

	return max_llp;
}

static unsigned int __ov13850_get_mode_min_fll(struct ov13850_sensor *sensor)
{
	const struct ov13850_mode_rep *mode = sensor->current_mode;
	unsigned int min_fll;

	if (mode->min_fll)
		min_fll = mode->min_fll; /* mode specific limit */
	else
		min_fll = OV13850_LIMIT_FLL_MIN; /* sensor limit */

	return min_fll;
}

static unsigned int __ov13850_get_mode_max_fll(struct ov13850_sensor *sensor)
{
	const struct ov13850_mode_rep *mode = sensor->current_mode;
	unsigned int max_fll;

	if (mode->max_fll)
		max_fll = mode->max_fll; /* mode specific limit */
	else
		max_fll = OV13850_LIMIT_FLL_MAX; /* sensor limit */

	return max_fll;
}

static void ov13850_update_frame_blanking(struct ov13850_sensor *sensor)
{
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);

	unsigned int width = sensor->pixel_array.crop[OV13850_PA_PAD_SRC].width;
	unsigned int height =
		sensor->pixel_array.crop[OV13850_PA_PAD_SRC].height;
	unsigned int min_llp, max_llp, min_fll, max_fll;

	if (sensor->hblank) {
		min_llp = __ov13850_get_mode_min_llp(sensor);
		max_llp = __ov13850_get_mode_max_llp(sensor);

		sensor->hblank->minimum = min_llp - width;
		sensor->hblank->maximum = max_llp - width;
		sensor->hblank->default_value = sensor->hblank->minimum;
		dev_dbg(&client->dev, "%s hblank val:%d\n", __func__,
			sensor->hblank->val);
	}

	if (sensor->vblank) {
		min_fll = __ov13850_get_mode_min_fll(sensor);
		max_fll = __ov13850_get_mode_max_fll(sensor);

		sensor->vblank->minimum = min_fll - height;
		sensor->vblank->maximum = max_fll - height;
		sensor->vblank->default_value = sensor->vblank->minimum;
		dev_dbg(&client->dev, "%s vblank:%d\n", __func__,
			sensor->vblank->val);
	}
}

static int __ov13850_get_format(struct v4l2_subdev *subdev,
				struct v4l2_subdev_pad_config *cfg,
				struct v4l2_subdev_format *fmt)
{
	struct ov13850_subdev *ssd = to_ov13850_subdev(subdev);
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	struct v4l2_rect *r;

	if (fmt->which == V4L2_SUBDEV_FORMAT_TRY) {
		fmt->format =
		    *v4l2_subdev_get_try_format(subdev, cfg, fmt->pad);
		return 0;
	}

	if (fmt->pad == ssd->source_pad)
		r = &ssd->crop[ssd->source_pad];
	else
		r = &ssd->sink_fmt;

	fmt->format.width = r->width;
	fmt->format.height = r->height;
	fmt->format.code = ov13850_ov13850_csi_data_fmt[sensor->fmt_index].code;
	fmt->format.field =
		(ssd->field == V4L2_FIELD_ANY) ? V4L2_FIELD_NONE : ssd->field;

	return 0;
}

static int ov13850_enum_mbus_code(struct v4l2_subdev *subdev,
				  struct v4l2_subdev_pad_config *cfg,
				  struct v4l2_subdev_mbus_code_enum *code)
{
	if (code->index >= ARRAY_SIZE(ov13850_ov13850_csi_data_fmt))
		return -EINVAL;

	code->code = ov13850_ov13850_csi_data_fmt[code->index].code;

	return 0;
}

static int ov13850_enum_frame_size(struct v4l2_subdev *sd,
				   struct v4l2_subdev_pad_config *cfg,
				   struct v4l2_subdev_frame_size_enum *fse)
{
	struct ov13850_sensor *sensor = to_ov13850_sensor(sd);

	if (fse->index >= sensor->modes_items)
		return -EINVAL;

	fse->min_width = sensor->modes[fse->index].width;
	fse->max_width = fse->min_width;
	fse->min_height = sensor->modes[fse->index].height;
	fse->max_height = fse->min_height;

	return 0;
}

static int ov13850_get_format(struct v4l2_subdev *subdev,
			      struct v4l2_subdev_pad_config *cfg,
			      struct v4l2_subdev_format *fmt)
{
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	int rval;

	mutex_lock(&sensor->mutex);
	rval = __ov13850_get_format(subdev, cfg, fmt);
	mutex_unlock(&sensor->mutex);

	return rval;
}

static int __ov13850_sel_supported(struct v4l2_subdev *subdev,
				   struct v4l2_subdev_selection *sel)
{
	struct ov13850_subdev *ssd = to_ov13850_subdev(subdev);
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);

	if (ssd == &sensor->pixel_array && sel->pad == OV13850_PA_PAD_SRC) {
		switch (sel->target) {
		case V4L2_SEL_TGT_NATIVE_SIZE:
		case V4L2_SEL_TGT_CROP:
		case V4L2_SEL_TGT_CROP_BOUNDS:
			return 0;
		}
	}
	if (ssd == &sensor->binner) {
		switch (sel->target) {
		case V4L2_SEL_TGT_COMPOSE:
		case V4L2_SEL_TGT_COMPOSE_BOUNDS:
			if (sel->pad == OV13850_PAD_SINK)
				return 0;
		}
	}
	return -EINVAL;
}

static void ov13850_get_crop_compose(struct v4l2_subdev *subdev,
				     struct v4l2_subdev_pad_config *cfg,
				     struct v4l2_rect **crops,
				     struct v4l2_rect **comps, int which)
{
	struct ov13850_subdev *ssd = to_ov13850_subdev(subdev);
	unsigned int i;

	/* Currently we support only 2 pads */
	WARN_ON(subdev->entity.num_pads > OV13850_PADS);

	if (which == V4L2_SUBDEV_FORMAT_ACTIVE) {
		if (crops)
			for (i = 0; i < subdev->entity.num_pads; i++)
				crops[i] = &ssd->crop[i];
		if (comps)
			*comps = &ssd->compose;
	} else {
		if (crops) {
			for (i = 0; i < subdev->entity.num_pads; i++) {
				crops[i] = v4l2_subdev_get_try_crop(subdev,
								    cfg, i);
				WARN_ON(!crops[i]);
			}
		}
		if (comps) {
			*comps = v4l2_subdev_get_try_compose(subdev, cfg,
							     OV13850_PAD_SINK);
			WARN_ON(!*comps);
		}
	}
}

static int ov13850_get_selection(struct v4l2_subdev *subdev,
				 struct v4l2_subdev_pad_config *cfg,
				 struct v4l2_subdev_selection *sel)
{
	struct ov13850_subdev *ssd = to_ov13850_subdev(subdev);
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	struct v4l2_rect *comp, *crops[OV13850_PADS];
	struct v4l2_rect sink_fmt;
	int ret;

	ret = __ov13850_sel_supported(subdev, sel);
	if (ret)
		return ret;

	ov13850_get_crop_compose(subdev, cfg, crops, &comp, sel->which);

	if (sel->which == V4L2_SUBDEV_FORMAT_ACTIVE) {
		sink_fmt = ssd->sink_fmt;
	} else {
		struct v4l2_mbus_framefmt *fmt =
		    v4l2_subdev_get_try_format(subdev, cfg, ssd->sink_pad);
		sink_fmt.left = 0;
		sink_fmt.top = 0;
		sink_fmt.width = fmt->width;
		sink_fmt.height = fmt->height;
	}

	switch (sel->target) {
	case V4L2_SEL_TGT_CROP_BOUNDS:
	case V4L2_SEL_TGT_NATIVE_SIZE:
		if (ssd == &sensor->pixel_array) {
			sel->r.left = 0;
			sel->r.top = 0;
			sel->r.width = OV13850_LIMIT_X_ADDR_MAX;
			sel->r.height = OV13850_LIMIT_Y_ADDR_MAX;
		} else if (sel->pad == ssd->sink_pad) {
			sel->r = sink_fmt;
		} else {
			sel->r = *comp;
		}
		break;
	case V4L2_SEL_TGT_CROP:
	case V4L2_SEL_TGT_COMPOSE_BOUNDS:
		sel->r = *crops[sel->pad];
		break;
	case V4L2_SEL_TGT_COMPOSE:
		sel->r = *comp;
		break;
	}
	return 0;
}

static void ov13850_propagate(struct v4l2_subdev *subdev,
			      struct v4l2_subdev_pad_config *cfg, int which,
			      int target)
{
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	struct ov13850_subdev *ssd = to_ov13850_subdev(subdev);
	struct v4l2_rect *comp, *crops[OV13850_PADS];

	ov13850_get_crop_compose(subdev, cfg, crops, &comp, which);

	switch (target) {
	case V4L2_SEL_TGT_CROP:
		comp->width = crops[OV13850_PAD_SINK]->width;
		comp->height = crops[OV13850_PAD_SINK]->height;
		if (which == V4L2_SUBDEV_FORMAT_ACTIVE) {
			if (ssd == &sensor->binner) {
				sensor->binning_horizontal = 1;
				sensor->binning_vertical = 1;
			}
		}
		/* Fall through */
	case V4L2_SEL_TGT_COMPOSE:
		*crops[OV13850_PAD_SRC] = *comp;
		break;
	default:
		WARN_ON(1);
	}
}

static int ov13850_set_compose(struct v4l2_subdev *subdev,
			       struct v4l2_subdev_pad_config *cfg,
			       struct v4l2_subdev_selection *sel)
{
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	struct ov13850_subdev *ssd = to_ov13850_subdev(subdev);
	struct v4l2_rect *comp, *crops[OV13850_PADS];

	ov13850_get_crop_compose(subdev, cfg, crops, &comp, sel->which);

	sel->r.top = 0;
	sel->r.left = 0;

	if (ssd == &sensor->binner) {
		sensor->binning_horizontal = crops[OV13850_PAD_SINK]->width /
						sel->r.width;
		sensor->binning_vertical = crops[OV13850_PAD_SINK]->height /
						sel->r.height;
	}

	*comp = sel->r;

	ov13850_propagate(subdev, cfg, sel->which, V4L2_SEL_TGT_COMPOSE);

	if (sel->which == V4L2_SUBDEV_FORMAT_ACTIVE)
		ov13850_update_current_mode(sensor);

	return 0;
}

static int ov13850_set_crop(struct v4l2_subdev *subdev,
			    struct v4l2_subdev_pad_config *cfg,
			    struct v4l2_subdev_selection *sel)
{
	struct ov13850_subdev *ssd = to_ov13850_subdev(subdev);
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	struct v4l2_rect *src_size, *crops[OV13850_PADS];
	struct v4l2_rect _r;

	ov13850_get_crop_compose(subdev, cfg, crops, NULL, sel->which);

	if (sel->which == V4L2_SUBDEV_FORMAT_ACTIVE) {
		if (sel->pad == ssd->sink_pad)
			src_size = &ssd->sink_fmt;
		else
			src_size = &ssd->compose;
	} else {
		if (sel->pad == ssd->sink_pad) {
			_r.left = 0;
			_r.top = 0;
			_r.width = v4l2_subdev_get_try_format(subdev, cfg,
							sel->pad)->width;
			_r.height = v4l2_subdev_get_try_format(subdev, cfg,
							sel->pad)->height;
			src_size = &_r;
		} else {
			src_size =
			    v4l2_subdev_get_try_compose(subdev, cfg,
							ssd->sink_pad);
		}
	}

	if (ssd == sensor->src && sel->pad == OV13850_PAD_SRC) {
		sel->r.left = 0;
		sel->r.top = 0;
	}

	sel->r.width = min(sel->r.width, src_size->width);
	sel->r.height = min(sel->r.height, src_size->height);

	sel->r.left = min_t(s32, sel->r.left, src_size->width - sel->r.width);
	sel->r.top = min_t(s32, sel->r.top, src_size->height - sel->r.height);

	*crops[sel->pad] = sel->r;

	if (ssd != &sensor->pixel_array && sel->pad == OV13850_PAD_SINK)
		ov13850_propagate(subdev, cfg, sel->which, V4L2_SEL_TGT_CROP);

	return 0;
}

static int ov13850_set_format(struct v4l2_subdev *subdev,
			      struct v4l2_subdev_pad_config *cfg,
			      struct v4l2_subdev_format *fmt)
{
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	struct ov13850_subdev *ssd = to_ov13850_subdev(subdev);
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	struct v4l2_rect *crops[OV13850_PADS];

	dev_dbg(&client->dev, "%s sd_name: %s pad: %d w: %d, h: %d code: 0x%x",
		__func__, ssd->sd.name, fmt->pad,
		fmt->format.width, fmt->format.height, fmt->format.code);

	mutex_lock(&sensor->mutex);

	fmt->format.field = V4L2_FIELD_NONE;
	ssd->field = fmt->format.field;

	if (fmt->pad == ssd->source_pad) {
		u32 code = fmt->format.code;
		int rval = __ov13850_get_format(subdev, cfg, fmt);

		if (!rval && subdev == &sensor->src->sd) {
			/* Check if this code is supported, if yes get index */
			int idx = __ov13850_get_data_fmt_index(sensor, code);

			if (idx < 0) {
				dev_err(&client->dev, "%s invalid format\n",
					__func__);
				mutex_unlock(&sensor->mutex);
				return -EINVAL;
			}

			sensor->fmt_index = idx;
			/* TODO! validate PLL? */
		}
		mutex_unlock(&sensor->mutex);
		return rval;
	}

	fmt->format.width = clamp_t(uint32_t, fmt->format.width,
				OV13850_LIMIT_X_ADDR_MIN,
				OV13850_LIMIT_X_ADDR_MAX);
	fmt->format.height = clamp_t(uint32_t, fmt->format.height,
				OV13850_LIMIT_Y_ADDR_MIN,
				OV13850_LIMIT_Y_ADDR_MAX);

	ov13850_get_crop_compose(subdev, cfg, crops, NULL, fmt->which);

	crops[ssd->sink_pad]->left = 0;
	crops[ssd->sink_pad]->top = 0;
	crops[ssd->sink_pad]->width = fmt->format.width;
	crops[ssd->sink_pad]->height = fmt->format.height;
	if (fmt->which == V4L2_SUBDEV_FORMAT_ACTIVE)
		ssd->sink_fmt = *crops[ssd->sink_pad];

	ov13850_propagate(subdev, cfg, fmt->which, V4L2_SEL_TGT_CROP);

	ov13850_update_current_mode(sensor);

	mutex_unlock(&sensor->mutex);

	return 0;
}

static int ov13850_set_selection(struct v4l2_subdev *subdev,
				 struct v4l2_subdev_pad_config *cfg,
				 struct v4l2_subdev_selection *sel)
{
	struct ov13850_subdev *ssd = to_ov13850_subdev(subdev);
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	int ret;

	dev_dbg(&client->dev, "%s sd_name: %s sel w: %d, h: %d target: %d",
		__func__, ssd->sd.name, sel->r.width,
		sel->r.height, sel->target);

	ret = __ov13850_sel_supported(subdev, sel);
	if (ret) {
		dev_dbg(&client->dev,
			"%s sd_name: %s w: %d, h: %d target: %d not supported",
			__func__, ssd->sd.name, sel->r.width,
			sel->r.height, sel->target);
		return ret;
	}

	mutex_lock(&sensor->mutex);

	sel->r.width = max_t(unsigned int,
			     OV13850_LIMIT_X_ADDR_MIN, sel->r.width);
	sel->r.height = max_t(unsigned int,
			      OV13850_LIMIT_Y_ADDR_MIN, sel->r.height);
	switch (sel->target) {
	case V4L2_SEL_TGT_CROP:
		ret = ov13850_set_crop(subdev, cfg, sel);
		break;
	case V4L2_SEL_TGT_COMPOSE:
		ret = ov13850_set_compose(subdev, cfg, sel);
		break;
	default:
		ret = -EINVAL;
	}

	ov13850_update_current_mode(sensor);

	mutex_unlock(&sensor->mutex);
	return ret;
}

static int ov13850_get_skip_frames(struct v4l2_subdev *subdev, u32 *frames)
{
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);

	mutex_lock(&sensor->mutex);
	*frames = sensor->current_mode->skip_frames;
	mutex_unlock(&sensor->mutex);
	return 0;
}

static int ov13850_start_streaming(struct ov13850_sensor *sensor)
{
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	const struct ov13850_csi_data_fmt *fmt;
	int rval;

	dev_dbg(&client->dev, "%s start streaming pll_idx: %d fmt_idx: %d\n",
		__func__, sensor->pll_index, sensor->fmt_index);

	fmt = &ov13850_ov13850_csi_data_fmt[sensor->fmt_index];

	ov13850_update_current_mode(sensor);

	rval = ov13850_write_regs(sensor, fmt->regs, fmt->regs_items);
	if (rval) {
		dev_err(&client->dev, "%s failed to set format\n", __func__);
		return rval;
	}

	rval = ov13850_write_regs(sensor,
			ov13850_pll_config[sensor->pll_index].pll_regs,
			ov13850_pll_config[sensor->pll_index].pll_regs_items);
	if (rval) {
		dev_err(&client->dev, "%s failed to set plls\n", __func__);
		return rval;
	}

	/* Write mode list */
	rval = ov13850_write_regs(sensor,
				  sensor->current_mode->mode_regs,
				  sensor->current_mode->mode_regs_items);
	if (rval) {
		dev_err(&client->dev, "%s failed to set mode\n", __func__);
		return rval;
	}

	/* Write stream on list */
	rval = ov13850_write_regs(sensor, ov13850_streamon_regs,
				  ARRAY_SIZE(ov13850_streamon_regs));
	if (rval) {
		dev_err(&client->dev, "%s failed to set stream\n", __func__);
		return rval;
	}

	return 0;
}

static int ov13850_stop_streaming(struct ov13850_sensor *sensor)
{
	return ov13850_write_regs(sensor, ov13850_streamoff_regs,
				  ARRAY_SIZE(ov13850_streamoff_regs));
}

static int ov13850_set_power(struct v4l2_subdev *subdev, int on);

static int ov13850_set_stream(struct v4l2_subdev *subdev, int enable)
{
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	int rval = 0;

	if (enable) {
		rval = ov13850_set_power(subdev, enable);
		if (rval)
			return rval;
	}

	mutex_lock(&sensor->mutex);

	if (sensor->streaming == enable)
		goto out;

	if (enable) {
		rval = ov13850_start_streaming(sensor);
		if (!rval)
			sensor->streaming = 1;
	} else {
		rval = ov13850_stop_streaming(sensor);
		sensor->streaming = 0;
	}

out:
	mutex_unlock(&sensor->mutex);

	if (!enable)
		ov13850_set_power(subdev, enable);

	return rval;
}

static int ov13850_get_frame_desc(struct v4l2_subdev *subdev,
				  unsigned int pad,
				  struct v4l2_mbus_frame_desc *desc)
{
	return 0;
}

static bool __ov13850_rect_matches(struct i2c_client *client,
				   const struct v4l2_rect *const rect1,
				   const struct v4l2_rect *const rect2)
{
	dev_dbg(&client->dev, "%s rect1 l:%d t:%d w:%d h:%d\n", __func__,
		rect1->left, rect1->top, rect1->width, rect1->height);
	dev_dbg(&client->dev, "%s rect2 l:%d t:%d w:%d h:%d\n", __func__,
		rect2->left, rect2->top, rect2->width, rect2->height);

	return (rect1->left == rect2->left &&
		rect1->top == rect2->top &&
		rect1->width == rect2->width && rect1->height == rect2->height);
}

static void ov13850_update_mode_bysel(struct ov13850_sensor *sensor)
{
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	const struct ov13850_mode_rep *this;
	unsigned int i;

	dev_dbg(&client->dev, "%s look for w: %d, h: %d, in [%d] modes\n",
		__func__, sensor->src->crop[OV13850_PAD_SRC].width,
		sensor->src->crop[OV13850_PAD_SRC].height, sensor->modes_items);

	for (i = 0; i < sensor->modes_items; i++) {
		this = &sensor->modes[i];

		dev_dbg(&client->dev, "%s check mode list[%d] w: %d, h: %d\n",
			__func__, i, this->width, this->height);
		if (this->width != sensor->src->crop[OV13850_PAD_SRC].width ||
		    this->height != sensor->src->crop[OV13850_PAD_SRC].height)
			continue;

		dev_dbg(&client->dev, "%s Compare PA out rect\n", __func__);
		if (!__ov13850_rect_matches(client,
				&sensor->pixel_array.crop[OV13850_PA_PAD_SRC],
				&this->sd_rects[OV13850_SD_PA_INDEX].out_rect))
			continue;

		dev_dbg(&client->dev, "%s binning hor: %d vs. %d\n",
			__func__, sensor->binning_horizontal, this->binn_hor);
		if (sensor->binning_horizontal != this->binn_hor)
			continue;

		dev_dbg(&client->dev, "%s binning vert: %d vs. %d\n",
			__func__, sensor->binning_vertical, this->binn_vert);
		if (sensor->binning_vertical != this->binn_vert)
			continue;

		dev_dbg(&client->dev, "%s binner in rect\n", __func__);
		if (!__ov13850_rect_matches(client,
			&sensor->binner.crop[OV13850_PAD_SINK],
			&this->sd_rects[OV13850_SD_BINNER_INDEX].in_rect))
			continue;

		dev_dbg(&client->dev, "%s binner out rect\n", __func__);
		if (!__ov13850_rect_matches(client,
			&sensor->binner.crop[OV13850_PAD_SRC],
			&this->sd_rects[OV13850_SD_BINNER_INDEX].out_rect))
			continue;

		/* Found a perfect match! */
		dev_dbg(&client->dev, "%s found mode. idx: %d\n", __func__, i);
		break;
	}

	/* If no modes found, fall back to the fail safe mode index */
	if (i >= sensor->modes_items) {
		this = &sensor->modes[0];
		dev_dbg(&client->dev,
			"%s no matching mode, set to default: %d\n",
			__func__, i);
	}
	sensor->current_mode = this;
}

static void ov13850_update_current_mode(struct ov13850_sensor *sensor)
{
	ov13850_update_mode_bysel(sensor);

	/* update blankings */
	ov13850_update_frame_blanking(sensor);
}

/*
 * This function executes the initialisation routines after the power on
 * is successfully completed.
 */
static int ov13850_run_poweron_init(struct ov13850_sensor *sensor)
{
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	int rval;

	dev_dbg(&client->dev, "%s set power up registers: %ld\n",
		__func__, ARRAY_SIZE(ov13850_powerup_regset));

	/* Write the power up registers */
	rval = ov13850_write_regs(sensor, ov13850_powerup_regset,
				  ARRAY_SIZE(ov13850_powerup_regset));
	if (rval) {
		dev_err(&client->dev, "%s failed to set powerup registers\n",
			__func__);
		return rval;
	}

	dev_dbg(&client->dev, "%s init v4l2 controls", __func__);

	rval = v4l2_ctrl_handler_setup(&sensor->pixel_array.ctrl_handler);
	if (rval) {
		dev_err(&client->dev, "%s PA v4l2_ctrl_handler failed\n",
			__func__);
		return rval;
	}

	rval = v4l2_ctrl_handler_setup(&sensor->src->ctrl_handler);
	if (rval)
		dev_err(&client->dev, "%s SRC v4l2_ctrl_handler failed\n",
			__func__);

	mutex_lock(&sensor->mutex);
	ov13850_update_current_mode(sensor);
	mutex_unlock(&sensor->mutex);

	__v4l2_ctrl_s_ctrl(sensor->hblank, sensor->hblank->default_value);
	__v4l2_ctrl_s_ctrl(sensor->vblank, sensor->vblank->default_value);

	return rval;
}

/*
 * This function handles sensor power up routine failure because of any failed
 * step in the routine. The index "i" is the index to last successful power
 * sequence entity successful completed. This function executes the power
 * senquence entities in the reverse or with undo value.
 */
static void ov13850_undo_poweron_entities(struct ov13850_sensor *sensor,
					  int rev_idx)
{
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	struct ov13850_power_seq_entity *entity;
	int idx;

	for (idx = rev_idx; idx >= 0; idx--) {
		entity = &sensor->pwr_entity[idx];
		dev_dbg(&client->dev, "%s power type %d index %d\n",
			__func__, entity->type, idx);

		switch (entity->type) {
		case INTEL_ACPI_CAMERA_GPIO:
			if (!entity->gpiod_priv)
				break;
			if (gpiod_cansleep(entity->gpiod_priv))
				gpiod_set_raw_value_cansleep(entity->gpiod_priv,
							     entity->undo_val);
			else
				gpiod_set_raw_value(entity->gpiod_priv,
						    entity->undo_val);
			break;
		case INTEL_ACPI_CAMERA_REGULATOR:
			if (!entity->regulator_priv)
				break;
			regulator_disable(entity->regulator_priv);
			break;
		case INTEL_ACPI_CAMERA_CLK:
			if (!sensor->xclk)
				break;
			clk_disable_unprepare(sensor->xclk);
			break;
		default:
			dev_err(&client->dev, "%s Invalid power entity type\n",
				__func__);
			break;
		}

		if (entity->delay)
			usleep_range(entity->delay, entity->delay + 10);
	}
}

static int __ov13850_powerup_sequence(struct ov13850_sensor *sensor)
{
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	struct ov13850_power_seq_entity *entity;
	unsigned int idx;
	int rval;

	if (!sensor->pwr_entity)
		return -EINVAL;

	for (idx = 0; idx < sensor->pwr_entity_num; idx++) {
		entity = &sensor->pwr_entity[idx];
		dev_info(&client->dev,
			 "%s entity=%p entity type:%d, name:%s, value:%d\n",
			 __func__, entity, entity->type, entity->ent_name,
			 entity->val);

		switch (entity->type) {
		case INTEL_ACPI_CAMERA_GPIO:
			if (!entity->gpiod_priv) {
				dev_err(&client->dev, "no gpio descriptor\n");
				break;
			}
			if (gpiod_cansleep(entity->gpiod_priv))
				gpiod_set_raw_value_cansleep(entity->gpiod_priv,
							     entity->val);
			else
				gpiod_set_raw_value(entity->gpiod_priv,
						    entity->val);
			break;
		case INTEL_ACPI_CAMERA_REGULATOR:
			if (!entity->regulator_priv) {
				dev_err(&client->dev,
					"no regulator acquired\n");
				break;
			}

			rval = regulator_enable(entity->regulator_priv);
			if (rval) {
				dev_err(&client->dev,
					"Regulator enable failed: %d\n", rval);
				devm_regulator_put(entity->regulator_priv);
				entity->regulator_priv = NULL;
				goto error;
			}
			if (regulator_set_voltage(entity->regulator_priv,
						  entity->val, entity->val)) {
				dev_err(&client->dev, "failed to set reg\n");
				break;
			}
			break;
		case INTEL_ACPI_CAMERA_CLK:
			if (!sensor->xclk)
				break;
			rval = clk_set_rate(sensor->xclk, entity->val);
			if (rval < 0) {
				dev_err(&client->dev, "failed to set clk %u\n",
					entity->val);
				goto error;
			}
			if (clk_get_rate(sensor->xclk) != entity->val)
				dev_warn(&client->dev,
			     "unable to set accurate clk freq %u, actual %lu\n",
			     entity->val, clk_get_rate(sensor->xclk));
			rval = clk_prepare_enable(sensor->xclk);
			if (rval) {
				dev_err(&client->dev,
					"Failed to enable clk: %d\n", rval);
				goto error;
			}
			break;
		default:
			dev_err(&client->dev, "Invalid power type\n");
			rval = -ENODEV;
			goto error;
		}
		if (entity->delay)
			usleep_range(entity->delay, entity->delay + 10);
	}
	return 0;
error:
	dev_err(&client->dev, "Error:Power sequence failed\n");
	if (idx > 0)
		ov13850_undo_poweron_entities(sensor, idx - 1);

	return rval;
}

static int ov13850_set_power(struct v4l2_subdev *subdev, int on)
{
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	int ret = 0, init = 0;

	if (on) {
		ret = pm_runtime_get_sync(&client->dev);
		if (ret < 0) {
			pm_runtime_put(&client->dev);
			return ret;
		}
	}
	mutex_lock(&sensor->power_mutex);
	init = (sensor->power_count == 0 && on);
	/* Update the power count. */
	sensor->power_count += on ? 1 : -1;
	WARN_ON(sensor->power_count < 0);

	if (init) {
		usleep_range(2000, 3000);
		ret = ov13850_run_poweron_init(sensor);
		if (ret < 0) {
			sensor->power_count--;
			pm_runtime_put(&client->dev);
			goto out;
		}
	}

out:
	mutex_unlock(&sensor->power_mutex);

	if (!on)
		pm_runtime_put(&client->dev);

	return ret;
}

#ifdef CONFIG_PM

static int ov13850_runtime_suspend(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct ov13850_sensor *sensor = to_ov13850_sensor(sd);

	ov13850_undo_poweron_entities(sensor, sensor->pwr_entity_num - 1);
	return 0;
}

static int ov13850_suspend(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct ov13850_subdev *ssd = to_ov13850_subdev(sd);
	struct ov13850_sensor *sensor = ssd->sensor;

	if (sensor->streaming)
		ov13850_stop_streaming(sensor);

	ov13850_undo_poweron_entities(sensor, sensor->pwr_entity_num - 1);
	return 0;
}

static int ov13850_runtime_resume(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct ov13850_sensor *sensor = to_ov13850_sensor(sd);

	return __ov13850_powerup_sequence(sensor);
}

static int ov13850_resume(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct ov13850_subdev *ssd = to_ov13850_subdev(sd);
	struct ov13850_sensor *sensor = ssd->sensor;
	int rval;

	if (sensor->power_count) {
		rval = __ov13850_powerup_sequence(sensor);
		if (!rval)
			rval = ov13850_run_poweron_init(sensor);
		if (!rval && sensor->streaming)
			rval = ov13850_start_streaming(sensor);
	}

	return rval;
}

#else

#define ov13850_runtime_suspend	NULL
#define ov13850_runtime_resume	NULL
#define ov13850_suspend	NULL
#define ov13850_resume	NULL

#endif	/* CONFIG_PM */

static int __init_power_resources(struct ov13850_sensor *sensor)
{
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	int ret = 0, i;

	if (!sensor->pwr_entity_num)
		return -EINVAL;

	dev_info(&client->dev, "%s num entities: %d\n", __func__,
		 sensor->pwr_entity_num);

	for (i = 0; i < sensor->pwr_entity_num; i++) {
		struct ov13850_power_seq_entity *entity =
							&sensor->pwr_entity[i];

		dev_info(&client->dev,
			 "%s entity=%p entity type:%d, name:%s, value:%d\n",
			 __func__, entity, entity->type,
			 entity->ent_name, entity->val);

		switch (entity->type) {
		case INTEL_ACPI_CAMERA_REGULATOR:
			entity->regulator_priv = devm_regulator_get(
						&client->dev, entity->ent_name);
			if (IS_ERR(entity->regulator_priv)) {
				entity->regulator_priv = NULL;
				ret = -ENODEV;
				goto error;
			}
			break;
		case INTEL_ACPI_CAMERA_CLK:
			sensor->xclk = devm_clk_get(&client->dev,
						    entity->ent_name);
			if (IS_ERR(sensor->xclk)) {
				sensor->xclk = NULL;
				ret = -ENODEV;
				goto error;
			}
			break;
		case INTEL_ACPI_CAMERA_GPIO:
			entity->gpiod_priv = gpiod_get(NULL, entity->ent_name,
						       GPIOD_OUT_LOW);
			if (IS_ERR(entity->gpiod_priv)) {
				entity->gpiod_priv = NULL;
				ret = -ENODEV;
				goto error;
			}
			break;
		default:
			dev_err(&client->dev, "unknown power entry type:%d\n",
				entity->type);
			break;
		}
	}

	return 0;
error:
	for (; i >= 0; i--)
		if (sensor->pwr_entity[i].type == INTEL_ACPI_CAMERA_GPIO &&
		    sensor->pwr_entity[i].gpiod_priv)
			gpiod_put(sensor->pwr_entity[i].gpiod_priv);

	return ret;
}

static int ov13850_identify_module(struct v4l2_subdev *subdev)
{
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	int ret;
	u32 val;

	ret = ov13850_read_reg(sensor, OV13850_REG_CHIPID,
			       OV13850_REG_LEN_24BIT, &val);
	if (ret)
		return ret;
	if (val != OV13850_CHIP_ID)
		return -ENOTTY;

	return 0;
}

static int ov13850_registered(struct v4l2_subdev *subdev)
{
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	struct i2c_client *client = v4l2_get_subdevdata(&sensor->src->sd);
	int rval;

	if (!sensor->pwr_entity)
		return -ENODEV;

	/* Power up the sensor */
	if (pm_runtime_get_sync(&client->dev) < 0) {
		pm_runtime_put(&client->dev);
		return -ENODEV;
	}

	/* Identify the module */
	rval = ov13850_identify_module(subdev);
	if (rval) {
		rval = -ENODEV;
		goto out;
	}

	rval = ov13850_init_subdevs(subdev);
	if (rval)
		goto out;

	sensor->binning_horizontal = 1;
	sensor->binning_vertical = 1;
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	sensor->pixel_array.sd.entity.type = MEDIA_ENT_T_V4L2_SUBDEV_SENSOR;
	sensor->binner.sd.entity.type = MEDIA_ENT_T_V4L2_SUBDEV_SENSOR;
#else
	sensor->pixel_array.sd.entity.function = MEDIA_ENT_F_CAM_SENSOR;
	sensor->binner.sd.entity.function = MEDIA_ENT_F_CAM_SENSOR;
#endif
	sensor->modes_items = ARRAY_SIZE(ov13850_modes);
	sensor->modes = ov13850_modes;

	rval = ov13850_init_controls(sensor);
	if (rval)
		goto out;

	mutex_lock(&sensor->mutex);
	ov13850_update_current_mode(sensor);
	mutex_unlock(&sensor->mutex);

	/* TODO: nvm ? */
out:
	pm_runtime_put_sync(&client->dev);

	return rval;
}

static const struct v4l2_subdev_video_ops ov13850_video_ops = {
	.s_stream = ov13850_set_stream,
};

static const struct v4l2_subdev_internal_ops ov13850_internal_src_ops = {
	.registered = ov13850_registered,
	.open = ov13850_open,
};

static const struct v4l2_subdev_core_ops ov13850_core_ops = {
	.s_power = ov13850_set_power,
};

static const struct v4l2_subdev_pad_ops ov13850_pad_ops = {
	.enum_mbus_code = ov13850_enum_mbus_code,
	.get_fmt = ov13850_get_format,
	.set_fmt = ov13850_set_format,
	.get_selection = ov13850_get_selection,
	.set_selection = ov13850_set_selection,
	.enum_frame_size = ov13850_enum_frame_size,
	.get_frame_desc = ov13850_get_frame_desc,
};

static const struct v4l2_subdev_sensor_ops ov13850_sensor_ops = {
	.g_skip_frames = ov13850_get_skip_frames,
};

static const struct v4l2_subdev_ops ov13850_ops = {
	.core = &ov13850_core_ops,
	.video = &ov13850_video_ops,
	.pad = &ov13850_pad_ops,
	.sensor = &ov13850_sensor_ops,
};

static const struct media_entity_operations ov13850_entity_ops = {
	.link_validate = v4l2_subdev_link_validate,
};

static const struct v4l2_subdev_internal_ops ov13850_internal_ops = {
	.open = ov13850_open,
};

static const struct regmap_config ov13850_rmcfg = {
	.reg_bits = 16,
	.val_bits = 8,
	.max_register = U32_MAX,
};

/*
 * This function reads the acpi data to locate various entities
 * required to power up the sensors and stores it, for later
 * power sequence operations
 */
static int ov13850_read_acpi_data(struct device *dev,
				struct ov13850_sensor *sensor)
{
	struct acpi_buffer buf = { ACPI_ALLOCATE_BUFFER, NULL };
	struct intel_acpi_camera_pwdb *pwdb;
	union acpi_object *obj;
	int ret, i;

	ret = acpi_evaluate_object(ACPI_HANDLE(dev), "PWDB", NULL, &buf);
	if (ACPI_FAILURE(ret) || (!buf.pointer))
		return -EINVAL;

	obj = buf.pointer;
	if ((obj->type != ACPI_TYPE_BUFFER) ||
		(obj->buffer.length < sizeof(*pwdb))) {
		return -EINVAL;
	}

	sensor->pwr_entity_num = obj->buffer.length / sizeof(*pwdb);
	if (!sensor->pwr_entity_num) {
		ret = -EINVAL;
		goto error;
	}

	pwdb = (struct intel_acpi_camera_pwdb *)obj->buffer.pointer;
	dev_dbg(dev, "%s num entities: %d\n", __func__,
		 sensor->pwr_entity_num);

	sensor->pwr_entity = devm_kzalloc(dev,
				sizeof(struct ov13850_power_seq_entity) *
				sensor->pwr_entity_num, GFP_KERNEL);
	if (!sensor->pwr_entity) {
		ret = -ENOMEM;
		goto error;
	}

	for (i = 0; i < sensor->pwr_entity_num; i++) {
		struct ov13850_power_seq_entity *entity =
					&sensor->pwr_entity[i];
		struct intel_acpi_camera_pwdb *pwr_entry = &pwdb[i];

		strncpy(entity->ent_name, pwr_entry->name,
			sizeof(entity->ent_name));
		entity->val = pwr_entry->value;
		entity->type = pwr_entry->entry_type;
		entity->delay = pwr_entry->delay;

		dev_dbg(dev,
			"%s entity type:%d, name:%s, value:%d, delay:%d\n",
			__func__, entity->type, entity->ent_name,
			entity->val, entity->delay);
	}
error:
	ACPI_FREE(obj);
	return ret;
}

static int ov13850_probe(struct i2c_client *client,
			 const struct i2c_device_id *devid)
{
	struct ov13850_sensor *s;
	int ret, i;

	s = devm_kzalloc(&client->dev, sizeof(*s), GFP_KERNEL);
	if (!s)
		return -ENOMEM;

	/* Get sensor parameters and supported PMIC info */
	ret = ov13850_read_acpi_data(&client->dev, s);
	if (ret)
		return ret;

	s->regmap = devm_regmap_init_i2c(client, &ov13850_rmcfg);
	if (IS_ERR(s->regmap)) {
		ret = PTR_ERR(s->regmap);
		dev_err(&client->dev, "Failed to allocate register map: %d\n",
			ret);
		return ret;
	}

	/* Supported resolutions */
	s->modes_items = ARRAY_SIZE(ov13850_modes);
	s->modes = ov13850_modes;

	s->src = &s->binner;
	v4l2_i2c_subdev_init(&s->src->sd, client, &ov13850_ops);

	s->src->sd.internal_ops = &ov13850_internal_src_ops;
	s->src->sd.flags |= V4L2_SUBDEV_FL_HAS_DEVNODE;

	s->src->pads[0].flags = MEDIA_PAD_FL_SINK;
	s->src->pads[1].flags = MEDIA_PAD_FL_SOURCE;
	s->src->sensor = s;

	mutex_init(&s->mutex);
	mutex_init(&s->power_mutex);

#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	ret = media_entity_init(&s->src->sd.entity, 2, s->src->pads, 0);
#else
	ret = media_entity_pads_init(&s->src->sd.entity, 2, s->src->pads);
#endif
	if (ret) {
		dev_err(&client->dev, "%s failed:%d\n", __func__, ret);
		goto error_gpios;
	}

	ret = __init_power_resources(s);
	if (ret)
		return ret != -ENODEV ? ret : -EPROBE_DEFER;

	pm_runtime_enable(&client->dev);

	/* Async register for binner */
	ret = v4l2_async_register_subdev(&s->src->sd);
	if (ret < 0)
		goto error_media;

	dev_info(&client->dev, "%s done\n", __func__);

	return 0;

error_media:
	media_entity_cleanup(&s->src->sd.entity);
	pm_runtime_disable(&client->dev);
error_gpios:
	for (i = 0; s->pwr_entity && i < s->pwr_entity_num; i++)
		if (s->pwr_entity[i].type == INTEL_ACPI_CAMERA_GPIO &&
		    s->pwr_entity[i].gpiod_priv)
			gpiod_put(s->pwr_entity[i].gpiod_priv);

	dev_err(&client->dev, "%s failed:%d\n", __func__, ret);

	return ret;
}

static int ov13850_remove(struct i2c_client *client)
{
	struct v4l2_subdev *subdev = i2c_get_clientdata(client);
	struct ov13850_sensor *sensor = to_ov13850_sensor(subdev);
	int i;

	v4l2_async_unregister_subdev(&sensor->src->sd);
	media_entity_cleanup(&sensor->src->sd.entity);

	if (sensor->binner.sd.v4l2_dev) {
		v4l2_device_unregister_subdev(&sensor->binner.sd);
		media_entity_cleanup(&sensor->binner.sd.entity);
	}

	if (sensor->pixel_array.sd.v4l2_dev) {
		v4l2_device_unregister_subdev(&sensor->pixel_array.sd);
		media_entity_cleanup(&sensor->pixel_array.sd.entity);
	}

	for (i = 0; sensor->pwr_entity && i < sensor->pwr_entity_num; i++) {
		struct ov13850_power_seq_entity *entity =
			&sensor->pwr_entity[i];
		if (entity->type == INTEL_ACPI_CAMERA_GPIO  &&
		    entity->gpiod_priv)
			gpiod_put(entity->gpiod_priv);
	}

	v4l2_ctrl_handler_free(&sensor->pixel_array.ctrl_handler);

	pm_runtime_disable(&client->dev);

	return 0;
}

static const struct i2c_device_id ov13850_id_table[] = {
	{"ov13850", 0},
	{},
};

MODULE_DEVICE_TABLE(i2c, ov13850_id_table);

static const struct dev_pm_ops ov13850_pm_ops = {
	.runtime_suspend = ov13850_runtime_suspend,
	.runtime_resume = ov13850_runtime_resume,
	.suspend = ov13850_suspend,
	.resume = ov13850_resume,
};

#ifdef CONFIG_ACPI
const struct acpi_device_id ov13850_acpi_ids[] = {
	{"OVTID850"},
	{ /* sentinel */ }
};

MODULE_DEVICE_TABLE(acpi, ov13850_acpi_ids);
#endif

static struct i2c_driver ov13850_i2c_driver = {
	.driver = {
			.name = "ov13850",
			.owner = THIS_MODULE,
			.pm = &ov13850_pm_ops,
			.acpi_match_table = ACPI_PTR(ov13850_acpi_ids),
	},
	.probe = ov13850_probe,
	.remove = ov13850_remove,
	.id_table = ov13850_id_table,
};

module_i2c_driver(ov13850_i2c_driver);

MODULE_AUTHOR("Pu, Yuning <yuning.pu@intel.com>");
MODULE_DESCRIPTION("Omnivision ov13850 sensor driver");
MODULE_LICENSE("GPL");
