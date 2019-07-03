// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright(c) 2016, Analogix Semiconductor. All rights reserved.
 *
 */
#include <linux/extcon.h>
#include <linux/gcd.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/iopoll.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/types.h>
#include <linux/workqueue.h>

#include <linux/of_gpio.h>
#include <linux/of_graph.h>
#include <linux/of_platform.h>

#include <drm/drm_atomic_helper.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_dp_helper.h>
#include <drm/drm_edid.h>
#include <drm/drm_mipi_dsi.h>

#include <video/display_timing.h>

#include "anx7625.h"

/*
 * there is a sync issue while access I2C register between AP(CPU) and
 * internal firmware(OCM), to avoid the race condition, AP should access
 * the reserved slave address before slave address occurs changes.
 */
static void i2c_access_workaround(struct anx7625_data *ctx,
		struct i2c_client *client)
{
	u8 offset;
	struct device *dev = &client->dev;
	struct i2c_client *last_client = ctx->last_client;
	s32 ret;

	if (client != last_client) {
		ctx->last_client = client;

		if (client == ctx->i2c.tcpc_client)
			offset = RSVD_00_ADDR;
		else if (client == ctx->i2c.tx_p0_client)
			offset = RSVD_D1_ADDR;
		else if (client == ctx->i2c.tx_p1_client)
			offset = RSVD_60_ADDR;
		else if (client == ctx->i2c.rx_p0_client)
			offset = RSVD_39_ADDR;
		else if (client == ctx->i2c.rx_p1_client)
			offset = RSVD_7F_ADDR;
		else
			offset = RSVD_00_ADDR;

		ret = i2c_smbus_write_byte_data(client, offset, 0x00);
		if (ret < 0)
			DRM_DEV_ERROR(dev,
				"failed to write i2c id=%x\n:%x",
				client->addr, offset);
	}

}

static u8 anx7625_reg_read(struct anx7625_data *ctx,
		struct i2c_client *client, u8 reg_addr)
{
	s32 ret;
	struct device *dev = &client->dev;

	i2c_access_workaround(ctx, client);

	ret = i2c_smbus_read_byte_data(client, reg_addr);
	if (ret < 0) {
		DRM_DEV_ERROR(dev, "read i2c failed id=%x:%x\n",
			client->addr, reg_addr);
		return 0;
	}

	return (u8)ret;
}

static u8 anx7625_reg_block_read(struct anx7625_data *ctx,
		struct i2c_client *client, u8 reg_addr, u8 len, u8 *buf)
{
	s32 ret;
	struct device *dev = &client->dev;

	i2c_access_workaround(ctx, client);

	ret = i2c_smbus_read_i2c_block_data(client, reg_addr, len, buf);
	if (ret < 0) {
		DRM_DEV_ERROR(dev, "read i2c block failed id=%x:%x\n",
			client->addr, reg_addr);
		return 1;
	}

	return 0;
}

static u8 anx7625_reg_write(struct anx7625_data *ctx,
		struct i2c_client *client, u8 reg_addr, u8 reg_val)
{
	s32 ret;
	struct device *dev = &client->dev;

	i2c_access_workaround(ctx, client);

	ret = i2c_smbus_write_byte_data(client, reg_addr, reg_val);

	if (ret < 0) {
		DRM_DEV_ERROR(dev, "failed to write i2c id=%x\n:%x",
				client->addr, reg_addr);
		return 1;
	}

	return 0;
}

static u8 anx7625_write_or(struct anx7625_data *ctx,
		struct i2c_client *client, u8 offset, u8 mask)
{
	return anx7625_reg_write(ctx, client, offset,
		(anx7625_reg_read(ctx, client, offset)
		| (mask)));
}

static u8 anx7625_write_and(struct anx7625_data *ctx,
		struct i2c_client *client, u8 offset, u8 mask)
{
	return anx7625_reg_write(ctx, client, offset,
		(anx7625_reg_read(ctx, client, offset)
		&(mask)));
}

static u8 anx7625_write_and_or(struct anx7625_data *ctx,
		struct i2c_client *client, u8 offset, u8 and_mask, u8 or_mask)
{
	return anx7625_reg_write(ctx, client, offset,
		((anx7625_reg_read(ctx, client, offset))
		&and_mask) | (or_mask));
}

static void anx7625_config_bit_matrix(struct anx7625_data *ctx)
{
	int i;

	anx7625_reg_write(ctx, ctx->i2c.tx_p2_client,
			AUDIO_CONTROL_REGISTER, 0x80);
	for (i = 0; i < 13; i++)
		anx7625_reg_write(ctx, ctx->i2c.tx_p2_client,
				VIDEO_BIT_MATRIX_12 + i,
				0x18 + i);
}

static u8 anx7625_read_ctrl_status_p0(struct anx7625_data *ctx)
{
	return anx7625_reg_read(ctx, ctx->i2c.rx_p0_client, AP_AUX_CTRL_STATUS);
}

static u8 wait_aux_op_finish(struct anx7625_data *ctx)
{
	u8 val, err_flag;
	int ret;
	struct device *dev = &ctx->client->dev;

	err_flag = 0;
	ret = readx_poll_timeout(anx7625_read_ctrl_status_p0,
			ctx, val,
			!(val&AP_AUX_CTRL_OP_EN), 2000,
			2000 * 150);
	if (ret) {
		DRM_DEV_ERROR(dev, "aux operation failed!\n");
		err_flag = 1;
	} else {
		val = anx7625_reg_read(ctx, ctx->i2c.rx_p0_client,
				AP_AUX_CTRL_STATUS);
		if (val & 0x0F) {
			DRM_DEV_ERROR(dev, "aux status %02x\n", val);
			err_flag = 1;
		}
	}

	return err_flag;
}

static u8 write_dpcd_addr(struct anx7625_data *ctx,
		u8 addrh, u8 addrm, u8 addrl)
{
	u8 ret;

	ret = anx7625_reg_write(ctx, ctx->i2c.rx_p0_client,
			AP_AUX_ADDR_7_0, (u8)addrl);
	ret |= anx7625_reg_write(ctx, ctx->i2c.rx_p0_client,
			AP_AUX_ADDR_15_8, (u8)addrm);
	ret |= anx7625_reg_write(ctx, ctx->i2c.rx_p0_client,
			AP_AUX_ADDR_19_16, (u8)addrh);

	return ret;
}

static u8 sp_tx_aux_dpcdread_bytes(struct anx7625_data *ctx,
		u8 addrh, u8 addrm,
		u8 addrl, u8 cCount,
		u8 *pBuf)
{
	u8 c;
	u8 ret;
	struct device *dev = &ctx->client->dev;

	if (WARN_ON(cCount > (size_t)MAX_DPCD_BUFFER_SIZE))
		return -E2BIG;

	/* command and length */
	c = ((cCount - 1) << 4) | 0x09;
	ret = anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, AP_AUX_COMMAND, c);
	/* address */
	ret |= write_dpcd_addr(ctx, addrh, addrm, addrl);
	/* aux en */
	ret |= anx7625_write_or(ctx, ctx->i2c.rx_p0_client, AP_AUX_CTRL_STATUS,
			AP_AUX_CTRL_OP_EN);
	if (ret != 0) {
		DRM_DEV_ERROR(dev, "aux enable failed.\n");
		return ret;
	}

	usleep_range(2000, 2100);

	ret = wait_aux_op_finish(ctx);
	if (ret != 0) {
		DRM_DEV_ERROR(dev, "aux read failed\n");
		return ret;
	}

	anx7625_reg_block_read(ctx, ctx->i2c.rx_p0_client, AP_AUX_BUFF_START,
			cCount, pBuf);

	return 0;
}

static void sp_tx_pclk_calc(struct anx7625_data *ctx,
		ulong hbr_rbr, unsigned long *pclk,
		unsigned long *M_val, unsigned long *N_val)
{
	*M_val = (anx7625_reg_read(ctx, ctx->i2c.tx_p0_client, M_VID_2) << 16) |
		(anx7625_reg_read(ctx, ctx->i2c.tx_p0_client, M_VID_1) << 8) |
		anx7625_reg_read(ctx, ctx->i2c.tx_p0_client, M_VID_0);

	*N_val = (anx7625_reg_read(ctx, ctx->i2c.tx_p0_client, N_VID_2) << 16) |
		(anx7625_reg_read(ctx, ctx->i2c.tx_p0_client, N_VID_1) << 8) |
		anx7625_reg_read(ctx, ctx->i2c.tx_p0_client, N_VID_0);

	if (*N_val == 0)
		*pclk = 0;
	else
		*pclk = (hbr_rbr * (*M_val)) / (*N_val);
}

