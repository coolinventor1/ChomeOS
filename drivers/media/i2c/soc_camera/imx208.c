/*
 * Driver for IMX208 CMOS Image Sensor from Sony
 *
 * Copyright (C) 2010, Guennadi Liakhovetski <g.liakhovetski@gmx.de>
 *
 * Partially inspired by the IMX208 driver from the Android / MSM tree
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/delay.h>
#include <linux/i2c.h>
#include <linux/v4l2-mediabus.h>
#include <linux/slab.h>
#include <linux/videodev2.h>
#include <linux/module.h>

#include <media/soc_camera.h>
#include <media/v4l2-async.h>
#include <media/v4l2-clk.h>
#include <media/v4l2-subdev.h>

/* IMX208 registers */

#define MODE_SELECT			0x0100
#define IMAGE_ORIENTATION		0x0101
#define GROUPED_PARAMETER_HOLD		0x0104

/* Integration Time */
#define COARSE_INTEGRATION_TIME_HI	0x0202
#define COARSE_INTEGRATION_TIME_LO	0x0203
/* Gain */
#define ANALOGUE_GAIN_CODE_GLOBAL_HI	0x0204
#define ANALOGUE_GAIN_CODE_GLOBAL_LO	0x0205

/* PLL registers */
#define PRE_PLL_CLK_DIV			0x0305
#define PLL_MULTIPLIER			0x0307
#define PLSTATIM			0x302b
#define VNDMY_ABLMGSHLMT		0x300a
#define Y_OPBADDR_START_DI		0x3014
/* mode setting */
#define FRAME_LENGTH_LINES_HI		0x0340
#define FRAME_LENGTH_LINES_LO		0x0341
#define LINE_LENGTH_PCK_HI		0x0342
#define LINE_LENGTH_PCK_LO		0x0343
#define YADDR_START			0x0347
#define YADDR_END			0x034b
#define X_OUTPUT_SIZE_MSB		0x034c
#define X_OUTPUT_SIZE_LSB		0x034d
#define Y_OUTPUT_SIZE_MSB		0x034e
#define Y_OUTPUT_SIZE_LSB		0x034f
#define X_EVEN_INC			0x0381
#define X_ODD_INC			0x0383
#define Y_EVEN_INC			0x0385
#define Y_ODD_INC			0x0387

#define HMODEADD			0x3001
#define VMODEADD			0x3016
#define VAPPLINE_START			0x3069
#define VAPPLINE_END			0x306b
#define SHUTTER				0x3086
#define HADDAVE				0x30e8
#define LANESEL				0x3301

/* IMX208 supported geometry */
#define IMX208_WIDTH			1920
#define IMX208_HEIGHT			1080

#define IMX208_TABLE_END 1

struct imx208_reg {
	u16 addr;
	u8 val;
};

