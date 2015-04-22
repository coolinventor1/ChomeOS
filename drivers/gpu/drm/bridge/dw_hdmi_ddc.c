/*
 * Copyright (C) Fuzhou Rockchip Electronics Co.Ltd
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License version 2 as published by
 * the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <linux/err.h>
#include <linux/clk.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/delay.h>
#include <linux/regmap.h>
#include <linux/mfd/syscon.h>
#include <linux/of_device.h>

#include <drm/drm_edid.h>
#include <drm/bridge/dw_hdmi.h>

#include "dw_hdmi_ddc.h"

struct dw_hdmi_ddc {
	struct device *dev;
	struct regmap *regmap;
	struct i2c_adapter i2c;
	struct dw_hdmi_ddc_data data;
};

static u8 hdmi_ddc_read(struct dw_hdmi_ddc *ddc, int offset)
{
	return ddc->data.read(ddc->data.dw, offset);
}

static void hdmi_ddc_write(struct dw_hdmi_ddc *ddc, int offset, u8 val)
{
	ddc->data.write(ddc->data.dw, val, offset);
}

static void hdmi_ddc_msk(struct dw_hdmi_ddc *ddc, int offset, u8 msk, u8 val)
{
	ddc->data.mod(ddc->data.dw, val, msk, offset);
}

void dw_dw_hdmi_ddcm_reset(struct dw_hdmi_ddc *ddc)
{
	hdmi_ddc_msk(ddc, I2CM_SOFTRSTZ, m_I2CM_SOFTRST, v_I2CM_SOFTRST(0));
	usleep_range(100, 150);
}

static void dw_hdmi_ddc_int_en(struct dw_hdmi_ddc *ddc)
{
	hdmi_ddc_write(ddc, IH_MUTE, 0x03);
	hdmi_ddc_write(ddc, IH_MUTE_I2CM_STAT0, v_SCDC_READREQ_MUTE(0) |
		    v_I2CM_DONE_MUTE(0) | v_I2CM_ERR_MUTE(0));
	hdmi_ddc_msk(ddc, I2CM_INT, m_I2CM_DONE_MASK, v_I2CM_DONE_MASK(0));
	hdmi_ddc_msk(ddc, I2CM_CTLINT, m_I2CM_NACK_MASK | m_I2CM_ARB_MASK,
		     v_I2CM_NACK_MASK(0) | v_I2CM_ARB_MASK(0));
}

static void dw_hdmi_ddc_int_disable(struct dw_hdmi_ddc *ddc)
{
	hdmi_ddc_msk(ddc, IH_MUTE_I2CM_STAT0, m_I2CM_DONE_MUTE |
		     m_I2CM_ERR_MUTE, v_I2CM_DONE_MUTE(1) | v_I2CM_ERR_MUTE(1));
	hdmi_ddc_msk(ddc, I2CM_INT, m_I2CM_DONE_MASK, v_I2CM_DONE_MASK(1));
	hdmi_ddc_msk(ddc, I2CM_CTLINT, m_I2CM_NACK_MASK | m_I2CM_ARB_MASK,
		     v_I2CM_NACK_MASK(1) | v_I2CM_ARB_MASK(1));
	hdmi_ddc_write(ddc, IH_MUTE, 0x00);
}

int dw_hdmi_read_edid(struct dw_hdmi_ddc *ddc, int block, unsigned char *buff)
{
	int offset = (block % 2) * 0x80;
	bool edid_read_err = false;
	u32 trytime = 5;
	int i, n, j;
	int val;

	/* Set DDC I2C CLK which devided from DDC_CLK to 100KHz */
	hdmi_ddc_write(ddc, I2CM_SS_SCL_HCNT_0_ADDR, 0x7a);
	hdmi_ddc_write(ddc, I2CM_SS_SCL_LCNT_0_ADDR, 0x8d);
	hdmi_ddc_msk(ddc, I2CM_DIV, m_I2CM_FAST_STD_MODE,
		     v_I2CM_FAST_STD_MODE(STANDARD_MODE));

	/* Enable I2C interrupt for reading edid */
	dw_hdmi_ddc_int_en(ddc);

	hdmi_ddc_write(ddc, I2CM_SLAVE, DDC_ADDR);
	hdmi_ddc_write(ddc, I2CM_SEGADDR, DDC_SEGMENT_ADDR);
	hdmi_ddc_write(ddc, I2CM_SEGPTR, block >> 1);

	while (trytime--) {
		for (n = 0; n < HDMI_EDID_BLOCK_SIZE / 8; n++) {
			hdmi_ddc_write(ddc, I2CM_ADDRESS, offset + 8 * n);

			if (block == 0)
				hdmi_ddc_msk(ddc, I2CM_OPERATION,
					     m_I2CM_RD8, v_I2CM_RD8(1));
			else
				hdmi_ddc_msk(ddc, I2CM_OPERATION,
					     m_I2CM_RD8_EXT, v_I2CM_RD8_EXT(1));

			i = 20;
			while (i--) {
				val = hdmi_ddc_read(ddc, IH_I2CM_STAT0);
				if (val) {
					hdmi_ddc_write(ddc, IH_I2CM_STAT0, val);
					break;
				}
				mdelay(1);
			}

			if (val & m_I2CM_DONE) {
				for (j = 0; j < 8; j++) {
					val = hdmi_ddc_read(ddc, I2CM_BUF0 + j);
					buff[8 * n + j] = val;
				}
			} else {
				dw_dw_hdmi_ddcm_reset(ddc);
				edid_read_err = true;
				break;
			}
		}

		if (!edid_read_err)
			break;

		dev_err(ddc->dev, "edid err, trytimes: %d\n", trytime);
	}

	/* Disable I2C interrupt */
	dw_hdmi_ddc_int_disable(ddc);

	return 0;
}