static int anx7625_tx_show(struct seq_file *s, void *arg)
{
	struct drm_info_node *node = s->private;
	struct anx7625_data *ctx = (struct anx7625_data *)node->info_ent->data;
	u8 c;
	u32 h_res, h_act, v_res, v_act;
	u32 h_fp, h_sw, h_bp, v_fp, v_sw, v_bp;
	u32 bw;
	ulong refresh_rate;
	ulong pclk;
	ulong M_val;
	ulong N_val;

	seq_puts(s, "\n******* SP Video Information ********\n");

	c = anx7625_reg_read(ctx, ctx->i2c.tx_p0_client,
			SP_TX_LANE_COUNT_SET_REG);
	seq_printf(s, "Lane Count = %02X\n", c);

	bw = anx7625_reg_read(ctx, ctx->i2c.tx_p0_client,
			SP_TX_LINK_BW_SET_REG) * 27000;
	seq_printf(s, "BW = %d\n", bw);

	sp_tx_pclk_calc(ctx, drm_dp_bw_code_to_link_rate(bw) * 27,
			&pclk, &M_val, &N_val);
	seq_printf(s, "M=%lu, N=%lu, PCLK=%d MHz\n", M_val, N_val, (uint)pclk);

	v_res = (anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
				SP_TX_TOTAL_LINE_STA_H) << 8) |
			anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
					SP_TX_TOTAL_LINE_STA_L);
	v_act = (anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
				SP_TX_ACT_LINE_STA_H) << 8) |
			anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
					SP_TX_ACT_LINE_STA_L);
	h_res = (anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
				SP_TX_TOTAL_PIXEL_STA_H) << 8) |
			anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
					SP_TX_TOTAL_PIXEL_STA_L);
	h_act = (anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
				SP_TX_ACT_PIXEL_STA_H) << 8) |
			anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
					SP_TX_ACT_PIXEL_STA_L);
	h_fp = (anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
				SP_TX_H_F_PORCH_STA_H) << 8) |
			anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
					SP_TX_H_F_PORCH_STA_L);
	h_sw = (anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
				SP_TX_H_SYNC_STA_H) << 8) |
			anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
					SP_TX_H_SYNC_STA_L);
	h_bp = (anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
				SP_TX_H_B_PORCH_STA_H) << 8) |
			anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
					SP_TX_H_B_PORCH_STA_L);
	v_fp = anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
			SP_TX_V_F_PORCH_STA);
	v_sw = anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
			SP_TX_V_SYNC_STA);
	v_bp = anx7625_reg_read(ctx, ctx->i2c.tx_p2_client,
			SP_TX_V_B_PORCH_STA);

	seq_printf(s, "Total resolution is %d*%d\n", h_res, v_res);
	seq_printf(s, "HF=%d, HSW=%d, HBP=%d\n", h_fp, h_sw, h_bp);
	seq_printf(s, "VF=%d, VSW=%d, VBP=%d\n", v_fp, v_sw, v_bp);
	seq_printf(s, "Active resolution is %d * %d", h_act, v_act);

	if (h_res == 0 || v_res == 0)
		refresh_rate = 0;
	else
		refresh_rate = (((pclk * 1000) / h_res) * 1000) / v_res;
	seq_printf(s, "   @ %ldHz\n", refresh_rate);

	c = anx7625_reg_read(ctx, ctx->i2c.tx_p0_client, SP_TX_VID_CTRL);
	if ((c & DP_TEST_COLOR_FORMAT_MASK) == DP_COLOR_FORMAT_RGB)
		seq_puts(s, "ColorSpace: RGB,");
	else if ((c & DP_TEST_COLOR_FORMAT_MASK) == DP_COLOR_FORMAT_YCbCr422)
		seq_puts(s, "ColorSpace: YCbCr422,");
	else if ((c & DP_TEST_COLOR_FORMAT_MASK) == DP_COLOR_FORMAT_YCbCr444)
		seq_puts(s, "ColorSpace: YCbCr444,");

	if ((c & SP_TX_BPC_MASK) == SP_TX_BPC_6)
		seq_puts(s, "6 BPC\n");
	else if ((c & SP_TX_BPC_MASK) == SP_TX_BPC_8)
		seq_puts(s, "8 BPC\n");
	else if ((c & SP_TX_BPC_MASK) == SP_TX_BPC_10)
		seq_puts(s, "10 BPC\n");
	else if ((c & SP_TX_BPC_MASK) == SP_TX_BPC_12)
		seq_puts(s, "12 BPC\n");

	seq_puts(s, "\n*************************************\n");

	return 0;
}

static struct drm_info_list anx7625_drm_debugfs_files[] = {
	{"anx7625_tx_show", anx7625_tx_show, 0},
};

static void anx7625_remove_drm_debug_fs(struct anx7625_data *ctx,
		struct drm_connector *connector)
{
	int nb_files = ARRAY_SIZE(anx7625_drm_debugfs_files);

	drm_debugfs_remove_files(anx7625_drm_debugfs_files, nb_files,
			connector->dev->primary);
}

static int anx7625_create_drm_debug_fs(struct anx7625_data *ctx,
		struct drm_connector *connector)
{
	int i;
	struct drm_minor *minor = connector->dev->primary;
	int nb_files = ARRAY_SIZE(anx7625_drm_debugfs_files);

	for (i = 0; i < nb_files; i++)
		anx7625_drm_debugfs_files[i].data = ctx;

	return drm_debugfs_create_files(anx7625_drm_debugfs_files,
			nb_files,
			minor->debugfs_root, minor);
}

static void anx7625_video_mute_control(struct anx7625_data *ctx,
		u8 status)
{
	if (status) { /* mute on */
		/* set mute flag */
		anx7625_write_or(ctx, ctx->i2c.rx_p0_client,
				AP_AV_STATUS, AP_MIPI_MUTE);
		/* clear mipi RX en */
		anx7625_write_and(ctx, ctx->i2c.rx_p0_client,
				AP_AV_STATUS, ~AP_MIPI_RX_EN);
	} else { /* mute off */
		/* clear mute flag */
		anx7625_write_and(ctx, ctx->i2c.rx_p0_client,
				AP_AV_STATUS, ~AP_MIPI_MUTE);
		/* set MIPI RX  EN */
		anx7625_write_or(ctx, ctx->i2c.rx_p0_client,
				AP_AV_STATUS, AP_MIPI_RX_EN);
	}
}

static void anx7625_config_audio_input(struct anx7625_data *ctx)
{
	/* channel num */
	anx7625_reg_write(ctx, ctx->i2c.tx_p2_client, AUDIO_CHANNEL_STATUS_6,
		I2S_CH_2 << 5);
	/* layout */
	/* as I2S channel is 2, no need to set layout */

	/* FS */
	anx7625_write_and_or(ctx, ctx->i2c.tx_p2_client,
			AUDIO_CHANNEL_STATUS_4, 0xf0, AUDIO_FS_48K);
	/* word length */
	anx7625_write_and_or(ctx, ctx->i2c.tx_p2_client,
			AUDIO_CHANNEL_STATUS_5, 0xf0, AUDIO_W_LEN_24_24MAX);
	/* I2S */
	anx7625_write_or(ctx, ctx->i2c.tx_p2_client,
			AUDIO_CHANNEL_STATUS_6, I2S_SLAVE_MODE);
	anx7625_write_and(ctx, ctx->i2c.tx_p2_client,
			AUDIO_CONTROL_REGISTER, ~TDM_TIMING_MODE);
	/* audio change flag */
	anx7625_write_or(ctx, ctx->i2c.rx_p0_client,
			AP_AV_STATUS, AP_AUDIO_CHG);

}

/* reduction of fraction a/b */
static void anx7625_reduction_of_a_fraction(unsigned long *a, unsigned long *b)
{
	unsigned long  gcd_num;
	unsigned long  tmp_a, tmp_b;
	u32 i = 1;

	gcd_num = gcd(*a, *b);
	*a /= gcd_num;
	*b /= gcd_num;

	tmp_a = *a;
	tmp_b = *b;

	while ((*a > MAX_UNSIGNED_24BIT) || (*b > MAX_UNSIGNED_24BIT)) {
		i++;
		*a = tmp_a / i;
		*b = tmp_b / i;
	}

	/*
	 * in the end, make a, b larger to have higher ODFC PLL
	 * output frequency accuracy
	 */
	while ((*a < MAX_UNSIGNED_24BIT) && (*b < MAX_UNSIGNED_24BIT)) {
		*a <<= 1;
		*b <<= 1;
	}

	*a >>= 1;
	*b >>= 1;
}

static u8 anx7625_calculate_m_n(u32 pixelclock,
		unsigned long *m, unsigned long *n, u8 *post_divider)
{
	if (pixelclock > PLL_OUT_FREQ_ABS_MAX / POST_DIVIDER_MIN) {
		/* pixel clock frequency is too high */
		DRM_ERROR("pixelclock too high, act(%d), maximum(%lu)\n",
				pixelclock,
				PLL_OUT_FREQ_ABS_MAX / POST_DIVIDER_MIN);
		return 1;
	}

	if (pixelclock < PLL_OUT_FREQ_ABS_MIN / POST_DIVIDER_MAX) {
		/* pixel clock frequency is too low */
		DRM_ERROR("pixelclock too low, act(%d), maximum(%lu)\n",
				pixelclock,
				PLL_OUT_FREQ_ABS_MIN / POST_DIVIDER_MAX);
		return 1;
	}

	*post_divider = 1;

	for (*post_divider = 1;
		pixelclock < (PLL_OUT_FREQ_MIN / (*post_divider));)
		*post_divider += 1;

	if (*post_divider > POST_DIVIDER_MAX) {
		for (*post_divider = 1;
			(pixelclock <
			 (PLL_OUT_FREQ_ABS_MIN / (*post_divider)));)
			*post_divider += 1;

		if (*post_divider > POST_DIVIDER_MAX) {
			DRM_ERROR("cannot find property post_divider(%d)\n",
					*post_divider);
			return 1;
		}
	}

	/* patch to improve the accuracy */
	if (*post_divider == 7) {
		/* 27,000,000 is not divisible by 7 */
		*post_divider = 8;
	} else if (*post_divider == 11) {
		/* 27,000,000 is not divisible by 11 */
		*post_divider = 12;
	} else if ((*post_divider == 13) || (*post_divider == 14)) {
		/*27,000,000 is not divisible by 13 or 14*/
		*post_divider = 15;
	}

	if (pixelclock * (*post_divider) > PLL_OUT_FREQ_ABS_MAX) {
		DRM_ERROR("act clock(%u) large than maximum(%lu)\n",
				pixelclock * (*post_divider),
				PLL_OUT_FREQ_ABS_MAX);
		return 1;
	}


	*m = pixelclock;
	*n = XTAL_FRQ / (*post_divider);

	anx7625_reduction_of_a_fraction(m, n);

	return 0;
}