static struct imx208_reg mode_1920x1080[] = {
        { 0x30EB, 0x05 }, /* Access Code for address over 0x3000 */
        { 0x30EB, 0x0C }, /* Access Code for address over 0x3000 */
        { 0x300A, 0xFF }, /* Access Code for address over 0x3000 */
        { 0x300B, 0xFF }, /* Access Code for address over 0x3000 */
        { 0x30EB, 0x05 }, /* Access Code for address over 0x3000 */
        { 0x30EB, 0x09 }, /* Access Code for address over 0x3000 */
        { 0x0114, 0x03 }, /* CSI_LANE_MODE[1:0} */
        { 0x0128, 0x00 }, /* DPHY_CNTRL */
        { 0x012A, 0x18 }, /* EXCK_FREQ[15:8] */
        { 0x012B, 0x00 }, /* EXCK_FREQ[7:0] */
        { 0x0160, 0x0A }, /* FRM_LENGTH_A[15:8] */
        { 0x0161, 0x83 }, /* FRM_LENGTH_A[7:0] */
        { 0x0162, 0x0D }, /* LINE_LENGTH_A[15:8] */
        { 0x0163, 0x78 }, /* LINE_LENGTH_A[7:0] */
        { 0x0164, 0x02 }, /* X_ADD_STA_A[11:8] */
        { 0x0165, 0xA8 }, /* X_ADD_STA_A[7:0] */
        { 0x0166, 0x0A }, /* X_ADD_END_A[11:8] */
        { 0x0167, 0x27 }, /* X_ADD_END_A[7:0] */
        { 0x0168, 0x02 }, /* Y_ADD_STA_A[11:8] */
        { 0x0169, 0xB4 }, /* Y_ADD_STA_A[7:0] */
        { 0x016A, 0x06 }, /* Y_ADD_END_A[11:8] */
        { 0x016B, 0xEB }, /* Y_ADD_END_A[7:0] */
        { 0x016C, 0x07 }, /* X_OUTPUT_SIZE_A[11:8] */
        { 0x016D, 0x80 }, /* X_OUTPUT_SIZE_A[7:0] */
        { 0x016E, 0x04 }, /* Y_OUTPUT_SIZE_A[11:8] */
        { 0x016F, 0x38 }, /* Y_OUTPUT_SIZE_A[7:0] */
        { 0x0170, 0x01 }, /* X_ODD_INC_A[2:0] */
        { 0x0171, 0x01 }, /* Y_ODD_INC_A[2:0] */
        { 0x0174, 0x00 }, /* BINNING_MODE_H_A */
        { 0x0175, 0x00 }, /* BINNING_MODE_V_A */
        { 0x018C, 0x0A }, /* CSI_DATA_FORMAT_A[15:8] */
        { 0x018D, 0x0A }, /* CSI_DATA_FORMAT_A[7:0] */
        { 0x0301, 0x05 }, /* VTPXCK_DIV */
        { 0x0303, 0x01 }, /* VTSYCK_DIV */
        { 0x0304, 0x03 }, /* PREPLLCK_VT_DIV[3:0] */
        { 0x0305, 0x03 }, /* PREPLLCK_OP_DIV[3:0] */
        { 0x0306, 0x00 }, /* PLL_VT_MPY[10:8] */
        { 0x0307, 0x57 }, /* PLL_VT_MPY[7:0] */
        { 0x0309, 0x0A }, /* OPPXCK_DIV[4:0] */
        { 0x030B, 0x01 }, /* OPSYCK_DIV */
        { 0x030C, 0x00 }, /* PLL_OP_MPY[10:8] */
        { 0x030D, 0x5A }, /* PLL_OP_MPY[7:0] */
        { 0x455E, 0x00 }, /* CIS Tuning */
        { 0x471E, 0x4B }, /* CIS Tuning */
        { 0x4767, 0x0F }, /* CIS Tuning */
        { 0x4750, 0x14 }, /* CIS Tuning */
        { 0x4540, 0x00 }, /* CIS Tuning */
        { 0x47B4, 0x14 }, /* CIS Tuning */
        { 0x4713, 0x30 }, /* CIS Tuning */
        { 0x478B, 0x10 }, /* CIS Tuning */
        { 0x478F, 0x10 }, /* CIS Tuning */
        { 0x4793, 0x10 }, /* CIS Tuning */
        { 0x4797, 0x0E }, /* CIS Tuning */
        { 0x479B, 0x0E }, /* CIS Tuning */
        { IMX208_TABLE_END, 0x00 }
};

static struct imx208_reg start[] = {
	{ 0x0100, 0x01 }, /* mode select streaming on */
	{ IMX208_TABLE_END, 0x00 }
};

static struct imx208_reg stop[] = {
	{ 0x0100, 0x00 }, /* mode select streaming off */
	{ IMX208_TABLE_END, 0x00 }
};

/* IMX208 has only one fixed colorspace per pixelcode */
struct imx208_datafmt {
	enum v4l2_mbus_pixelcode	code;
	enum v4l2_colorspace		colorspace;
};

#define SIZEOF_I2C_TRANSBUF 32

struct imx208 {
	struct v4l2_subdev		subdev;
	const struct imx208_datafmt	*fmt;
	struct v4l2_clk			*clk;

	u8				i2c_trans_buf[SIZEOF_I2C_TRANSBUF];
};