static int dw_hdmi_ddc_xfer(struct i2c_adapter *i2c,
			struct i2c_msg *msgs, int num)
{
	struct dw_hdmi_ddc *ddc = container_of(i2c, struct dw_hdmi_ddc, i2c);
	struct i2c_msg *p;
	int block;
	char *buf;
	char addr;
	int ret;

	if (num == 2)  {
		p = &msgs[0];
		block = (p->buf[0]) / EDID_LENGTH;
		addr = p->buf[0];
		p = &msgs[1];
		buf = p->buf;
	} else if (num == 3) {
		p = &msgs[1];
		block = (p->buf[0]) / EDID_LENGTH;
		p = &msgs[2];
		buf = p->buf;
	}

	if (p->len < EDID_LENGTH)
		return num;

	ret = dw_hdmi_read_edid(ddc, block, buf);
	if (ret)
		return 0;

	dev_dbg(ddc->dev, "block :%d  num %d\n", block, num);

	return num;
}

static u32 dw_hdmi_ddc_func(struct i2c_adapter *adapter)
{
	return I2C_FUNC_I2C | I2C_FUNC_SMBUS_EMUL;
}

static const struct i2c_algorithm dw_hdmi_ddc_algorithm = {
	.master_xfer	= dw_hdmi_ddc_xfer,
	.functionality	= dw_hdmi_ddc_func,
};

static int dw_hdmi_ddc_probe(struct platform_device *pdev)
{
	struct dw_hdmi_ddc_data *data = pdev->dev.platform_data;
	struct device *parent_dev = pdev->dev.parent;
	struct device_node *parent_np = parent_dev->of_node;
	struct dw_hdmi_ddc *ddc;
	int ret;

	ddc = kzalloc(sizeof(*ddc), GFP_KERNEL);
	if (!ddc)
		return -ENOMEM;

	ddc->data = *data;
	ddc->dev = &pdev->dev;
	platform_set_drvdata(pdev, ddc);

	ddc->regmap = syscon_regmap_lookup_by_phandle(parent_np,
						      "rockchip,grf");
	if (IS_ERR(ddc->regmap)) {
		dev_err(&pdev->dev, "Unable to get rockchip,grf\n");
		return PTR_ERR(ddc->regmap);
	}

	ddc->i2c.owner = THIS_MODULE;
	ddc->i2c.class = I2C_CLASS_DDC;
	ddc->i2c.algo = &dw_hdmi_ddc_algorithm;
	snprintf(ddc->i2c.name, sizeof(ddc->i2c.name), "dw-hdmi-ddc");

	ret = i2c_add_adapter(&ddc->i2c);
	if (ret < 0)
		return -EINVAL;

	*data->i2c = &ddc->i2c;

	regmap_write(ddc->regmap, 0x74, 0x30002000);
	regmap_write(ddc->regmap, 0x78, 0x00030002);

	dev_info(ddc->dev, "dw-hdmi-ddc i2c register success\n");

	return 0;
}

static int dw_hdmi_ddc_remove(struct platform_device *pdev)
{
	return 0;
}

static const struct of_device_id dw_hdmi_ddc_ids[] = {
	{ .compatible = "dw-hdmi-ddc", },
	{ }
};

static struct platform_driver dw_hdmi_ddc_driver = {
	.driver = {
		.name = "dw-hdmi-ddc",
		.owner = THIS_MODULE,
		.of_match_table = of_match_ptr(dw_hdmi_ddc_ids),
	},
	.probe = dw_hdmi_ddc_probe,
	.remove = dw_hdmi_ddc_remove,
};
module_platform_driver(dw_hdmi_ddc_driver);

MODULE_AUTHOR("Yakir Yang <ykk@rock-chips.com>");
MODULE_DESCRIPTION("DW HDMI DDC ASoC Interface");
MODULE_LICENSE("GPL");
MODULE_ALIAS("platform:" "dw-hdmi-ddc");
MODULE_DEVICE_TABLE(of, dw_hdmi_ddc_ids);