static void anx7625_odfc_config(struct anx7625_data *ctx,
		u8 post_divider)
{
	/* config input reference clock frequency 27MHz/19.2MHz */
	anx7625_write_and(ctx, ctx->i2c.rx_p1_client, MIPI_DIGITAL_PLL_16,
		~(REF_CLK_27000kHz << MIPI_FREF_D_IND));
	anx7625_write_or(ctx, ctx->i2c.rx_p1_client, MIPI_DIGITAL_PLL_16,
		(REF_CLK_27000kHz << MIPI_FREF_D_IND));
	/* post divider */
	anx7625_write_and(ctx, ctx->i2c.rx_p1_client, MIPI_DIGITAL_PLL_8, 0x0f);
	anx7625_write_or(ctx, ctx->i2c.rx_p1_client, MIPI_DIGITAL_PLL_8,
		post_divider << 4);

	/* add patch for MIS2-125 (5pcs ANX7625 fail ATE MBIST test) */
	anx7625_write_and(ctx, ctx->i2c.rx_p1_client, MIPI_DIGITAL_PLL_7,
	~MIPI_PLL_VCO_TUNE_REG_VAL);

	/* reset ODFC PLL */
	anx7625_write_and(ctx, ctx->i2c.rx_p1_client, MIPI_DIGITAL_PLL_7,
		~MIPI_PLL_RESET_N);
	anx7625_write_or(ctx, ctx->i2c.rx_p1_client, MIPI_DIGITAL_PLL_7,
		MIPI_PLL_RESET_N);
}

static u8 anx7625_dsi_video_timing_config(struct anx7625_data *ctx)
{
	struct device *dev = &ctx->client->dev;
	unsigned long m, n;
	u16 htotal;
	u8 ret;
	u8 post_divider = 0;

	ret = anx7625_calculate_m_n(ctx->dt.pixelclock.min * 1000,
			&m, &n, &post_divider);

	if (ret != 0) {
		DRM_ERROR("cannot get property m n value.\n");
		return ret;
	}

	DRM_DEV_DEBUG_DRIVER(dev, "compute M(%lu), N(%lu), divider(%d).\n",
		       m, n, post_divider);

	/* configure pixel clock */
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, PIXEL_CLOCK_L,
		(ctx->dt.pixelclock.min / 1000) & 0xFF);
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, PIXEL_CLOCK_H,
		(ctx->dt.pixelclock.min / 1000) >> 8);
	/* lane count */
	anx7625_write_and(ctx, ctx->i2c.rx_p1_client, MIPI_LANE_CTRL_0, 0xfc);
	if (ctx->pdata.dsi_lanes)
		anx7625_write_or(ctx, ctx->i2c.rx_p1_client, MIPI_LANE_CTRL_0,
			(ctx->pdata.dsi_lanes - 1));
	else
		anx7625_write_or(ctx, ctx->i2c.rx_p1_client,
				MIPI_LANE_CTRL_0, 3);

	/* Htotal */
	htotal = ctx->dt.hactive.min + ctx->dt.hfront_porch.min +
		ctx->dt.hback_porch.min + ctx->dt.hsync_len.min;
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client,
			HORIZONTAL_TOTAL_PIXELS_L, htotal & 0xFF);
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client,
			HORIZONTAL_TOTAL_PIXELS_H, htotal >> 8);
	/* Hactive */
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client,
			HORIZONTAL_ACTIVE_PIXELS_L, ctx->dt.hactive.min & 0xFF);
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client,
			HORIZONTAL_ACTIVE_PIXELS_H, ctx->dt.hactive.min >> 8);
	/* HFP */
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client, HORIZONTAL_FRONT_PORCH_L,
		ctx->dt.hfront_porch.min);
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client, HORIZONTAL_FRONT_PORCH_H,
		ctx->dt.hfront_porch.min >> 8);
	/* HWS */
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client, HORIZONTAL_SYNC_WIDTH_L,
		ctx->dt.hsync_len.min);
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client, HORIZONTAL_SYNC_WIDTH_H,
		ctx->dt.hsync_len.min >> 8);
	/* HBP */
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client, HORIZONTAL_BACK_PORCH_L,
		ctx->dt.hback_porch.min);
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client, HORIZONTAL_BACK_PORCH_H,
		ctx->dt.hback_porch.min >> 8);
	/* Vactive */
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client, ACTIVE_LINES_L,
		ctx->dt.vactive.min);
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client, ACTIVE_LINES_H,
		ctx->dt.vactive.min  >> 8);
	/* VFP */
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client, VERTICAL_FRONT_PORCH,
		ctx->dt.vfront_porch.min);
	/* VWS */
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client, VERTICAL_SYNC_WIDTH,
		ctx->dt.vsync_len.min);
	/* VBP */
	anx7625_reg_write(ctx, ctx->i2c.rx_p2_client, VERTICAL_BACK_PORCH,
		ctx->dt.vback_porch.min);
	/* M value */
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client, MIPI_PLL_M_NUM_23_16,
		(m >> 16) & 0xff);
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client, MIPI_PLL_M_NUM_15_8,
		(m >> 8) & 0xff);
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client, MIPI_PLL_M_NUM_7_0,
		(m & 0xff));
	/* N value */
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client, MIPI_PLL_N_NUM_23_16,
		(n >> 16) & 0xff);
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client, MIPI_PLL_N_NUM_15_8,
		(n >> 8) & 0xff);
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client, MIPI_PLL_N_NUM_7_0,
		(n & 0xff));
	/* diff */
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client, MIPI_DIGITAL_ADJ_1, 0x37);

	anx7625_odfc_config(ctx, post_divider - 1);

	return 0;
}

static void  anx7625_swap_dsi_lane3(struct anx7625_data *ctx)
{
	u8  RegValue;

	/* swap MIPI-DSI data lane 3 P and N */
	RegValue = anx7625_reg_read(ctx, ctx->i2c.rx_p1_client, MIPI_SWAP);
	RegValue |= (1 << MIPI_SWAP_CH3);
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client, MIPI_SWAP, RegValue);
}

static u8 anx7625_api_dsi_config(struct anx7625_data *ctx)

{
	u8  RegValue, ret;

	/* swap MIPI-DSI data lane 3 P and N */
	anx7625_swap_dsi_lane3(ctx);

	/* DSI clock settings */
	RegValue = (0 << MIPI_HS_PWD_CLK) |
		(0 << MIPI_HS_RT_CLK)  |
		(0 << MIPI_PD_CLK)     |
		(1 << MIPI_CLK_RT_MANUAL_PD_EN) |
		(1 << MIPI_CLK_HS_MANUAL_PD_EN) |
		(0 << MIPI_CLK_DET_DET_BYPASS)  |
		(0 << MIPI_CLK_MISS_CTRL)       |
		(0 << MIPI_PD_LPTX_CH_MANUAL_PD_EN);
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client,
			MIPI_PHY_CONTROL_3, RegValue);

	/*
	 * Decreased HS prepare timing delay from 160ns to 80ns work with
	 *     a) Dragon board 810 series (Qualcomm AP)
	 *     b) Moving Pixel DSI source (PG3A pattern generator +
	 *	P332 D-PHY Probe) default D-PHY timing
	 *	5ns/step
	 */
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client, MIPI_TIME_HS_PRPR, 0x10);

	anx7625_write_or(ctx, ctx->i2c.rx_p1_client, MIPI_DIGITAL_PLL_18,
		SELECT_DSI<<MIPI_DPI_SELECT); /* enable DSI mode*/

	ret = anx7625_dsi_video_timing_config(ctx);
	if (ret != 0) {
		DRM_ERROR("dsi video timing config failed\n");
		return ret;
	}

	/* toggle m, n ready */
	anx7625_write_and(ctx, ctx->i2c.rx_p1_client, MIPI_DIGITAL_PLL_6,
		~(MIPI_M_NUM_READY | MIPI_N_NUM_READY));
	usleep_range(1000, 1100);
	anx7625_write_or(ctx, ctx->i2c.rx_p1_client, MIPI_DIGITAL_PLL_6,
		MIPI_M_NUM_READY | MIPI_N_NUM_READY);

	/* configure integer stable register */
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client,
			MIPI_VIDEO_STABLE_CNT, 0x02);
	/* power on MIPI RX */
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client, MIPI_LANE_CTRL_10, 0x00);
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client, MIPI_LANE_CTRL_10, 0x80);
	usleep_range(10000, 11000);

	return 0;
}