static const struct imx208_datafmt imx208_colour_fmts[] = {
	{V4L2_MBUS_FMT_SBGGR10_1X10, V4L2_COLORSPACE_SRGB},
};

static struct imx208 *to_imx208(const struct i2c_client *client)
{
	return container_of(i2c_get_clientdata(client), struct imx208, subdev);
}

/* Find a data format by a pixel code in an array */
static const struct imx208_datafmt *imx208_find_datafmt(enum v4l2_mbus_pixelcode code)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(imx208_colour_fmts); i++)
		if (imx208_colour_fmts[i].code == code)
			return imx208_colour_fmts + i;

	return NULL;
}

static int reg_write(struct i2c_client *client, const u16 addr, const u8 data)
{
	struct i2c_adapter *adap = client->adapter;
	struct i2c_msg msg;
	unsigned char tx[3];
	int ret;

	msg.addr = client->addr;
	msg.buf = tx;
	msg.len = 3;
	msg.flags = 0;

	tx[0] = addr >> 8;
	tx[1] = addr & 0xff;
	tx[2] = data;

	ret = i2c_transfer(adap, &msg, 1);

	mdelay(2);

	return ret == 1 ? 0 : -EIO;
}

static int reg_read(struct i2c_client *client, const u16 addr)
{
	u8 buf[2] = {addr >> 8, addr & 0xff};
	int ret;
	struct i2c_msg msgs[] = {
		{
			.addr  = client->addr,
			.flags = 0,
			.len   = 2,
			.buf   = buf,
		}, {
			.addr  = client->addr,
			.flags = I2C_M_RD,
			.len   = 2,
			.buf   = buf,
		},
	};

	ret = i2c_transfer(client->adapter, msgs, ARRAY_SIZE(msgs));
	if (ret < 0) {
		dev_warn(&client->dev, "Reading register %x from %x failed\n",
			 addr, client->addr);
		return ret;
	}

	return buf[0] & 0xff; /* no sign-extension */
}

static int reg_write_table(struct i2c_client *client,
			   struct imx208_reg table[])
{
	struct imx208_reg *reg;
	int ret;

	for (reg = table; reg->addr != IMX208_TABLE_END; reg++) {
		ret = reg_write(client, reg->addr, reg->val);
		if (ret < 0)
			return ret;
	}

	return 0;
}

static int imx208_try_fmt(struct v4l2_subdev *sd,
			  struct v4l2_mbus_framefmt *mf)
{
	const struct imx208_datafmt *fmt = imx208_find_datafmt(mf->code);

	dev_dbg(sd->v4l2_dev->dev, "%s(%u)\n", __func__, mf->code);

	if (!fmt) {
		mf->code	= imx208_colour_fmts[0].code;
		mf->colorspace	= imx208_colour_fmts[0].colorspace;
	}

	mf->width	= IMX208_WIDTH;
	mf->height	= IMX208_HEIGHT;
	mf->field	= V4L2_FIELD_NONE;

	return 0;
}

static int imx208_s_fmt(struct v4l2_subdev *sd,
			struct v4l2_mbus_framefmt *mf)
{
	struct i2c_client *client = v4l2_get_subdevdata(sd);
	struct imx208 *priv = to_imx208(client);

	dev_dbg(sd->v4l2_dev->dev, "%s(%u)\n", __func__, mf->code);

	/* MIPI CSI could have changed the format, double-check */
	if (!imx208_find_datafmt(mf->code))
		return -EINVAL;

	imx208_try_fmt(sd, mf);

	priv->fmt = imx208_find_datafmt(mf->code);

	return 0;
}

static int imx208_g_fmt(struct v4l2_subdev *sd,
			struct v4l2_mbus_framefmt *mf)
{
	struct i2c_client *client = v4l2_get_subdevdata(sd);
	struct imx208 *priv = to_imx208(client);

	const struct imx208_datafmt *fmt = priv->fmt;

	mf->code	= fmt->code;
	mf->colorspace	= fmt->colorspace;
	mf->width	= IMX208_WIDTH;
	mf->height	= IMX208_HEIGHT;
	mf->field	= V4L2_FIELD_NONE;

	return 0;
}

