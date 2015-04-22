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

#include "dw_hdmi.h"
#include "dw_hdmi_ddc.h"

static u8 hdmi_ddc_read(struct dw_hdmi *hdmi, int offset)
{
	return hdmi->read(hdmi, offset);
}

static void hdmi_ddc_write(struct dw_hdmi *hdmi, int reg, u8 val)
{
	hdmi->write(hdmi, val, reg);
}

static void hdmi_ddc_msk(struct dw_hdmi *hdmi, int reg, u8 mask, u8 val)
{
	u8 data = hdmi->read(hdmi, reg) & ~mask;

	data |= val & mask;
	hdmi->write(hdmi, data, reg);
}

void hdmi_ddc_reset(struct dw_hdmi *hdmi)
{
	hdmi_ddc_msk(hdmi, I2CM_SOFTRSTZ, m_I2CM_SOFTRST, v_I2CM_SOFTRST(0));
	usleep_range(100, 150);
}

static void hdmi_ddc_intr_enable(struct dw_hdmi *hdmi)
{
	hdmi_ddc_write(hdmi, IH_MUTE, 0x03);
	hdmi_ddc_write(hdmi, IH_MUTE_I2CM_STAT0, v_SCDC_READREQ_MUTE(0) |
		    v_I2CM_DONE_MUTE(0) | v_I2CM_ERR_MUTE(0));
	hdmi_ddc_msk(hdmi, I2CM_INT, m_I2CM_DONE_MASK, v_I2CM_DONE_MASK(0));
	hdmi_ddc_msk(hdmi, I2CM_CTLINT, m_I2CM_NACK_MASK | m_I2CM_ARB_MASK,
		     v_I2CM_NACK_MASK(0) | v_I2CM_ARB_MASK(0));
}

static void hdmi_ddc_intr_disable(struct dw_hdmi *hdmi)
{
	hdmi_ddc_msk(hdmi, IH_MUTE_I2CM_STAT0, m_I2CM_DONE_MUTE |
		     m_I2CM_ERR_MUTE, v_I2CM_DONE_MUTE(1) | v_I2CM_ERR_MUTE(1));
	hdmi_ddc_msk(hdmi, I2CM_INT, m_I2CM_DONE_MASK, v_I2CM_DONE_MASK(1));
	hdmi_ddc_msk(hdmi, I2CM_CTLINT, m_I2CM_NACK_MASK | m_I2CM_ARB_MASK,
		     v_I2CM_NACK_MASK(1) | v_I2CM_ARB_MASK(1));
	hdmi_ddc_write(hdmi, IH_MUTE, 0x00);
}

int dw_hdmi_read_edid(struct dw_hdmi *hdmi, int block, unsigned char *buff)
{
	int offset = (block % 2) * 0x80;
	bool edid_read_err = false;
	u32 trytime = 5;
	int i, n, j;
	int val;

	/* Set DDC I2C CLK which devided from DDC_CLK to 100KHz */
	hdmi_ddc_write(hdmi, I2CM_SS_SCL_HCNT_0_ADDR, 0x7a);
	hdmi_ddc_write(hdmi, I2CM_SS_SCL_LCNT_0_ADDR, 0x8d);
	hdmi_ddc_msk(hdmi, I2CM_DIV, m_I2CM_FAST_STD_MODE,
		     v_I2CM_FAST_STD_MODE(STANDARD_MODE));

	/* Enable I2C interrupt for reading edid */
	hdmi_ddc_intr_enable(hdmi);

	hdmi_ddc_write(hdmi, I2CM_SLAVE, DDC_ADDR);
	hdmi_ddc_write(hdmi, I2CM_SEGADDR, DDC_SEGMENT_ADDR);
	hdmi_ddc_write(hdmi, I2CM_SEGPTR, block >> 1);

	while (trytime--) {
		for (n = 0; n < HDMI_EDID_BLOCK_SIZE / 8; n++) {
			hdmi_ddc_write(hdmi, I2CM_ADDRESS, offset + 8 * n);

			if (block == 0)
				hdmi_ddc_msk(hdmi, I2CM_OPERATION,
					     m_I2CM_RD8, v_I2CM_RD8(1));
			else
				hdmi_ddc_msk(hdmi, I2CM_OPERATION,
					     m_I2CM_RD8_EXT, v_I2CM_RD8_EXT(1));

			i = 20;
			while (i--) {
				val = hdmi_ddc_read(hdmi, IH_I2CM_STAT0);
				if (val) {
					hdmi_ddc_write(hdmi, IH_I2CM_STAT0, val);
					break;
				}
				mdelay(1);
			}

			if (val & m_I2CM_DONE) {
				for (j = 0; j < 8; j++) {
					val = hdmi_ddc_read(hdmi, I2CM_BUF0 + j);
					buff[8 * n + j] = val;
				}
			} else {
				hdmi_ddc_reset(hdmi);
				edid_read_err = true;
				break;
			}
		}

		if (!edid_read_err)
			break;

		dev_err(hdmi->dev, "edid err, trytimes: %d\n", trytime);
	}

	/* Disable I2C interrupt */
	hdmi_ddc_intr_disable(hdmi);

	return 0;
}

static int hdmi_ddc_xfer(struct i2c_adapter *ddc, struct i2c_msg *msgs, int num)
{
	struct dw_hdmi *hdmi = container_of(ddc, struct dw_hdmi, ddc);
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

	ret = dw_hdmi_read_edid(hdmi, block, buf);
	if (ret)
		return 0;

	dev_dbg(hdmi->dev, "block :%d  num %d\n", block, num);

	return num;
}

static u32 hdmi_ddc_func(struct i2c_adapter *adapter)
{
	return I2C_FUNC_I2C | I2C_FUNC_SMBUS_EMUL;
}

static const struct i2c_algorithm hdmi_ddc_algorithm = {
	.master_xfer	= hdmi_ddc_xfer,
	.functionality	= hdmi_ddc_func,
};

int dw_hdmi_ddc_register(struct dw_hdmi *hdmi)
{
	int ret;

	hdmi->ddc.owner = THIS_MODULE;
	hdmi->ddc.class = I2C_CLASS_DDC;
	hdmi->ddc.algo = &hdmi_ddc_algorithm;
	snprintf(hdmi->ddc.name, sizeof(hdmi->ddc.name), "dw-hdmi-ddc");

	ret = i2c_add_adapter(&hdmi->ddc);
	if (ret < 0) {
		dev_err(hdmi->dev, "dw-hdmi-ddc i2c register error\n");
		return -EINVAL;
	}

	dev_dbg(hdmi->dev, "ddc module init success\n");

	return 0;
}