static void anx7625_dsi_config(struct anx7625_data *ctx)
{
	struct device *dev = &ctx->client->dev;
	u8 ret;

	DRM_DEV_DEBUG_DRIVER(dev, "config dsi.\n");

	/* DSC disable */
	anx7625_write_and(ctx, ctx->i2c.rx_p0_client, R_DSC_CTRL_0, ~DSC_EN);

	ret = anx7625_api_dsi_config(ctx);

	if (ret == 0) {
		/* set MIPI RX  EN */
		anx7625_write_or(ctx, ctx->i2c.rx_p0_client,
				AP_AV_STATUS, AP_MIPI_RX_EN);
		/* clear mute flag */
		anx7625_write_and(ctx, ctx->i2c.rx_p0_client,
				AP_AV_STATUS, ~AP_MIPI_MUTE);
		DRM_DEV_DEBUG_DRIVER(dev, "success to config DSI\n");
	}
}

static void anx7625_api_dpi_config(struct anx7625_data *ctx)
{
	u16 freq = ctx->dt.pixelclock.min / 1000;

	/* configure pixel clock */
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client,
			PIXEL_CLOCK_L, freq & 0xFF);
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client,
			PIXEL_CLOCK_H, (freq >> 8));

	/* set DPI mode */
	/* set to DPI PLL module sel */
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client,
			MIPI_DIGITAL_PLL_9, 0x20);
	/* power down MIPI */
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client,
			MIPI_LANE_CTRL_10, 0x08);
	/* enable DPI mode */
	anx7625_reg_write(ctx, ctx->i2c.rx_p1_client,
			MIPI_DIGITAL_PLL_18, 0x1C);
	/* set first edge */
	anx7625_reg_write(ctx, ctx->i2c.tx_p2_client,
			VIDEO_CONTROL_0, 0x05);
}

static void anx7625_dpi_config(struct anx7625_data *ctx)
{
	struct device *dev = &ctx->client->dev;

	DRM_DEV_DEBUG_DRIVER(dev, "config dpi\n");

	/* DSC disable */
	anx7625_write_and(ctx, ctx->i2c.rx_p0_client, R_DSC_CTRL_0, ~DSC_EN);

	anx7625_config_bit_matrix(ctx);

	anx7625_api_dpi_config(ctx);

	/* set MIPI RX  EN */
	anx7625_write_or(ctx, ctx->i2c.rx_p0_client,
			AP_AV_STATUS, AP_MIPI_RX_EN);
	/* clear mute flag */
	anx7625_write_and(ctx, ctx->i2c.rx_p0_client,
			AP_AV_STATUS, ~AP_MIPI_MUTE);
}

const u8 ANX_OUI[3] = { 0x00, 0x22, 0xB9 };
static u8 is_anx_dongle(struct anx7625_data *ctx)
{
	u8 buf[3];

	/* 0x0500~0x0502: BRANCH_IEEE_OUI */
	sp_tx_aux_dpcdread_bytes(ctx, 0x00, 0x05, 0x00, sizeof(buf), buf);
	if (memcmp(buf, ANX_OUI, sizeof(buf)) == 0)
		return 1;

	return 0;
}

static void sp_tx_get_rx_bw(struct anx7625_data *ctx, u8 *bw)
{
	u8 data_buf[4];
	/*
	 * When ANX dongle connected, if CHIP_ID = 0x7750, bandwidth is 6.75G,
	 * because ANX7750 DPCD 0x052x was not available.
	 */
	if (is_anx_dongle(ctx)) {
		sp_tx_aux_dpcdread_bytes(ctx, 0x00, 0x05, 0x03, 0x04, data_buf);
		if ((data_buf[0] == 0x37) && (data_buf[1] == 0x37)
			&& (data_buf[2] == 0x35) && (data_buf[3] == 0x30)) {
			/* 0x19 : 6.75G */
			*bw = 0x19;
		} else {
			sp_tx_aux_dpcdread_bytes(ctx, 0x00, 0x05, 0x21, 1, bw);
			/*
			 * some ANX dongle read out value 0,
			 * retry standard register.
			 */
			if (((*bw) == 0) || ((*bw) == 0xff))
				sp_tx_aux_dpcdread_bytes(ctx, 0x00, 0x00,
					DPCD_MAX_LINK_RATE,
					1, bw);
		}
	} else
		sp_tx_aux_dpcdread_bytes(ctx, 0x00, 0x00,
			DPCD_MAX_LINK_RATE, 1, bw);
}

static void anx7625_dp_start(struct anx7625_data *ctx)
{
	if (!ctx->display_timing_valid) {
		DRM_ERROR("mipi drm haven't set display timing yet.\n");
		return;
	}

	anx7625_config_audio_input(ctx);

	if (ctx->pdata.dsi_supported)
		anx7625_dsi_config(ctx);
	else
		anx7625_dpi_config(ctx);
}

static void anx7625_dp_stop(struct anx7625_data *ctx)
{
	struct device *dev = &ctx->client->dev;

	DRM_DEV_DEBUG_DRIVER(dev, "stop dp output\n");

	/*
	 * video disable: 0x72:08 bit 7 = 0;
	 * audio disable: 0x70:87 bit 0  = 0;
	 */
	anx7625_write_and(ctx, ctx->i2c.tx_p0_client, 0x87, 0xfe);
	anx7625_write_and(ctx, ctx->i2c.tx_p2_client, 0x08, 0x7f);

	anx7625_video_mute_control(ctx, 1);
}

static void sp_tx_rst_aux(struct anx7625_data *ctx)
{
	anx7625_write_or(ctx, ctx->i2c.tx_p2_client, RST_CTRL2, AUX_RST);
	anx7625_write_and(ctx, ctx->i2c.tx_p2_client, RST_CTRL2, ~AUX_RST);
}

static u8 sp_tx_aux_wr(struct anx7625_data *ctx, u8 offset)
{
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client,
			AP_AUX_BUFF_START, offset);
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, AP_AUX_COMMAND, 0x04);
	anx7625_write_or(ctx, ctx->i2c.rx_p0_client,
			AP_AUX_CTRL_STATUS, AP_AUX_CTRL_OP_EN);
	return wait_aux_op_finish(ctx);
}

static u8 sp_tx_aux_rd(struct anx7625_data *ctx, u8 len_cmd)
{
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, AP_AUX_COMMAND, len_cmd);
	anx7625_write_or(ctx, ctx->i2c.rx_p0_client,
			AP_AUX_CTRL_STATUS, AP_AUX_CTRL_OP_EN);
	return wait_aux_op_finish(ctx);
}

static u8 sp_tx_get_edid_block(struct anx7625_data *ctx)
{
	u8 c = 0;
	struct device *dev = &ctx->client->dev;

	sp_tx_aux_wr(ctx, 0x7e);
	sp_tx_aux_rd(ctx, 0x01);
	c = anx7625_reg_read(ctx, ctx->i2c.rx_p0_client, AP_AUX_BUFF_START);
	DRM_DEV_DEBUG_DRIVER(dev, " EDID Block = %d\n", (int)(c + 1));

	if (c > 3)
		c = 1;

	return c;
}

static u8 edid_read(struct anx7625_data *ctx,
		u8 offset, u8 *pblock_buf)
{
	u8 c, cnt = 0;
	struct device *dev = &ctx->client->dev;

	c = 0;
	for (cnt = 0; cnt < 3; cnt++) {
		sp_tx_aux_wr(ctx, offset);
		/* set I2C read com 0x01 mot = 0 and read 16 bytes */
		c = sp_tx_aux_rd(ctx, 0xf1);

		if (c == 1) {
			sp_tx_rst_aux(ctx);
			DRM_DEV_DEBUG_DRIVER(dev, "edid read failed, reset!\n");
			cnt++;
		} else {
			anx7625_reg_block_read(ctx, ctx->i2c.rx_p0_client,
					AP_AUX_BUFF_START,
					MAX_DPCD_BUFFER_SIZE, pblock_buf);
			return 0;
		}
	}

	return 1;

}

static u8 segments_edid_read(struct anx7625_data *ctx,
		u8 segment, u8 *buf, u8 offset)
{
	u8 c, cnt = 0;
	struct device *dev = &ctx->client->dev;

	/* write address only */
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, AP_AUX_ADDR_7_0, 0x30);
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, AP_AUX_COMMAND, 0x04);
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, AP_AUX_CTRL_STATUS,
		AP_AUX_CTRL_ADDRONLY | AP_AUX_CTRL_OP_EN);

	wait_aux_op_finish(ctx);
	/* write segment address */
	sp_tx_aux_wr(ctx, segment);
	/* data read */
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, AP_AUX_ADDR_7_0, 0x50);

	for (cnt = 0; cnt < 3; cnt++) {
		sp_tx_aux_wr(ctx, offset);
		/* set I2C read com 0x01 mot = 0 and read 16 bytes */
		c = sp_tx_aux_rd(ctx, 0xf1);

		if (c == 1) {
			sp_tx_rst_aux(ctx);
			DRM_DEV_ERROR(dev, "segment read failed, reset!\n");
			cnt++;
		} else {
			anx7625_reg_block_read(ctx, ctx->i2c.rx_p0_client,
					AP_AUX_BUFF_START,
					MAX_DPCD_BUFFER_SIZE, buf);
			return 0;
		}
	}

	return 1;
}