static int imx208_g_crop(struct v4l2_subdev *sd, struct v4l2_crop *a)
{
	struct v4l2_rect *rect = &a->c;

	a->type		= V4L2_BUF_TYPE_VIDEO_CAPTURE;
	rect->top	= 0;
	rect->left	= 0;
	rect->width	= IMX208_WIDTH;
	rect->height	= IMX208_HEIGHT;

	return 0;
}

static int imx208_cropcap(struct v4l2_subdev *sd, struct v4l2_cropcap *a)
{
	a->bounds.left			= 0;
	a->bounds.top			= 0;
	a->bounds.width			= IMX208_WIDTH;
	a->bounds.height		= IMX208_HEIGHT;
	a->defrect			= a->bounds;
	a->type				= V4L2_BUF_TYPE_VIDEO_CAPTURE;
	a->pixelaspect.numerator	= 1;
	a->pixelaspect.denominator	= 1;

	return 0;
}

static int imx208_enum_fmt(struct v4l2_subdev *sd, unsigned int index,
			   enum v4l2_mbus_pixelcode *code)
{
	if ((unsigned int)index >= ARRAY_SIZE(imx208_colour_fmts))
		return -EINVAL;

	*code = imx208_colour_fmts[index].code;

	return 0;
}

static int imx208_s_stream(struct v4l2_subdev *sd, int enable)
{
	struct i2c_client *client = v4l2_get_subdevdata(sd);
	int ret;

	if (!enable)
		return reg_write_table(client, stop);

	ret = reg_write_table(client, mode_1920x1080);
	if (ret)
		return ret;

	return reg_write_table(client, start);
}

static int imx208_s_power(struct v4l2_subdev *sd, int on)
{
	struct i2c_client *client = v4l2_get_subdevdata(sd);
	struct soc_camera_subdev_desc *ssdd = soc_camera_i2c_to_desc(client);
	struct imx208 *priv = to_imx208(client);

	return soc_camera_set_power(&client->dev, ssdd, priv->clk, on);
}

static int imx208_g_mbus_config(struct v4l2_subdev *sd,
				struct v4l2_mbus_config *cfg)
{
	cfg->type = V4L2_MBUS_CSI2;
	cfg->flags = V4L2_MBUS_CSI2_2_LANE |
		V4L2_MBUS_CSI2_CHANNEL_0 |
		V4L2_MBUS_CSI2_CONTINUOUS_CLOCK;

	return 0;
}

static struct v4l2_subdev_video_ops imx208_subdev_video_ops = {
	.s_stream	= imx208_s_stream,
	.s_mbus_fmt	= imx208_s_fmt,
	.g_mbus_fmt	= imx208_g_fmt,
	.try_mbus_fmt	= imx208_try_fmt,
	.enum_mbus_fmt	= imx208_enum_fmt,
	.g_crop		= imx208_g_crop,
	.cropcap	= imx208_cropcap,
	.g_mbus_config	= imx208_g_mbus_config,
};

static struct v4l2_subdev_core_ops imx208_subdev_core_ops = {
	.s_power	= imx208_s_power,
};

static struct v4l2_subdev_ops imx208_subdev_ops = {
	.core	= &imx208_subdev_core_ops,
	.video	= &imx208_subdev_video_ops,
};

static int imx208_video_probe(struct i2c_client *client)
{
	struct v4l2_subdev *subdev = i2c_get_clientdata(client);
	u16 model_id;
	u32 lot_id;
	u16 chip_id;
	int ret;

	ret = imx208_s_power(subdev, 1);
	if (ret < 0)
		return ret;

	/* Check and show model, lot, and chip ID. */
	ret = reg_read(client, 0x0000);
	if (ret < 0) {
		dev_err(&client->dev, "Failure to read Model ID (high byte)\n");
		goto done;
	}
	model_id = ret << 8;

	ret = reg_read(client, 0x0001);
	if (ret < 0) {
		dev_err(&client->dev, "Failure to read Model ID (low byte)\n");
		goto done;
	}
	model_id |= ret;

	ret = reg_read(client, 0x0004);
	if (ret < 0) {
		dev_err(&client->dev, "Failure to read Lot ID (high byte)\n");
		goto done;
	}
	lot_id = ret << 16;

	ret = reg_read(client, 0x0005);
	if (ret < 0) {
		dev_err(&client->dev, "Failure to read Lot ID (mid byte)\n");
		goto done;
	}
	lot_id |= ret << 8;

	ret = reg_read(client, 0x0006);
	if (ret < 0) {
		dev_err(&client->dev, "Failure to read Lot ID (low byte)\n");
		goto done;
	}
	lot_id |= ret;

	ret = reg_read(client, 0x000D);
	if (ret < 0) {
		dev_err(&client->dev, "Failure to read Chip ID (high byte)\n");
		goto done;
	}
	chip_id = ret << 8;

	ret = reg_read(client, 0x000E);
	if (ret < 0) {
		dev_err(&client->dev, "Failure to read Chip ID (low byte)\n");
		goto done;
	}
	chip_id |= ret;

	if (model_id != 0x0208) {
		dev_err(&client->dev, "Model ID: %x not supported!\n",
			model_id);
		ret = -ENODEV;
		goto done;
	}

	dev_info(&client->dev,
		 "Model ID 0x%04x, Lot ID 0x%06x, Chip ID 0x%04x\n",
		 model_id, lot_id, chip_id);

done:
	imx208_s_power(subdev, 0);

	return ret;
}

static int imx208_probe(struct i2c_client *client,
			const struct i2c_device_id *did)
{
	struct imx208 *priv;
	struct i2c_adapter *adapter = to_i2c_adapter(client->dev.parent);
	struct soc_camera_subdev_desc *ssdd = soc_camera_i2c_to_desc(client);
	int ret;

	if (!ssdd) {
		dev_err(&client->dev, "IMX208: missing platform data!\n");
		return -EINVAL;
	}

	if (!i2c_check_functionality(adapter, I2C_FUNC_SMBUS_BYTE_DATA)) {
		dev_warn(&adapter->dev,
			 "I2C-Adapter doesn't support I2C_FUNC_SMBUS_BYTE\n");
		return -EIO;
	}

	priv = devm_kzalloc(&client->dev, sizeof(struct imx208), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	v4l2_i2c_subdev_init(&priv->subdev, client, &imx208_subdev_ops);

	priv->fmt	= &imx208_colour_fmts[0];

	priv->clk = v4l2_clk_get(&client->dev, "mclk");
	if (IS_ERR(priv->clk)) {
		dev_info(&client->dev, "Error %ld getting clock\n", PTR_ERR(priv->clk));
		return -EPROBE_DEFER;
	}

	ret = soc_camera_power_init(&client->dev, ssdd);
	if (ret < 0)
		goto epwrinit;

	ret = imx208_video_probe(client);
	if (ret < 0)
		goto eprobe;

	ret = v4l2_async_register_subdev(&priv->subdev);
	if (!ret)
		return 0;

epwrinit:
eprobe:
	v4l2_clk_put(priv->clk);
	return ret;
}

static int imx208_remove(struct i2c_client *client)
{
	struct soc_camera_subdev_desc *ssdd = soc_camera_i2c_to_desc(client);
	struct imx208 *priv = to_imx208(client);

	v4l2_async_unregister_subdev(&priv->subdev);
	v4l2_clk_put(priv->clk);

	if (ssdd->free_bus)
		ssdd->free_bus(ssdd);

	return 0;
}

static const struct i2c_device_id imx208_id[] = {
	{ "imx208", 0 },
	{ }
};
MODULE_DEVICE_TABLE(i2c, imx208_id);

static struct i2c_driver imx208_i2c_driver = {
	.driver = {
		.name = "imx208",
	},
	.probe		= imx208_probe,
	.remove		= imx208_remove,
	.id_table	= imx208_id,
};

module_i2c_driver(imx208_i2c_driver);

MODULE_DESCRIPTION("Sony IMX208 Camera driver");
MODULE_AUTHOR("Guennadi Liakhovetski <g.liakhovetski@gmx.de>");
MODULE_LICENSE("GPL v2");