static u8 sp_tx_edid_read(struct anx7625_data *ctx,
		u8 *pedid_blocks_buf)
{
	u8 offset, edid_pos;
	u8 count, blocks_num;
	u8 pblock_buf[MAX_DPCD_BUFFER_SIZE];
	u8 i, j;
	u8 g_edid_break = 0;
	struct device *dev = &ctx->client->dev;

	/* address initial */
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, AP_AUX_ADDR_7_0, 0x50);
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, AP_AUX_ADDR_15_8, 0);
	anx7625_write_and(ctx, ctx->i2c.rx_p0_client, AP_AUX_ADDR_19_16, 0xf0);

	blocks_num = sp_tx_get_edid_block(ctx);

	count = 0;

	do {
		switch (count) {
		case 0:
		case 1:
			for (i = 0; i < 8; i++) {
				offset = (i + count * 8) * MAX_DPCD_BUFFER_SIZE;
				g_edid_break = edid_read(ctx, offset,
						pblock_buf);

				if (g_edid_break == 1)
					break;

				memcpy(&pedid_blocks_buf[offset],
						pblock_buf,
						MAX_DPCD_BUFFER_SIZE);
			}

			break;
		case 2:
			offset = 0x00;

			for (j = 0; j < 8; j++) {
				edid_pos = (j + count * 8) *
					MAX_DPCD_BUFFER_SIZE;

				if (g_edid_break == 1)
					break;

				segments_edid_read(ctx, count / 2,
						pblock_buf, offset);
				memcpy(&pedid_blocks_buf[edid_pos],
						pblock_buf,
						MAX_DPCD_BUFFER_SIZE);
				offset = offset + 0x10;
			}

			break;
		case 3:
			offset = 0x80;

			for (j = 0; j < 8; j++) {
				edid_pos = (j + count * 8) *
					MAX_DPCD_BUFFER_SIZE;
				if (g_edid_break == 1)
					break;

				segments_edid_read(ctx, count / 2,
						pblock_buf, offset);
				memcpy(&pedid_blocks_buf[edid_pos],
						pblock_buf,
						MAX_DPCD_BUFFER_SIZE);
				offset = offset + 0x10;
			}

			break;
		default:
			break;
		}

		count++;

	} while (blocks_num >= count);

	/* check edid data */
	if (drm_edid_is_valid((struct edid *)pedid_blocks_buf) == false)
		DRM_DEV_ERROR(dev, "WARNING! edid check failed!\n");

	/* reset aux channel */
	sp_tx_rst_aux(ctx);

	return blocks_num;
}

static void anx7625_power_on(struct anx7625_data *ctx)
{
	struct device *dev = &ctx->client->dev;

	if (ctx->pdata.low_power_mode) {
		/* power on pin enable */
		gpio_set_value(ctx->pdata.gpio_p_on, 1);
		usleep_range(10000, 11000);
		/* power reset pin enable */
		gpio_set_value(ctx->pdata.gpio_reset, 1);
		usleep_range(10000, 11000);

		DRM_DEV_DEBUG_DRIVER(dev, "Anx7625 power on !\n");
	} else {
		DRM_DEV_DEBUG_DRIVER(dev, "Anx7625 not low power mode!\n");
	}
}

static void anx7625_power_standby(struct anx7625_data *ctx)
{
	struct device *dev = &ctx->client->dev;

	if (ctx->pdata.low_power_mode) {
		gpio_set_value(ctx->pdata.gpio_reset, 0);
		usleep_range(1000, 1100);
		gpio_set_value(ctx->pdata.gpio_p_on, 0);
		usleep_range(1000, 1100);
		DRM_DEV_DEBUG_DRIVER(dev, "anx7625 power down\n");
	} else {
		DRM_DEV_DEBUG_DRIVER(dev, "anx7625 not low power mode!\n");
	}
}

/* basic configurations of ANX7625 */
static void anx7625_config(struct anx7625_data *ctx)
{
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client,
			XTAL_FRQ_SEL, XTAL_FRQ_27M);
}

static void anx7625_disable_pd_protocol(struct anx7625_data *ctx)
{
	struct device *dev = &ctx->client->dev;

	/* reset main ocm */
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, 0x88,  0x40);
	/* Disable PD */
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client,
			AP_AV_STATUS, AP_DISABLE_PD);
	/* release main ocm */
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, 0x88,  0x00);

	DRM_DEV_DEBUG_DRIVER(dev, "disable PD feature.\n");
}

#define FLASH_LOAD_STA 0x05
#define FLASH_LOAD_STA_CHK	(1<<7)
static void anx7625_power_on_init(struct anx7625_data *ctx)
{
	int retry_count, i;
	char r = 0;
	struct device *dev = &ctx->client->dev;

	for (retry_count = 0; retry_count < 3; retry_count++) {
		anx7625_power_on(ctx);
		anx7625_config(ctx);

		for (i = 0; i < OCM_LOADING_TIME; i++) {
			/* check interface workable */
			r = anx7625_reg_read(ctx, ctx->i2c.rx_p0_client,
					FLASH_LOAD_STA);
			if ((r & FLASH_LOAD_STA_CHK) == FLASH_LOAD_STA_CHK) {
				DRM_DEV_DEBUG_DRIVER(dev,
					"interface initialization\n");

				anx7625_disable_pd_protocol(ctx);
				DRM_DEV_DEBUG_DRIVER(dev,
						"Firmware version %02x%02x,",
					anx7625_reg_read(ctx,
						ctx->i2c.rx_p0_client,
						OCM_FW_VERSION),
					anx7625_reg_read(ctx,
						ctx->i2c.rx_p0_client,
						OCM_FW_REVERSION));
				DRM_DEV_DEBUG_DRIVER(dev, "Driver version %s\n",
						ANX7625_DRV_VERSION);

				return;
			}
			usleep_range(1000, 1100);
		}
		anx7625_power_standby(ctx);
	}
}

static int anx7625_extcon_notifier(struct notifier_block *nb,
				  unsigned long event, void *ptr)
{
	struct anx7625_data *ctx =
		container_of(nb, struct anx7625_data, event_nb);

	schedule_work(&ctx->extcon_wq);
	return NOTIFY_DONE;
}

static void anx7625_chip_control(struct anx7625_data *ctx)
{
	int state = extcon_get_state(ctx->extcon, EXTCON_DISP_DP);

	if (ctx->pdata.low_power_mode) {
		if (state > 0) {
			if (atomic_read(&ctx->power_status) == 0) {
				anx7625_power_on_init(ctx);
				atomic_set(&ctx->power_status, 1);
			}
		} else {
			if (atomic_read(&ctx->power_status) == 1) {
				anx7625_power_standby(ctx);
				atomic_set(&ctx->power_status, 0);
			}
		}
	}
}

static void anx7625_extcon_work(struct work_struct *work)
{
	struct anx7625_data *ctx =
		container_of(work, struct anx7625_data, extcon_wq);

	mutex_lock(&ctx->lock);
	anx7625_chip_control(ctx);
	mutex_unlock(&ctx->lock);
}

static int anx7625_extcon_notifier_init(struct anx7625_data *ctx)
{
	int ret;
	struct device *dev = &ctx->client->dev;

	ctx->event_nb.notifier_call = anx7625_extcon_notifier;
	INIT_WORK(&ctx->extcon_wq, anx7625_extcon_work);
	ret = devm_extcon_register_notifier(&ctx->client->dev, ctx->extcon,
					    EXTCON_DISP_DP, &ctx->event_nb);
	if (ret) {
		DRM_DEV_ERROR(dev, "failed to register notifier for DP");
		return ret;
	}
	return 0;
}

static void anx7625_free_gpio(struct anx7625_data *platform)
{
	if (platform->pdata.gpio_intr_hpd)
		gpio_free(platform->pdata.gpio_intr_hpd);

	if (platform->pdata.low_power_mode) {
		gpio_free(platform->pdata.gpio_reset);
		gpio_free(platform->pdata.gpio_p_on);
	}
}

static int anx7625_init_gpio(struct anx7625_data *platform)
{
	int ret = 0;
	struct device *dev = &platform->client->dev;

	DRM_DEV_DEBUG_DRIVER(dev, "anx7625 init gpio\n");

	if (platform->pdata.low_power_mode) {
		/* gpio for chip power down */
		ret = gpio_request(platform->pdata.gpio_p_on,
			"anx7625_p_on_ctl");
		if (ret) {
			DRM_DEV_ERROR(dev, "failed to request gpio %d\n",
				platform->pdata.gpio_p_on);
			goto err0;
		}
		/* gpio for chip reset */
		ret = gpio_request(platform->pdata.gpio_reset,
			"anx7625_reset_n");
		if (ret) {
			DRM_DEV_ERROR(dev, "failed to request gpio %d\n",
					platform->pdata.gpio_reset);
			goto err1;
		}
	}

	if (platform->pdata.gpio_intr_hpd) {
		/* gpio for chip interface communaction */
		ret = gpio_request(platform->pdata.gpio_intr_hpd,
			"anx7625_hpd");
		if (ret) {
			DRM_DEV_ERROR(dev, "failed to request gpio %d\n",
					platform->pdata.gpio_intr_hpd);
			goto err2;
		}
	}

	goto out;


err2:
	if (platform->pdata.gpio_intr_hpd)
		gpio_free(platform->pdata.gpio_intr_hpd);
err1:
	if (platform->pdata.low_power_mode)
		gpio_free(platform->pdata.gpio_reset);
err0:
	if (platform->pdata.low_power_mode)
		gpio_free(platform->pdata.gpio_p_on);

	return 1;
out:

	return 0;
}

static void anx7625_stop_dp_work(struct anx7625_data *ctx)
{
	ctx->hpd_status = 0;
	ctx->hpd_high_cnt = 0;
	ctx->display_timing_valid = 0;

	if (ctx->slimport_edid_p != NULL)
		kfree(ctx->slimport_edid_p);
	ctx->slimport_edid_p = NULL;

	if (ctx->pdata.low_power_mode == 0)
		anx7625_disable_pd_protocol(ctx);
}

static void anx7625_start_dp_work(struct anx7625_data *ctx)
{
	u8 c;
	u8 buf[MAX_DPCD_BUFFER_SIZE];
	u8 hdcp_cap;
	struct device *dev = &ctx->client->dev;

	u8 sp_tx_bw;  /* linktraining banwidth */
	u8 sp_tx_lane_count; /* link training lane count */

	if (ctx->hpd_high_cnt >= 2) {
		DRM_DEV_DEBUG_DRIVER(dev, "anx7625 filter useless HPD\n");
		return;
	}

	ctx->hpd_high_cnt++;

	sp_tx_get_rx_bw(ctx, &sp_tx_bw);

	sp_tx_aux_dpcdread_bytes(ctx, 0x00, 0x00, DPCD_MAX_LANE_COUNT,
			1, &sp_tx_lane_count);

	sp_tx_lane_count = sp_tx_lane_count & 0x1f;
	sp_tx_aux_dpcdread_bytes(ctx, 0x06, 0x80, 0x28, 1, buf);/* read Bcap */

	hdcp_cap = buf[0] & 0x01;

	/* not support HDCP */
	anx7625_write_and(ctx, ctx->i2c.rx_p1_client, 0xee, 0x9f);

	if (hdcp_cap == 0x01)
		DRM_DEV_DEBUG_DRIVER(dev, "HDCP1.4\n");

	/* try auth flag */
	anx7625_write_or(ctx, ctx->i2c.rx_p1_client, 0xec, 0x10);
	/* interrupt for DRM */
	anx7625_write_or(ctx, ctx->i2c.rx_p1_client, 0xff, 0x01);
	DRM_DEV_DEBUG_DRIVER(dev, "MAX BW=%02x, MAX Lane cnt=%02x, HDCP=%02x\n",
			(u32)sp_tx_bw,
			(u32)sp_tx_lane_count,
			(u32)hdcp_cap);

	c = anx7625_reg_read(ctx, ctx->i2c.rx_p1_client, 0x86);
	DRM_DEV_DEBUG_DRIVER(dev, "Secure OCM version=%02x\n", (u32)c);
}

static void dp_hpd_change_handler(struct anx7625_data *ctx, bool on)
{
	struct device *dev = &ctx->client->dev;

	/* hpd changed */
	DRM_DEV_DEBUG_DRIVER(dev, "dp_hpd_change_default_func: %d\n",
			(u32)on);

	if (on == 0) {
		DRM_DEV_DEBUG_DRIVER(dev, " HPD low\n");
		anx7625_stop_dp_work(ctx);
	} else {
		DRM_DEV_DEBUG_DRIVER(dev, " HPD high\n");
		anx7625_start_dp_work(ctx);
	}

	ctx->hpd_status = on;

}

static u8 anx7625_hpd_change_detect(struct anx7625_data *ctx)
{
	u8 intr_vector = 0, status = 0;
	struct device *dev = &ctx->client->dev;

	DRM_DEV_DEBUG_DRIVER(dev, "power_status=%d\n",
		(u32)atomic_read(&ctx->power_status));

	anx7625_reg_write(ctx, ctx->i2c.tcpc_client, INTR_ALERT_1, 0xFF);
	intr_vector = anx7625_reg_read(ctx, ctx->i2c.rx_p0_client,
			INTERFACE_CHANGE_INT);
	DRM_DEV_DEBUG_DRIVER(dev, "0x7e:0x44=%x\n", intr_vector);
	anx7625_reg_write(ctx, ctx->i2c.rx_p0_client, INTERFACE_CHANGE_INT,
			intr_vector & (~intr_vector));

	if (intr_vector & HPD_STATUS_CHANGE) {
		status = anx7625_reg_read(ctx, ctx->i2c.rx_p0_client,
				SYSTEM_STSTUS);
		DRM_DEV_DEBUG_DRIVER(dev, "0x7e:0x45=%x\n", status);
		dp_hpd_change_handler(ctx, status & HPD_STATUS);
		return 1;
	}

	return 0;
}

static void anx7625_work_func(struct work_struct *work)
{
	u8 event;
	struct anx7625_data *ctx = container_of(work,
			struct anx7625_data, work);

	mutex_lock(&ctx->lock);
	event = anx7625_hpd_change_detect(ctx);
	mutex_unlock(&ctx->lock);

	if (event && ctx->bridge_attached)
		drm_helper_hpd_irq_event(ctx->connector.dev);
}

static irqreturn_t anx7625_intr_hpd_isr(int irq, void *data)
{

	struct anx7625_data *ctx = (struct anx7625_data *)data;

	if (atomic_read(&ctx->power_status) != 1)
		return IRQ_NONE;

	queue_work(ctx->workqueue, &ctx->work);

	return IRQ_HANDLED;
}

#ifdef CONFIG_OF
static int anx7625_parse_dt(struct device *dev,
	struct anx7625_platform_data *pdata)
{
	int ret;
	struct device_node *np = dev->of_node;

	ret = of_property_read_u32(dev->of_node, "anx,low_power_mode",
			&pdata->low_power_mode);
	if (ret)
		pdata->low_power_mode = 1; /* default low power mode */

	ret = of_property_read_u32(dev->of_node, "anx,dsi_supported",
			&pdata->dsi_supported);
	if (ret)
		pdata->dsi_supported = 1; /* default dsi mode */

	ret = of_property_read_u32(dev->of_node, "anx,extcon_supported",
			&pdata->extcon_supported);
	if (ret)
		pdata->extcon_supported = 0;

	of_property_read_u32(dev->of_node, "anx,dsi_channel",
			&pdata->dsi_channel);

	of_property_read_u32(dev->of_node, "anx,debug_interface",
			&pdata->debug_enable);

	of_property_read_u32(dev->of_node, "anx,dsi_lanes", &pdata->dsi_lanes);

	pdata->host_node = of_graph_get_remote_node(np, 0, 0);
	if (pdata->host_node)
		of_node_put(pdata->host_node);

	DRM_DEV_DEBUG_DRIVER(dev, "low_power_mode : %d, dsi_supported : %d\n",
			pdata->low_power_mode, pdata->dsi_supported);
	DRM_DEV_DEBUG_DRIVER(dev, "dsi_channel : %d, dsi_lanes : %d, %s node\n",
			pdata->dsi_channel, pdata->dsi_lanes,
			(pdata->host_node == NULL) ? "not" : "has");

	if (pdata->low_power_mode) {
		pdata->gpio_p_on =
			of_get_named_gpio_flags(np, "analogix,p-on-gpio",
			0, NULL);

		pdata->gpio_reset =
			of_get_named_gpio_flags(np, "analogix,reset-gpio",
			0, NULL);
		DRM_DEV_DEBUG_DRIVER(dev, "gpio p_on : %d, reset : %d\n",
			pdata->gpio_p_on, pdata->gpio_reset);
	}

	pdata->gpio_intr_hpd =
		of_get_named_gpio_flags(np, "anx,intr-hpd-gpio",
		0, NULL);

	DRM_DEV_DEBUG_DRIVER(dev, "gpio hpd : %d\n", pdata->gpio_intr_hpd);

	return 0;
}
#else
static int anx7625_parse_dt(struct device *dev,
	struct anx7625_platform_data *pdata)
{
	return -ENODEV;
}
#endif

static inline struct anx7625_data *connector_to_anx7625(struct drm_connector *c)
{
	return container_of(c, struct anx7625_data, connector);
}

static inline struct anx7625_data *bridge_to_anx7625(struct drm_bridge *bridge)
{
	return container_of(bridge, struct anx7625_data, bridge);
}

static int anx7625_get_modes(struct drm_connector *connector)
{
	struct anx7625_data *ctx = connector_to_anx7625(connector);
	int err, num_modes = 0;
	struct s_edid_data *p_edid = (struct s_edid_data *)ctx->slimport_edid_p;
	struct device *dev = &ctx->client->dev;

	DRM_DEV_DEBUG_DRIVER(dev, "drm get modes\n");

	if (WARN_ON(!atomic_read(&ctx->power_status)))
		return 0;

	if (ctx->slimport_edid_p)
		return drm_add_edid_modes(connector,
				(struct edid *)&p_edid->edid_raw_data);

	mutex_lock(&ctx->lock);

	ctx->slimport_edid_p = kzalloc(sizeof(struct s_edid_data), GFP_KERNEL);
	p_edid = ctx->slimport_edid_p;
	p_edid->edid_block_num = sp_tx_edid_read(ctx, p_edid->edid_raw_data);

	err = drm_connector_update_edid_property(connector,
			(struct edid *)&p_edid->edid_raw_data);

	if (err) {
		DRM_ERROR("Failed to update EDID property: %d\n", err);
		goto unlock;
	}

	num_modes = drm_add_edid_modes(connector,
			(struct edid *)&p_edid->edid_raw_data);

unlock:
	mutex_unlock(&ctx->lock);

	return num_modes;
}

static enum drm_mode_status
anx7625_connector_mode_valid(struct drm_connector *connector,
		struct drm_display_mode *mode)
{
	struct anx7625_data *ctx = connector_to_anx7625(connector);
	struct device *dev = &ctx->client->dev;

	DRM_DEV_DEBUG_DRIVER(dev, "drm modes valid verify\n");

	if (mode->clock > 300000)
		return MODE_CLOCK_HIGH;

	return MODE_OK;
}


static struct drm_connector_helper_funcs anx7625_connector_helper_funcs = {
	.get_modes = anx7625_get_modes,
	.mode_valid = anx7625_connector_mode_valid,
};

static enum drm_connector_status anx7625_detect(struct drm_connector *connector,
						bool force)
{
	struct anx7625_data *ctx = connector_to_anx7625(connector);
	struct device *dev = &ctx->client->dev;

	if (!(ctx->hpd_status))
		return connector_status_disconnected;

	DRM_DEV_DEBUG_DRIVER(dev, "drm detect\n");

	return connector_status_connected;
}

static const struct drm_connector_funcs anx7625_connector_funcs = {
	.fill_modes = drm_helper_probe_single_connector_modes,
	.detect = anx7625_detect,
	.destroy = drm_connector_cleanup,
	.reset = drm_atomic_helper_connector_reset,
	.atomic_duplicate_state = drm_atomic_helper_connector_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_connector_destroy_state,
};

static void anx7625_attach_dsi(struct anx7625_data *ctx)
{
	struct mipi_dsi_host *host;
	struct mipi_dsi_device *dsi;
	struct device *dev = &ctx->client->dev;
	const struct mipi_dsi_device_info info = {
		.type = "anx7625",
		.channel = ctx->pdata.dsi_channel,
		.node = NULL,
	};

	DRM_DEV_DEBUG_DRIVER(dev, "attach dsi\n");

	host = of_find_mipi_dsi_host_by_node(ctx->pdata.host_node);
	if (!host) {
		DRM_ERROR("failed to find dsi host.\n");
		return;
	}

	dsi = mipi_dsi_device_register_full(host, &info);
	if (IS_ERR(dsi)) {
		DRM_ERROR("failed to create dsi device.\n");
		return;
	}

	dsi->lanes = ctx->pdata.dsi_lanes;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_SYNC_PULSE |
			  MIPI_DSI_MODE_EOT_PACKET | MIPI_DSI_MODE_VIDEO_HSE;

	if (mipi_dsi_attach(dsi) < 0) {
		DRM_ERROR("failed to attach dsi to host.\n");
		mipi_dsi_device_unregister(dsi);
		return;
	}

	ctx->dsi = dsi;

	DRM_DEV_DEBUG_DRIVER(dev, "attach dsi success.\n");
}

static void anx7625_detach_dsi(struct anx7625_data *ctx)
{
	if (ctx->dsi) {
		mipi_dsi_detach(ctx->dsi);
		mipi_dsi_device_unregister(ctx->dsi);
	}
}

static int anx7625_bridge_attach(struct drm_bridge *bridge)
{
	struct anx7625_data *ctx = bridge_to_anx7625(bridge);
	int err;
	struct device *dev = &ctx->client->dev;

	DRM_DEV_DEBUG_DRIVER(dev, "drm attach\n");
	if (!bridge->encoder) {
		DRM_ERROR("Parent encoder object not found");
		return -ENODEV;
	}

	err = drm_connector_init(bridge->dev, &ctx->connector,
				 &anx7625_connector_funcs,
				 DRM_MODE_CONNECTOR_DisplayPort);
	if (err) {
		DRM_ERROR("Failed to initialize connector: %d\n", err);
		return err;
	}

	drm_connector_helper_add(&ctx->connector,
				 &anx7625_connector_helper_funcs);

	err = drm_connector_register(&ctx->connector);
	if (err) {
		DRM_ERROR("Failed to register connector: %d\n", err);
		return err;
	}

	ctx->connector.polled = DRM_CONNECTOR_POLL_HPD;

	err = drm_connector_attach_encoder(&ctx->connector,
					   bridge->encoder);
	if (err) {
		DRM_ERROR("Failed to link up connector to encoder: %d\n", err);
		drm_connector_unregister(&ctx->connector);
		return err;
	}

	if (ctx->pdata.debug_enable) {
		err = anx7625_create_drm_debug_fs(ctx, &ctx->connector);
		if (err < 0) {
			DRM_ERROR("fail to create debug interface: %d\n", err);
			drm_connector_unregister(&ctx->connector);
		}
	}

	anx7625_attach_dsi(ctx);

	ctx->bridge_attached = 1;

	return 0;
}

static enum drm_mode_status
anx7625_bridge_mode_valid(struct drm_bridge *bridge,
		 const struct drm_display_mode *mode)
{
	struct anx7625_data *ctx = bridge_to_anx7625(bridge);
	struct device *dev = &ctx->client->dev;

	DRM_DEV_DEBUG_DRIVER(dev, "drm mode checking\n");

	/* Max 1200p at 5.4 Ghz, one lane, pixel clock 300M */
	if (mode->clock > 300000) {
		DRM_DEV_DEBUG_DRIVER(dev,
				"drm mode invalid, pixelclock too high.\n");
		return MODE_CLOCK_HIGH;
	}

	DRM_DEV_DEBUG_DRIVER(dev, "drm mode valid.\n");
	return MODE_OK;
}

static void anx7625_bridge_mode_set(struct drm_bridge *bridge,
		   struct drm_display_mode *old_mode,
		   struct drm_display_mode *mode)
{
	struct anx7625_data *ctx = bridge_to_anx7625(bridge);
	struct device *dev = &ctx->client->dev;

	DRM_DEV_DEBUG_DRIVER(dev, "drm mode set\n");

	if (WARN_ON(!atomic_read(&ctx->power_status)))
		return;

	mutex_lock(&ctx->lock);

	ctx->dt.pixelclock.min = mode->clock;
	ctx->dt.hactive.min = mode->hdisplay;
	ctx->dt.hsync_len.min = mode->hsync_end - mode->hsync_start;
	ctx->dt.hfront_porch.min = mode->hsync_start - mode->hdisplay;
	ctx->dt.hback_porch.min = mode->htotal - mode->hsync_end;
	ctx->dt.vactive.min = mode->vdisplay;
	ctx->dt.vsync_len.min = mode->vsync_end - mode->vsync_start;
	ctx->dt.vfront_porch.min = mode->vsync_start - mode->vdisplay;
	ctx->dt.vback_porch.min = mode->vtotal - mode->vsync_end;

	ctx->display_timing_valid = 1;

	DRM_DEV_DEBUG_DRIVER(dev, "pixelclock(%d).\n", ctx->dt.pixelclock.min);
	DRM_DEV_DEBUG_DRIVER(dev, "hactive(%d), hsync(%d), hfp(%d), hbp(%d)\n",
			ctx->dt.hactive.min,
			ctx->dt.hsync_len.min,
			ctx->dt.hfront_porch.min,
			ctx->dt.hback_porch.min);
	DRM_DEV_DEBUG_DRIVER(dev, "vactive(%d), vsync(%d), vfp(%d), vbp(%d)\n",
			ctx->dt.vactive.min,
			ctx->dt.vsync_len.min,
			ctx->dt.vfront_porch.min,
			ctx->dt.vback_porch.min);
	DRM_DEV_DEBUG_DRIVER(dev, "hdisplay(%d),hsync_start(%d).\n",
			mode->hdisplay,
			mode->hsync_start);
	DRM_DEV_DEBUG_DRIVER(dev, "hsync_end(%d),htotal(%d).\n",
			mode->hsync_end,
			mode->htotal);
	DRM_DEV_DEBUG_DRIVER(dev, "vdisplay(%d),vsync_start(%d).\n",
			mode->vdisplay,
			mode->vsync_start);
	DRM_DEV_DEBUG_DRIVER(dev, "vsync_end(%d),vtotal(%d).\n",
			mode->vsync_end,
			mode->vtotal);

	mutex_unlock(&ctx->lock);

}

static void anx7625_bridge_enable(struct drm_bridge *bridge)
{
	struct anx7625_data *ctx = bridge_to_anx7625(bridge);
	struct device *dev = &ctx->client->dev;

	DRM_DEV_DEBUG_DRIVER(dev, "drm enable\n");

	if (WARN_ON(!atomic_read(&ctx->power_status)))
		return;

	mutex_lock(&ctx->lock);

	anx7625_dp_start(ctx);

	mutex_unlock(&ctx->lock);
}

static void anx7625_bridge_disable(struct drm_bridge *bridge)
{
	struct anx7625_data *ctx = bridge_to_anx7625(bridge);
	struct device *dev = &ctx->client->dev;

	if (WARN_ON(!atomic_read(&ctx->power_status)))
		return;

	DRM_DEV_DEBUG_DRIVER(dev, "drm disable\n");
	mutex_lock(&ctx->lock);

	anx7625_dp_stop(ctx);

	mutex_unlock(&ctx->lock);
}

static const struct drm_bridge_funcs anx7625_bridge_funcs = {
	.attach = anx7625_bridge_attach,
	.disable = anx7625_bridge_disable,
	.mode_valid = anx7625_bridge_mode_valid,
	.mode_set = anx7625_bridge_mode_set,
	.enable = anx7625_bridge_enable,
};

static u8 anx7625_register_i2c_dummy_clients(struct anx7625_data *ctx,
	struct i2c_client *client)
{
	ctx->i2c.tx_p0_client = i2c_new_dummy(client->adapter,
			TX_P0_ADDR >> 1);
	ctx->i2c.tx_p1_client = i2c_new_dummy(client->adapter,
			TX_P1_ADDR >> 1);
	ctx->i2c.tx_p2_client = i2c_new_dummy(client->adapter,
			TX_P2_ADDR >> 1);

	ctx->i2c.rx_p0_client = i2c_new_dummy(client->adapter,
			RX_P0_ADDR >> 1);
	ctx->i2c.rx_p1_client = i2c_new_dummy(client->adapter,
			RX_P1_ADDR >> 1);
	ctx->i2c.rx_p2_client = i2c_new_dummy(client->adapter,
			RX_P2_ADDR >> 1);

	ctx->i2c.tcpc_client = i2c_new_dummy(client->adapter,
			TCPC_INTERFACE_ADDR >> 1);

	if (((!ctx->i2c.tx_p0_client) |
			(!ctx->i2c.tx_p1_client) |
			(!ctx->i2c.tx_p2_client) |
			(!ctx->i2c.rx_p0_client) |
			(!ctx->i2c.rx_p1_client) |
			(!ctx->i2c.rx_p2_client) |
			(!ctx->i2c.tcpc_client)) != 0)
		return 1;

	return 0;
}

static void anx7625_unregister_i2c_dummy_clients(struct anx7625_data *ctx)
{
	i2c_unregister_device(ctx->i2c.tx_p0_client);
	i2c_unregister_device(ctx->i2c.tx_p1_client);
	i2c_unregister_device(ctx->i2c.tx_p2_client);
	i2c_unregister_device(ctx->i2c.rx_p1_client);
	i2c_unregister_device(ctx->i2c.rx_p2_client);
	i2c_unregister_device(ctx->i2c.rx_p3_client);
	i2c_unregister_device(ctx->i2c.tcpc_client);
}

static int anx7625_i2c_probe(struct i2c_client *client,
			const struct i2c_device_id *id)
{

	struct anx7625_data *platform;
	struct anx7625_platform_data *pdata;
	int ret = 0;
	struct device *dev = &client->dev;

	if (!i2c_check_functionality(client->adapter,
				I2C_FUNC_SMBUS_I2C_BLOCK)) {
		DRM_DEV_ERROR(dev, "anx7625's i2c bus doesn't support\n");
		ret = -ENODEV;
		goto exit;
	}

	platform = kzalloc(sizeof(struct anx7625_data), GFP_KERNEL);
	if (!platform) {
		DRM_DEV_ERROR(dev, "failed to allocate driver data\n");
		ret = -ENOMEM;
		goto exit;
	}

	pdata = &platform->pdata;

	/* device tree parsing function call */
	ret = anx7625_parse_dt(&client->dev, pdata);
	if (ret != 0)	/* if occurs error */
		goto err0;

	/* to access global platform data */
	platform->client = client;
	i2c_set_clientdata(client, platform);

	if (platform->pdata.extcon_supported) {
		/* get extcon device from DTS */
		platform->extcon = extcon_get_edev_by_phandle(&client->dev, 0);
		if (PTR_ERR(platform->extcon) == -EPROBE_DEFER)
			goto err0;
		if (IS_ERR(platform->extcon)) {
			DRM_DEV_ERROR(&client->dev,
					"can not get extcon device!");
			goto err0;
		}

		ret = anx7625_extcon_notifier_init(platform);
		if (ret < 0)
			goto err0;
	}

	atomic_set(&platform->power_status, 0);

	mutex_init(&platform->lock);

	ret = anx7625_init_gpio(platform);
	if (ret) {
		DRM_DEV_ERROR(dev, "failed to initialize gpio\n");
		goto err0;
	}

	INIT_WORK(&platform->work, anx7625_work_func);

	platform->workqueue = create_workqueue("anx7625_work");
	if (platform->workqueue == NULL) {
		DRM_DEV_ERROR(dev, "failed to create work queue\n");
		ret = -ENOMEM;
		goto err1;
	}

	if (platform->pdata.gpio_intr_hpd) {
		platform->pdata.hpd_irq =
			gpio_to_irq(platform->pdata.gpio_intr_hpd);
		if (platform->pdata.hpd_irq < 0) {
			DRM_DEV_ERROR(dev, "failed to get gpio irq\n");
			goto err1;
		}

		ret = request_threaded_irq(platform->pdata.hpd_irq,
				NULL, anx7625_intr_hpd_isr,
				IRQF_TRIGGER_FALLING | IRQF_TRIGGER_RISING
				| IRQF_ONESHOT, "anx7625-hpd", platform);
		if (ret < 0) {
			DRM_DEV_ERROR(dev, "failed to request irq\n");
			goto err2;
		}

		ret = irq_set_irq_wake(platform->pdata.hpd_irq, 1);
		if (ret < 0) {
			DRM_DEV_ERROR(dev, "Request irq for hpd");
			DRM_DEV_ERROR(dev, "interrupt wake set fail\n");
			goto err2;
		}

		ret = enable_irq_wake(platform->pdata.hpd_irq);
		if (ret < 0) {
			DRM_DEV_ERROR(dev, "Enable irq for HPD");
			DRM_DEV_ERROR(dev, "interrupt wake enable fail\n");
			goto err2;
		}
	}

	if (anx7625_register_i2c_dummy_clients(platform, client) != 0) {
		ret = -ENOMEM;
		DRM_ERROR("Failed to reserve I2C bus.\n");
		goto err3;
	}

	if (platform->pdata.low_power_mode == 0) {
		anx7625_disable_pd_protocol(platform);
		atomic_set(&platform->power_status, 1);
	}

	/* add work function */
	queue_work(platform->workqueue, &platform->work);

	platform->bridge.funcs = &anx7625_bridge_funcs;
	platform->bridge.of_node = client->dev.of_node;
	drm_bridge_add(&platform->bridge);

	DRM_DEV_DEBUG_DRIVER(dev, "successfully end\n");
	goto exit;

err3:
	anx7625_unregister_i2c_dummy_clients(platform);
err2:
	if (platform->pdata.gpio_intr_hpd)
		free_irq(platform->pdata.hpd_irq, platform);
err1:
	anx7625_free_gpio(platform);
	destroy_workqueue(platform->workqueue);
err0:
	kfree(platform);
exit:
	return ret;
}

static int anx7625_i2c_remove(struct i2c_client *client)
{
	struct anx7625_data *platform = i2c_get_clientdata(client);

	drm_bridge_remove(&platform->bridge);

	if (platform->pdata.gpio_intr_hpd)
		free_irq(platform->pdata.hpd_irq, platform);

	destroy_workqueue(platform->workqueue);

	if (platform->pdata.extcon_supported) {
		devm_extcon_unregister_notifier(&platform->client->dev,
			platform->extcon,
			EXTCON_DISP_DP,
			&platform->event_nb);
		flush_work(&platform->extcon_wq);
	}

	anx7625_detach_dsi(platform);

	if (platform->bridge_attached) {
		if (platform->pdata.debug_enable)
			anx7625_remove_drm_debug_fs(platform,
					&platform->connector);
		drm_connector_unregister(&platform->connector);
	}

	anx7625_unregister_i2c_dummy_clients(platform);

	anx7625_free_gpio(platform);

	kfree(platform);
	return 0;
}

static const struct i2c_device_id anx7625_id[] = {
	{"anx7625", 0},
	{}
};

MODULE_DEVICE_TABLE(i2c, anx7625_id);

#ifdef CONFIG_OF
static const struct of_device_id anx_match_table[] = {
	{.compatible = "analogix,anx7625",},
	{},
};
#endif

static struct i2c_driver anx7625_driver = {
	.driver = {
		.name = "anx7625",
		.owner = THIS_MODULE,
#ifdef CONFIG_OF
		.of_match_table = anx_match_table,
#endif
	},
	.probe = anx7625_i2c_probe,
	.remove = anx7625_i2c_remove,

	.id_table = anx7625_id,
};

module_i2c_driver(anx7625_driver);

MODULE_DESCRIPTION("MIPI2DP anx7625 driver");
MODULE_AUTHOR("Xin Ji <xji@analogixsemi.com>");
MODULE_LICENSE("GPL v2");
MODULE_VERSION(ANX7625_DRV_VERSION);
