// SPDX-License-Identifier: GPL-2.0
/*
 * hi1339.c - hi1339 sensor driver
 *
 * Copyright 2023 Mediatek
 *
 * Zhi Mao <zhi.mao@mediatek.com>
 */

#include <asm/unaligned.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/pm_runtime.h>
#include <linux/regmap.h>
#include <linux/regulator/consumer.h>
#include <media/media-entity.h>
#include <media/v4l2-ctrls.h>
#include <media/v4l2-fwnode.h>
#include <media/v4l2-subdev.h>

//=========================================
// check OK
#define HI1339_REG_VALUE_08BIT		1
#define HI1339_REG_VALUE_16BIT		2
#define HI1339_REG_VALUE_24BIT		3

#define HI1339_LINK_FREQ_1440MHZ		1440000000ULL


#define HI1339_RGB_DEPTH			10

#define HI1339_REG_CHIP_ID			0x0716 //0x20@7bit, 0x40@8bit
#define HI1339_CHIP_ID				0x1339

#define HI1339_STRAEMING_REG		0x0B00 //[8] 1: streaming, 0:standby
#define HI1339_MODE_STANDBY		    0x0000
#define HI1339_MODE_STREAMING		0x0100



//=========================================


//=========================================
// TODO: check
#define HI1339_SCLK					384000000LL


#define HI1339_DEFAULT_CLK_FREQ		24000000
#define HI1339_DEFAULT_LINK_FREQ	700000000
#define HI1339_DEFAULT_PIXEL_RATE	((HI1339_DEFAULT_LINK_FREQ * 8LL) / 10)
#define HI1339_FPS					30
#define HI1339_MBUS_CODE			MEDIA_BUS_FMT_SRGGB10_1X10
#define HI1339_DATA_LANES			4

#define HI1339_HTS_30FPS					3640

//#define HI1339_EXP_MARGIN			16
//#define HI1339_FL_MARGIN			48



/* vertical-timings from sensor */
#define HI1339_REG_FLL			0x020E
#define HI1339_FLL_30FPS			0x0B51
#define HI1339_FLL_30FPS_MIN		0x0B51
#define HI1339_FLL_60FPS			0x05A9
#define HI1339_FLL_60FPS_MIN		0x05A9
#define HI1339_FLL_MAX			0x7fff




/* horizontal-timings from sensor */
#define HI1339_REG_LLP			0x0206

/* Exposure controls from sensor */
#define HI1339_REG_EXPOSURE		0x020A
#define HI1339_EXPOSURE_MIN		4
#define HI1339_EXPOSURE_MAX_MARGIN	4
#define HI1339_EXPOSURE_STEP		1

/* Analog gain controls from sensor */
#define HI1339_REG_ANALOG_GAIN		0x0212
#define HI1339_AGAIN_MIN		0
#define HI1339_AGAIN_MAX		240
#define HI1339_AGAIN_STEP		1

/* Digital gain controls from sensor */
#define HI1339_REG_MWB_GR_GAIN		0x0214
#define HI1339_REG_MWB_GB_GAIN		0x0216
#define HI1339_REG_MWB_R_GAIN		0x0218
#define HI1339_REG_MWB_B_GAIN		0x021A
#define HI1339_DGAIN_MIN		1
#define HI1339_DGAIN_MAX		8191
#define HI1339_DGAIN_STEP		1
#define HI1339_DGAIN_DEFAULT		512

/* Test Pattern Control */
#define HI1339_REG_ISP			0X0B04
#define HI1339_REG_ISP_TPG_EN		0x0001
#define HI1339_REG_TEST_PATTERN		0x0C0A

/* Flip Mirror Controls from sensor */
#define HI1339_REG_MIRROR_FLIP	0x0202

#define HI1339_REG_FORMAT_X	0x0F04
#define HI1339_REG_FORMAT_Y	0x0F06



//=========================================



#define sizeof_u32(__struct_name__) (sizeof(__struct_name__) / sizeof(u32))
#define sizeof_u16(__struct_name__) (sizeof(__struct_name__) / sizeof(u16))

#define USER_DESC_TO_IMGSENSOR_ENUM(DESC) \
	((DESC) - VC_STAGGER_NE + \
	IMGSENSOR_STAGGER_EXPOSURE_LE)
#define IS_HDR_STAGGER(DESC) \
	(((DESC) >= VC_STAGGER_NE) && \
	((DESC) <= VC_STAGGER_SE))

/**
 * MTK CID
 * The base for the mediatek sensor driver controls
 * We reserve 48 controls for this driver.
 */
//#define V4L2_CID_USER_MTK_SENSOR_BASE		(V4L2_CID_USER_BASE + 0x11a0)

#define V4L2_CID_MTK_ANTI_FLICKER \
	(V4L2_CID_USER_MTK_SENSOR_BASE + 2)
#define V4L2_CID_MTK_MAX_FPS \
	(V4L2_CID_USER_MTK_SENSOR_BASE + 14)
#define V4L2_CID_MTK_STAGGER_AE_CTRL \
	(V4L2_CID_USER_MTK_SENSOR_BASE + 15)
#define V4L2_CID_MTK_STAGGER_INFO \
	(V4L2_CID_USER_MTK_SENSOR_BASE + 17)
#define V4L2_CID_MTK_SENSOR_PIXEL_RATE \
	(V4L2_CID_USER_MTK_SENSOR_BASE + 22)
#define V4L2_CID_MTK_FRAME_DESC \
	(V4L2_CID_USER_MTK_SENSOR_BASE + 23)
#define V4L2_CID_MTK_SENSOR_STATIC_PARAM \
	(V4L2_CID_USER_MTK_SENSOR_BASE + 24)
#define V4L2_CID_MTK_CUST_SENSOR_PIXEL_RATE \
	(V4L2_CID_USER_MTK_SENSOR_BASE + 28)
#define V4L2_CID_MTK_CSI_PARAM \
	(V4L2_CID_USER_MTK_SENSOR_BASE + 29)
#define V4L2_CID_MTK_SENSOR_TEST_PATTERN_DATA \
	(V4L2_CID_USER_MTK_SENSOR_BASE + 30)
#define V4L2_CID_MTK_SOF_TIMEOUT_VALUE \
	(V4L2_CID_USER_MTK_SENSOR_BASE + 33)

//#define V4L2_CID_VSYNC_NOTIFY \
//	(V4L2_CID_CAMERA_CLASS_BASE + 37)

struct mtk_mbus_frame_desc_entry_csi2 {
	u8 channel;
	u8 data_type;
	u8 enable;
	u16 hsize;
	u16 vsize;
	u16 user_data_desc;
};

struct mtk_mbus_frame_desc_entry {
	union {
		struct mtk_mbus_frame_desc_entry_csi2 csi2;
	} bus;
};
#define MTK_FRAME_DESC_ENTRY_MAX 8


enum mtk_mbus_frame_desc_type {
	MTK_MBUS_FRAME_DESC_TYPE_PLATFORM,
	MTK_MBUS_FRAME_DESC_TYPE_PARALLEL,
	MTK_MBUS_FRAME_DESC_TYPE_CCP2,
	MTK_MBUS_FRAME_DESC_TYPE_CSI2,
};

struct mtk_mbus_frame_desc {
	enum mtk_mbus_frame_desc_type type;
	struct mtk_mbus_frame_desc_entry entry[MTK_FRAME_DESC_ENTRY_MAX];
	unsigned short num_entries;
};

struct mtk_csi_param {
	__u8 dphy_trail;
	__u8 dphy_data_settle;
	__u8 dphy_clk_settle;
	__u8 cphy_settle;
};

struct mtk_sensor_static_param {
	__u32 scenario_id;
	__u32 fps;
	__u32 vblank;
	__u32 hblank;
	__u32 pixelrate;
	__u32 cust_pixelrate;
};

enum IMGSENSOR_STAGGER_EXPOSURE {
	IMGSENSOR_STAGGER_EXPOSURE_LE,
	IMGSENSOR_STAGGER_EXPOSURE_ME,
	IMGSENSOR_STAGGER_EXPOSURE_SE,
	IMGSENSOR_STAGGER_EXPOSURE_SSE,
	IMGSENSOR_STAGGER_EXPOSURE_SSSE,
	IMGSENSOR_STAGGER_EXPOSURE_CNT,
};

struct mtk_hdr_exposure {
	union {
		struct {
			__u32 le_exposure;
			__u32 me_exposure;
			__u32 se_exposure;
			__u32 sse_exposure;
			__u32 ssse_exposure;
		};

		__u32 arr[IMGSENSOR_STAGGER_EXPOSURE_CNT];
	};

};

struct mtk_hdr_gain {
	union {
		struct {
			__u32 le_gain;
			__u32 me_gain;
			__u32 se_gain;
			__u32 sse_gain;
			__u32 ssse_gain;
		};

		__u32 arr[IMGSENSOR_STAGGER_EXPOSURE_CNT];
	};

};

struct mtk_hdr_ae {
	struct mtk_hdr_exposure exposure;
	struct mtk_hdr_gain gain;
	__u32 actions;
	__u32 subsample_tags;
};

struct mtk_stagger_info {
	__u32 scenario_id;
	__u32 count;
	int order[IMGSENSOR_STAGGER_EXPOSURE_CNT];
};

enum VC_FEATURE {
	VC_NONE = 0,
	VC_MIN_NUM,
	VC_RAW_DATA = VC_MIN_NUM,
	VC_RAW_DATA_MAX,

	VC_PDAF_MIN_NUM = VC_RAW_DATA_MAX,
	VC_PDAF_STATS = VC_PDAF_MIN_NUM,
	VC_PDAF_STATS_NE,
	VC_PDAF_STATS_ME,
	VC_PDAF_STATS_SE,
	VC_PDAF_STATS_PIX_1,
	VC_PDAF_STATS_PIX_2,
	VC_PDAF_STATS_NE_PIX_1 = VC_PDAF_STATS_PIX_1,
	VC_PDAF_STATS_NE_PIX_2 = VC_PDAF_STATS_PIX_2,
	VC_PDAF_STATS_ME_PIX_1,
	VC_PDAF_STATS_ME_PIX_2,
	VC_PDAF_STATS_SE_PIX_1,
	VC_PDAF_STATS_SE_PIX_2,
	VC_PDAF_MAX_NUM,

	VC_HDR_MIN_NUM = VC_PDAF_MAX_NUM,
	VC_HDR_MVHDR = VC_HDR_MIN_NUM,
	VC_HDR_MAX_NUM,

	VC_3HDR_MIN_NUM = VC_HDR_MAX_NUM,
	VC_3HDR_EMBEDDED = VC_3HDR_MIN_NUM,
	VC_3HDR_FLICKER,
	VC_3HDR_Y,
	VC_3HDR_AE,
	VC_3HDR_MAX_NUM,
	VC_STAGGER_MIN_NUM = VC_3HDR_MAX_NUM,
	VC_STAGGER_EMBEDDED = VC_STAGGER_MIN_NUM,
	VC_STAGGER_NE,
	VC_STAGGER_ME,
	VC_STAGGER_SE,
	VC_STAGGER_MAX_NUM,

	VC_YUV_MIN_NUM = VC_STAGGER_MAX_NUM,
	VC_YUV_Y = VC_YUV_MIN_NUM,
	VC_YUV_UV,
	VC_YUV_MAX_NUM,

	VC_RAW_EXT_MIN_NUM = VC_YUV_MAX_NUM,
	VC_RAW_W_DATA = VC_RAW_EXT_MIN_NUM,
	VC_RAW_PROCESSED_DATA,
	VC_RAW_EXT_MAX_NUM,

	VC_GENERAL_DATA_MIN_NUM = VC_RAW_EXT_MAX_NUM,
	VC_GENERAL_EMBEDDED = VC_GENERAL_DATA_MIN_NUM,
	VC_GENERAL_DATA_MAX_NUM,

	VC_MAX_NUM = VC_GENERAL_DATA_MAX_NUM,
};

struct mtk_test_pattern_data {
	__u32 Channel_R;
	__u32 Channel_Gr;
	__u32 Channel_Gb;
	__u32 Channel_B;
};


static const char * const hi1339_test_pattern_menu[] = {
	"No Pattern",
	"Solid Colour",
	"100% Colour Bars",
	"Fade To Grey Colour Bars",
	"PN9",
	"Horizontal Gradient Pattern",
	"Vertical Gradient Pattern",
	"Check Board",
	"Slant Pattern",
};

static const s64 link_freq_menu_items[] = {
    HI1339_LINK_FREQ_1440MHZ,
//	HI1339_LINK_FREQ_450MHZ,
};

static const char * const hi1339_supply_name[] = {
	"avdd",
	"dvdd",
	"dovdd",
};

#define HI1339_NUM_SUPPLIES ARRAY_SIZE(hi1339_supply_name)

struct hi1339 {
	struct device *dev;
	struct clk *xclk;
	struct regmap *regmap;

	struct v4l2_subdev sd;
	struct media_pad pad;
	struct v4l2_mbus_framefmt fmt;
	struct v4l2_rect crop;

	struct v4l2_ctrl_handler ctrl_handler;
	struct v4l2_ctrl *pixel_rate;
	struct v4l2_ctrl *link_freq;
	struct v4l2_ctrl *exposure;

	struct v4l2_ctrl *vflip;
	struct v4l2_ctrl *hflip;

	struct regulator_bulk_data	supplies[HI1339_NUM_SUPPLIES];

	struct gpio_desc *enable_gpio;

	/*
	 * Serialize control access, get/set format, get selection
	 * and start streaming.
	 */
	struct mutex mutex;

	bool streaming;

	struct i2c_client *client;
	struct v4l2_ctrl *vblank;
	struct v4l2_ctrl *hblank;
	/* Current mode */
	const struct hi1339_mode *cur_mode;
};

enum {
	HI1339_LINK_FREQ_1440MBPS,
//	HI1339_LINK_FREQ_1440MBPS,

};

struct hi1339_reg {
	u16 address;
	u16 val;
};

struct hi1339_reg_list {
	u32 num_of_regs;
	const struct hi1339_reg *regs;
};

struct hi1339_link_freq_config {
	const struct hi1339_reg_list reg_list;
};

enum {
	HI1339_TABLE_WAIT_MS = 0,
	HI1339_TABLE_END,
};

/*From hi1339_mode_tbls.h*/
static const struct hi1339_reg mode_4208x3120[] = {

    // TODO: add


//	{HI1339_TABLE_END, 0x00}
};

static const struct hi1339_reg mode_1920x1080[] = {

    // TODO: add

//	{HI1339_TABLE_WAIT_MS, 10},
//	{0x0138, 0x01},
//	{HI1339_TABLE_END, 0x00}
};

static const struct hi1339_reg mode_table_common[] = {

    {HI1339_STRAEMING_REG, 0x00},
    // TODO: add

	{HI1339_TABLE_END, 0x00}
};

static const struct hi1339_link_freq_config link_freq_configs[] = {
    [HI1339_LINK_FREQ_1440MBPS] = {
        .reg_list = {
            .num_of_regs = ARRAY_SIZE(mode_table_common),
            .regs = mode_table_common,
        }
    },
    // TODO:
};


enum {
	HI1339_PREV,
    HI1339_HS,
};

/*
 * Declare modes in order, from biggest
 * to smallest height.
 */
static const struct hi1339_mode {
    u8  mode_id;
	u32 width;
	u32 height;
	const struct hi1339_reg_list reg_list;

	u32 hts; /* Horizontal timining size */
	u32 vts_def; /* Default vertical timining size */
	u32 vts_min; /* Min vertical timining size */
	u32 link_freq_index; /* Link frequency needed for this resolution */
	u32 mipi_pixel_rate;
	u32 max_framerate;
} hi1339_modes[] = {
	{
        .mode_id = HI1339_PREV,
		.width = 4208,
		.height = 3120,
		.reg_list = {
			.num_of_regs = ARRAY_SIZE(mode_4208x3120),
			.regs = mode_4208x3120,
		},
        .link_freq_index = HI1339_LINK_FREQ_1440MBPS,

		.hts = HI1339_HTS_30FPS,
		.vts_def = HI1339_FLL_30FPS,
		.vts_min = HI1339_FLL_30FPS_MIN,
//		.link_freq_index = HI1339_DEFAULT_LINK_FREQ,
//		.mipi_pixel_rate = HI1339_DEFAULT_PIXEL_RATE,
		.max_framerate = 300,
	},
	{
//		.width = 1920,
//		.height = 1080,
//		.reg_table = mode_1920x1080,

//		.hts = 5008,
//		.vts_def = HI1339_VTS_30FPS,
//		.vts_min = HI1339_VTS_30FPS_MIN,
//		.link_freq_index = HI1339_DEFAULT_LINK_FREQ,
//		.mipi_pixel_rate = HI1339_DEFAULT_PIXEL_RATE,
//		.max_framerate = 300,
	},
};

static struct mtk_mbus_frame_desc_entry frame_desc_prev[] = {
	{
		.bus.csi2 = {
			.channel = 0,
			.data_type = 0x2b,
			.hsize = 4208,
			.vsize = 3120,
		},
	},
};

static struct mtk_mbus_frame_desc_entry frame_desc_hs_vid[] = {
	{
		.bus.csi2 = {
			.channel = 0,
			.data_type = 0x2b,
			.hsize = 1920,
			.vsize = 1080,
		},
	},
};

static u64 to_pixel_rate(u32 f_index)
{
	u64 pixel_rate = link_freq_menu_items[f_index] * 2 * HI1339_DATA_LANES;

	do_div(pixel_rate, HI1339_RGB_DEPTH);

	return pixel_rate;
}

static u64 to_pixels_per_line(u32 hts, u32 f_index)
{
	u64 ppl = hts * to_pixel_rate(f_index);

	do_div(ppl, HI1339_SCLK);

	return ppl;
}

static int get_frame_desc(int scenario_id, struct mtk_mbus_frame_desc *fd)
{
	switch (scenario_id) {
	case HI1339_PREV:
    	fd->type = MTK_MBUS_FRAME_DESC_TYPE_CSI2;
    	fd->num_entries = ARRAY_SIZE(frame_desc_prev);
    	memcpy(fd->entry, frame_desc_prev, sizeof(frame_desc_prev));
        break;

	case HI1339_HS:
    	fd->type = MTK_MBUS_FRAME_DESC_TYPE_CSI2;
    	fd->num_entries = ARRAY_SIZE(frame_desc_hs_vid);
    	memcpy(fd->entry, frame_desc_hs_vid, sizeof(frame_desc_hs_vid));
        break;

    default:
        fd->type = MTK_MBUS_FRAME_DESC_TYPE_CSI2;
        fd->num_entries = ARRAY_SIZE(frame_desc_prev);
        memcpy(fd->entry, frame_desc_prev, sizeof(frame_desc_prev));
        break;
	};

	return 0;
}

static int get_static_params(struct hi1339 *hi1339, int scenario_id,
	struct mtk_sensor_static_param *info)
{
	info->scenario_id = scenario_id;
	info->fps = hi1339->cur_mode->max_framerate / 10;
	info->vblank = hi1339->cur_mode->vts_def - hi1339->cur_mode->height;
	info->hblank = to_pixels_per_line(hi1339->cur_mode->hts,
                                      hi1339->cur_mode->link_freq_index)
                                      - hi1339->cur_mode->width;

	if (info->hblank < 1)
		info->hblank = 1;

//  info->pixelrate = hi1339->cur_mode->mipi_pixel_rate;
	info->pixelrate = to_pixel_rate(HI1339_LINK_FREQ_1440MBPS);
	info->cust_pixelrate = HI1339_DEFAULT_PIXEL_RATE;

	return 0;
}

static int g_stagger_info(int scenario, struct mtk_stagger_info *info)
{
	int ret = 0;
	struct mtk_mbus_frame_desc fd;
	int hdr_cnt = 0;
	unsigned int i = 0;

	if (!info)
		return 0;

	ret = get_frame_desc(scenario, &fd);

	if (!ret) {
		for (i = 0; i < fd.num_entries; ++i) {
			u16 udd =
				fd.entry[i].bus.csi2.user_data_desc;

			if (IS_HDR_STAGGER(udd)) {
				hdr_cnt++;
				info->order[i] = USER_DESC_TO_IMGSENSOR_ENUM(udd);
			}
		}
	}

	info->count = hdr_cnt;
	return ret;
}

#if 0
static int hi1339_read_reg(struct hi1339 *hi1339, u16 reg, u16 len, void *val)
{
	return regmap_bulk_read(hi1339->regmap, reg, val, len);

}
static int hi1339_write_reg(struct hi1339 *hi1339, u16 reg, u16 len, u32 val)
{
	int ret;
    ret = regmap_bulk_write(hi1339->regmap, reg, val, len);

    if (ret) {
        dev_err(hi1339->dev, "write_table error: %d\n", ret);
        return ret;
    }


	return 0;
}

#define MAX_CMD 4
static int hi1339_write_table(struct hi1339 *hi1339,
			      const struct reg_8 table[])
{
	u8 vals[MAX_CMD];
	int i;
	int ret;

	for (; table->addr != HI1339_TABLE_END ; table++) {
		if (table->addr == GC08A3_TABLE_WAIT_MS) {
			usleep_range(table->val * 1000,
				     table->val * 1000 + 500);
			continue;
		}

		for (i = 0; i < MAX_CMD; i++) {
			if (table[i].addr != (table[0].addr + i))
				break;
			vals[i] = table[i].val;
		}

		ret = regmap_bulk_write(hi1339->regmap, table->addr, vals, i);

		if (ret) {
			dev_err(hi1339->dev, "write_table error: %d\n", ret);
			return ret;
		}

		table += i - 1;
	}

	return 0;
}

#else
static int hi1339_read_reg(struct hi1339 *hi1339, u16 reg, u16 len, u32 *val)
{
	struct i2c_client *client = v4l2_get_subdevdata(&hi1339->sd);
	struct i2c_msg msgs[2];
	u8 addr_buf[2];
	u8 data_buf[4] = {0};
	int ret;

	if (len > 4)
		return -EINVAL;

	put_unaligned_be16(reg, addr_buf);
	msgs[0].addr = client->addr;
	msgs[0].flags = 0;
	msgs[0].len = sizeof(addr_buf);
	msgs[0].buf = addr_buf;
	msgs[1].addr = client->addr;
	msgs[1].flags = I2C_M_RD;
	msgs[1].len = len;
	msgs[1].buf = &data_buf[4 - len];

	ret = i2c_transfer(client->adapter, msgs, ARRAY_SIZE(msgs));
	if (ret != ARRAY_SIZE(msgs))
		return -EIO;

	*val = get_unaligned_be32(data_buf);

	return 0;
}

static int hi1339_write_reg(struct hi1339 *hi1339, u16 reg, u16 len, u32 val)
{
	struct i2c_client *client = v4l2_get_subdevdata(&hi1339->sd);
	u8 buf[6];

	if (len > 4)
		return -EINVAL;

	put_unaligned_be16(reg, buf);
	put_unaligned_be32(val << 8 * (4 - len), buf + 2);
	if (i2c_master_send(client, buf, len + 2) != len + 2)
		return -EIO;

	return 0;
}

static int hi1339_write_reg_list(struct hi1339 *hi1339,
				const struct hi1339_reg_list *r_list)
{
	struct i2c_client *client = v4l2_get_subdevdata(&hi1339->sd);
	unsigned int i;
	int ret;

	for (i = 0; i < r_list->num_of_regs; i++) {

		if (r_list->regs[i].address == HI1339_TABLE_WAIT_MS) {
			usleep_range(r_list->regs[i].val * 1000,
				     r_list->regs[i].val * 1000 + 500);
			continue;
		}

		if (r_list->regs[i].address == HI1339_TABLE_END) {
            break;
		}

		ret = hi1339_write_reg(hi1339, r_list->regs[i].address,
				      HI1339_REG_VALUE_16BIT,
				      r_list->regs[i].val);
		if (ret) {
			dev_err_ratelimited(&client->dev,
					    "failed to write reg 0x%4.4x. error = %d",
					    r_list->regs[i].address, ret);
			return ret;
		}
	}

	return 0;
}

#endif

static int hi1339_update_digital_gain(struct hi1339 *hi1339, u32 d_gain)
{
	int ret;

	ret = hi1339_write_reg(hi1339, HI1339_REG_MWB_GR_GAIN,
			      HI1339_REG_VALUE_16BIT, d_gain);
	if (ret)
		return ret;

	ret = hi1339_write_reg(hi1339, HI1339_REG_MWB_GB_GAIN,
			      HI1339_REG_VALUE_16BIT, d_gain);
	if (ret)
		return ret;

	ret = hi1339_write_reg(hi1339, HI1339_REG_MWB_R_GAIN,
			      HI1339_REG_VALUE_16BIT, d_gain);
	if (ret)
		return ret;

	return hi1339_write_reg(hi1339, HI1339_REG_MWB_B_GAIN,
			       HI1339_REG_VALUE_16BIT, d_gain);
}

static int hi1339_test_pattern(struct hi1339 *hi1339, u32 pattern)
{
	int ret;
	u32 val;

	if (pattern) {
		ret = hi1339_read_reg(hi1339, HI1339_REG_ISP,
				     HI1339_REG_VALUE_16BIT, &val);
		if (ret)
			return ret;

		ret = hi1339_write_reg(hi1339, HI1339_REG_ISP,
				      HI1339_REG_VALUE_16BIT,
				      val | HI1339_REG_ISP_TPG_EN);
		if (ret)
			return ret;
	}

	ret = hi1339_read_reg(hi1339, HI1339_REG_TEST_PATTERN,
			     HI1339_REG_VALUE_16BIT, &val);
	if (ret)
		return ret;

	return hi1339_write_reg(hi1339, HI1339_REG_TEST_PATTERN,
			       HI1339_REG_VALUE_16BIT, val | pattern << 8);
}

static int hi1339_grbg_shift(struct hi1339 *hi1339)
{
	int ret;
	int hflip, vflip;

	/* regs shift for full size */
	static const u32 FORMAT_X_SHIFT_1[2][2] = {
		{ 0x0008, 0x0007, },
		{ 0x0008, 0x0007, },
	};

	static const u32 FORMAT_Y_SHIFT_1[2][2] = {
		{ 0x0002, 0x0002, },
		{ 0x0001, 0x0001, },
	};

	/* regs shift for binning size */
	static const u32 FORMAT_X_SHIFT_2[2][2] = {
		{ 0x0004, 0x0003, },
		{ 0x0004, 0x0003, },
	};

	static const u32 FORMAT_Y_SHIFT_2[2][2] = {
		{ 0x0002, 0x0002, },
		{ 0x0001, 0x0001, },
	};

	hflip = hi1339->hflip->val;
	vflip = hi1339->vflip->val;

	if (hi1339->cur_mode->width == 3264) {
		ret = hi1339_write_reg(hi1339, HI1339_REG_FORMAT_X,
				      HI1339_REG_VALUE_16BIT,
				      FORMAT_X_SHIFT_1[vflip][hflip]);
		if (ret)
			return ret;

		return hi1339_write_reg(hi1339, HI1339_REG_FORMAT_Y,
				       HI1339_REG_VALUE_16BIT,
				       FORMAT_Y_SHIFT_1[vflip][hflip]);
	} else {
		ret = hi1339_write_reg(hi1339, HI1339_REG_FORMAT_X,
				      HI1339_REG_VALUE_16BIT,
				      FORMAT_X_SHIFT_2[vflip][hflip]);
		if (ret)
			return ret;

		return hi1339_write_reg(hi1339, HI1339_REG_FORMAT_Y,
				       HI1339_REG_VALUE_16BIT,
				       FORMAT_Y_SHIFT_2[vflip][hflip]);
	}
}

static int hi1339_set_ctrl_hflip(struct hi1339 *hi1339, u32 ctrl_val)
{
	int ret;
	u32 val;

	ret = hi1339_read_reg(hi1339, HI1339_REG_MIRROR_FLIP,
			     HI1339_REG_VALUE_16BIT, &val);
	if (ret)
		return ret;

	ret = hi1339_grbg_shift(hi1339);
	if (ret)
		return ret;

	return hi1339_write_reg(hi1339, HI1339_REG_MIRROR_FLIP,
			       HI1339_REG_VALUE_16BIT,
			       ctrl_val ? val | BIT(8) : val & ~BIT(8));
}

static int hi1339_set_ctrl_vflip(struct hi1339 *hi1339, u8 ctrl_val)
{
	int ret;
	u32 val;

	ret = hi1339_read_reg(hi1339, HI1339_REG_MIRROR_FLIP,
			     HI1339_REG_VALUE_16BIT, &val);
	if (ret)
		return ret;

	ret = hi1339_grbg_shift(hi1339);
	if (ret)
		return ret;

	return hi1339_write_reg(hi1339, HI1339_REG_MIRROR_FLIP,
			       HI1339_REG_VALUE_16BIT,
			       ctrl_val ? val | BIT(9) : val & ~BIT(9));
}

static int hi1339_identify_module(struct hi1339 *hi1339)
{
	struct i2c_client *client = v4l2_get_subdevdata(&hi1339->sd);
	int ret;
	u32 val;

	ret = hi1339_read_reg(hi1339, HI1339_REG_CHIP_ID,
			      HI1339_REG_VALUE_16BIT, &val);
	if (ret)
		return ret;

	if (val != HI1339_CHIP_ID) {
		dev_err(&client->dev, "chip id mismatch: %x!=%x",
			HI1339_CHIP_ID, val);
		return -ENXIO;
	}

	dev_info(&client->dev, "sensor_id: 0x%04x\n", val);
	return 0;
}

static inline struct hi1339 *to_hi1339(struct v4l2_subdev *sd)
{
	return container_of(sd, struct hi1339, sd);
}

static int __maybe_unused hi1339_power_on(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct hi1339 *hi1339 = to_hi1339(sd);
	int ret;

	gpiod_set_value_cansleep(hi1339->enable_gpio, 0);
	usleep_range(2000, 3000);

	ret = regulator_bulk_enable(HI1339_NUM_SUPPLIES, hi1339->supplies);
	if (ret < 0) {
		dev_err(hi1339->dev, "failed to enable regulators: %d\n", ret);
		return ret;
	}

//	usleep_range(2000, 3000);

	ret = clk_prepare_enable(hi1339->xclk);
	if (ret < 0) {
		regulator_bulk_disable(HI1339_NUM_SUPPLIES, hi1339->supplies);
		dev_err(hi1339->dev, "clk prepare enable failed\n");
		return ret;
	}

	gpiod_set_value_cansleep(hi1339->enable_gpio, 1);
	usleep_range(12000, 15000);

	return 0;
}

static int __maybe_unused hi1339_power_off(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct hi1339 *hi1339 = to_hi1339(sd);

	gpiod_set_value_cansleep(hi1339->enable_gpio, 0);

	clk_disable_unprepare(hi1339->xclk);

	regulator_bulk_disable(HI1339_NUM_SUPPLIES, hi1339->supplies);
	usleep_range(10, 20);

	return 0;
}

static int hi1339_enum_mbus_code(struct v4l2_subdev *sd,
				 struct v4l2_subdev_state *sd_state,
				 struct v4l2_subdev_mbus_code_enum *code)
{
	if (code->index > 0)
		return -EINVAL;

	code->code = HI1339_MBUS_CODE;

	return 0;
}

static int hi1339_enum_frame_size(struct v4l2_subdev *subdev,
				  struct v4l2_subdev_state *sd_state,
				  struct v4l2_subdev_frame_size_enum *fse)
{
	if (fse->code != HI1339_MBUS_CODE)
		return -EINVAL;

	if (fse->index >= ARRAY_SIZE(hi1339_modes))
		return -EINVAL;

	fse->min_width = fse->max_width = hi1339_modes[fse->index].width;
	fse->min_height = fse->max_height = hi1339_modes[fse->index].height;

	return 0;
}

#ifdef CONFIG_VIDEO_ADV_DEBUG
static int hi1339_g_register(struct v4l2_subdev *subdev,
			     struct v4l2_dbg_register *reg)
{
	struct hi1339 *hi1339 = container_of(subdev, struct hi1339, sd);
	int ret;
	u8 val;

	ret = hi1339_read_reg(hi1339, reg->reg & 0xff,
                        HI1339_REG_VALUE_08BIT, &val);
	if (ret < 0)
		return ret;

	reg->val = val;
	reg->size = 1;

	return 0;

}
static int hi1339_s_register(struct v4l2_subdev *subdev,
			     const struct v4l2_dbg_register *reg)
{
	struct hi1339 *hi1339 = container_of(subdev, struct hi1339, sd);

	return hi1339_write_reg(hi1339, reg->reg & 0xff,
                            HI1339_REG_VALUE_08BIT, reg->val & 0xff);
}
#endif

static const struct v4l2_subdev_core_ops hi1339_core_ops = {
#ifdef CONFIG_VIDEO_ADV_DEBUG
	.g_register = hi1339_g_register,
	.s_register = hi1339_s_register,
#endif
};

static struct v4l2_mbus_framefmt *
__hi1339_get_pad_format(struct hi1339 *hi1339,
			struct v4l2_subdev_state *sd_state,
			unsigned int pad,
			enum v4l2_subdev_format_whence which)
{
	switch (which) {
	case V4L2_SUBDEV_FORMAT_TRY:
		return v4l2_subdev_get_try_format(&hi1339->sd, sd_state, pad);
	case V4L2_SUBDEV_FORMAT_ACTIVE:
		return &hi1339->fmt;
	default:
		return NULL;
	}
}

static int hi1339_get_format(struct v4l2_subdev *sd,
			     struct v4l2_subdev_state *sd_state,
			     struct v4l2_subdev_format *format)
{
	struct hi1339 *hi1339 = to_hi1339(sd);

	mutex_lock(&hi1339->mutex);
	format->format = *__hi1339_get_pad_format(hi1339, sd_state,
						  format->pad,
						  format->which);
	mutex_unlock(&hi1339->mutex);

	return 0;
}

static struct v4l2_rect *
__hi1339_get_pad_crop(struct hi1339 *hi1339,
		      struct v4l2_subdev_state *sd_state,
		      unsigned int pad, enum v4l2_subdev_format_whence which)
{
	switch (which) {
	case V4L2_SUBDEV_FORMAT_TRY:
		return v4l2_subdev_get_try_crop(&hi1339->sd, sd_state, pad);
	case V4L2_SUBDEV_FORMAT_ACTIVE:
		return &hi1339->crop;
	default:
		return NULL;
	}
}

static int hi1339_set_format(struct v4l2_subdev *sd,
			     struct v4l2_subdev_state *sd_state,
			     struct v4l2_subdev_format *format)
{
	struct hi1339 *hi1339 = to_hi1339(sd);
	struct i2c_client *client = v4l2_get_subdevdata(&hi1339->sd);
	struct device *dev = &client->dev;
	struct v4l2_mbus_framefmt *__format;
	struct v4l2_rect *__crop;
	const struct hi1339_mode *mode;

	mutex_lock(&hi1339->mutex);

//	format->format.width = 4096;
//	format->format.height = 2304;

	dev_info(dev, "---- %s, format(W x H:%d x %d)  +",
		__func__,format->format.width,format->format.height);

	__crop = __hi1339_get_pad_crop(hi1339, sd_state, format->pad,
				       format->which);

	mode = v4l2_find_nearest_size(hi1339_modes,
				      ARRAY_SIZE(hi1339_modes), width, height,
				      format->format.width,
				      format->format.height);

	dev_info(dev, "----nearest mode(W x H:%d x %d)",
		mode->width, mode->height);

	__crop->width = mode->width;
	__crop->height = mode->height;

	__format = __hi1339_get_pad_format(hi1339, sd_state, format->pad,
					   format->which);
	__format->width = __crop->width;
	__format->height = __crop->height;
	__format->code = HI1339_MBUS_CODE;
	__format->field = V4L2_FIELD_NONE;
	__format->colorspace = V4L2_COLORSPACE_SRGB;
	__format->ycbcr_enc = V4L2_MAP_YCBCR_ENC_DEFAULT(__format->colorspace);
	__format->quantization = V4L2_MAP_QUANTIZATION_DEFAULT(true,
				__format->colorspace, __format->ycbcr_enc);
	__format->xfer_func = V4L2_MAP_XFER_FUNC_DEFAULT(__format->colorspace);

	format->format = *__format;

	hi1339->cur_mode = mode;

	mutex_unlock(&hi1339->mutex);

	return 0;
}

static int hi1339_get_selection(struct v4l2_subdev *sd,
				struct v4l2_subdev_state *sd_state,
				struct v4l2_subdev_selection *sel)
{
	struct hi1339 *hi1339 = to_hi1339(sd);

	if (sel->target != V4L2_SEL_TGT_CROP)
		return -EINVAL;

	mutex_lock(&hi1339->mutex);
	sel->r = *__hi1339_get_pad_crop(hi1339, sd_state, sel->pad,
					sel->which);
	mutex_unlock(&hi1339->mutex);
	return 0;
}

static int hi1339_entity_init_cfg(struct v4l2_subdev *subdev,
				  struct v4l2_subdev_state *sd_state)
{
	struct v4l2_subdev_format fmt = { };

	fmt.which = sd_state ? V4L2_SUBDEV_FORMAT_TRY : V4L2_SUBDEV_FORMAT_ACTIVE;
	fmt.format.width = hi1339_modes[0].width;
	fmt.format.height = hi1339_modes[0].height;

	hi1339_set_format(subdev, sd_state, &fmt);

	return 0;
}

static int set_ext_ctrl(struct v4l2_ctrl *ctrl)
{
	int ret = 0;
	struct hi1339 *hi1339 = container_of(ctrl->handler, struct hi1339, ctrl_handler);
	struct i2c_client *client = v4l2_get_subdevdata(&hi1339->sd);

	switch (ctrl->id) {
	/*
	 * The MTK_CID_xxx below are not necessary to implement, but they should return 0
	 * to avoid middle-ware execute error flow.
	 */
	case V4L2_CID_MTK_SENSOR_TEST_PATTERN_DATA:
	case V4L2_CID_MTK_ANTI_FLICKER:
	case V4L2_CID_MTK_MAX_FPS:
	case V4L2_CID_MTK_STAGGER_AE_CTRL:
	case V4L2_CID_MTK_STAGGER_INFO:
	case V4L2_CID_MTK_SENSOR_STATIC_PARAM:
	case V4L2_CID_VSYNC_NOTIFY:
		dev_dbg(&client->dev, "[hi1339] set ext_ctrl CMD: 0x%x (%s : %d)\n",
		  ctrl->id, __func__, __LINE__);
		ret = 0;
		break;

	default:
		dev_dbg(&client->dev, "[hi1339] un-handle CMD: 0x%x (%s : %d)\n",
		  ctrl->id, __func__, __LINE__);
		ret = -EINVAL;
		break;
	}

	return ret;
}


static int hi1339_set_ctrl(struct v4l2_ctrl *ctrl)
{
	struct hi1339 *hi1339 = container_of(ctrl->handler,
					     struct hi1339, ctrl_handler);
	struct i2c_client *client = v4l2_get_subdevdata(&hi1339->sd);
	s64 exposure_max;
	int ret = 0;

	/* Propagate change of current control to all related controls */
	if (ctrl->id == V4L2_CID_VBLANK) {
		/* Update max exposure while meeting expected vblanking */
		exposure_max = hi1339->cur_mode->height + ctrl->val -
			       HI1339_EXPOSURE_MAX_MARGIN;
		__v4l2_ctrl_modify_range(hi1339->exposure,
					 hi1339->exposure->minimum,
					 exposure_max, hi1339->exposure->step,
					 exposure_max);
	}

	/* V4L2 controls values will be applied only when power is already up */
	if (!pm_runtime_get_if_in_use(&client->dev))
		return 0;

	switch (ctrl->id) {
	case V4L2_CID_ANALOGUE_GAIN:
		ret = hi1339_write_reg(hi1339, HI1339_REG_ANALOG_GAIN,
				      HI1339_REG_VALUE_16BIT, ctrl->val);
		break;

	case V4L2_CID_DIGITAL_GAIN:
		ret = hi1339_update_digital_gain(hi1339, ctrl->val);
		break;

	case V4L2_CID_EXPOSURE:
		ret = hi1339_write_reg(hi1339, HI1339_REG_EXPOSURE,
				      HI1339_REG_VALUE_16BIT, ctrl->val);
		break;

	case V4L2_CID_VBLANK:
		/* Update FLL that meets expected vertical blanking */
		ret = hi1339_write_reg(hi1339, HI1339_REG_FLL,
				      HI1339_REG_VALUE_16BIT,
				      hi1339->cur_mode->height + ctrl->val);
		break;

	case V4L2_CID_TEST_PATTERN:
		ret = hi1339_test_pattern(hi1339, ctrl->val);
		break;

	case V4L2_CID_HFLIP:
		hi1339_set_ctrl_hflip(hi1339, ctrl->val);
		break;

	case V4L2_CID_VFLIP:
		hi1339_set_ctrl_vflip(hi1339, ctrl->val);
		break;

	default:
		ret = set_ext_ctrl(ctrl);
		break;
	}

	pm_runtime_put(&client->dev);

	return ret;
}





static int get_ext_ctrl(struct v4l2_ctrl *ctrl)
{
	int ret = 0;
	struct hi1339 *hi1339 = container_of(ctrl->handler, struct hi1339, ctrl_handler);
	struct i2c_client *client = v4l2_get_subdevdata(&hi1339->sd);

	dev_info(&client->dev, "---- %s, CMD:0x%x\n", __func__, ctrl->id);
	switch (ctrl->id) {

	case V4L2_CID_VBLANK:
		dev_info(&client->dev, "---- V4L2_CID_VBLANK:0x%x\n", V4L2_CID_VBLANK);
		ctrl->val = hi1339->cur_mode->vts_def - hi1339->cur_mode->height;
		break;

	case V4L2_CID_HBLANK:
		dev_info(&client->dev, "---- V4L2_CID_HBLANK:0x%x\n", V4L2_CID_HBLANK);
		ctrl->val = to_pixels_per_line(hi1339->cur_mode->hts,
                                       hi1339->cur_mode->link_freq_index)
                                    - hi1339->cur_mode->width;
		if (ctrl->val < 1)
			ctrl->val = 1;
		break;
	case V4L2_CID_MTK_SOF_TIMEOUT_VALUE:
		if (ctrl->val < (10000000 / hi1339->cur_mode->max_framerate))
			ctrl->val = 10000000 / hi1339->cur_mode->max_framerate;

		dev_info(&client->dev, "---- V4L2_CID_MTK_SOF_TIMEOUT_VALUE:%d\n", ctrl->val);
		break;

	case V4L2_CID_MTK_STAGGER_INFO:
	{
		struct mtk_stagger_info *info = ctrl->p_new.p;
		u32 scenario_id = 0;
        scenario_id = hi1339->cur_mode->mode_id;
		g_stagger_info(scenario_id, info);
	}
		break;

	case V4L2_CID_MTK_FRAME_DESC:
	{
		struct mtk_mbus_frame_desc *fd = ctrl->p_new.p;
		u32 scenario_id = 0;
        scenario_id = hi1339->cur_mode->mode_id;

		dev_info(&client->dev, "---- V4L2_CID_MTK_FRAME_DESC:0x%x\n",
		  V4L2_CID_MTK_FRAME_DESC);
		get_frame_desc(scenario_id, fd);
	}
		break;

	case V4L2_CID_MTK_CUST_SENSOR_PIXEL_RATE:
		dev_info(&client->dev, "---- V4L2_CID_MTK_CUST_SENSOR_PIXEL_RATE:0x%x\n",
		  V4L2_CID_MTK_CUST_SENSOR_PIXEL_RATE);
		ctrl->val = hi1339->cur_mode->mipi_pixel_rate;
		break;

	case V4L2_CID_MTK_SENSOR_PIXEL_RATE:
		dev_info(&client->dev, "---- V4L2_CID_MTK_SENSOR_PIXEL_RATE:0x%x\n",
		  V4L2_CID_MTK_SENSOR_PIXEL_RATE);
		dev_dbg(&client->dev, "----mipi_pixel_rate: %d\n",
		  hi1339->cur_mode->mipi_pixel_rate);
		ctrl->val = hi1339->cur_mode->mipi_pixel_rate;
		break;

	case V4L2_CID_MTK_SENSOR_STATIC_PARAM:
	{
		struct mtk_sensor_static_param *info = ctrl->p_new.p;
		u32 scenario_id = 0;

		dev_info(&client->dev, "---- V4L2_CID_MTK_SENSOR_STATIC_PARAM:0x%x\n",
		  V4L2_CID_MTK_SENSOR_STATIC_PARAM);
		get_static_params(hi1339, scenario_id, info);
		dev_info(&client->dev,
		  "[scenario %d]:fps: %d vb: %d hb: %d pixelrate: %d cust_pixel_rate: %d\n",
            info->scenario_id, info->fps, info->vblank,
            info->hblank, info->pixelrate, info->cust_pixelrate);
	}
		break;

	/*
	 * The MTK_CID_xxx below are not necessary to implement, but they should return 0
	 * to avoid middle-ware execute error flow.
	 */
	case V4L2_CID_MTK_CSI_PARAM:
		dev_info(&client->dev, "---- V4L2_CID_MTK_CSI_PARAM\n");
		break;

	case V4L2_CID_MTK_MAX_FPS:
		dev_info(&client->dev, "---- V4L2_CID_MTK_MAX_FPS\n");
		break;

	case V4L2_CID_MTK_ANTI_FLICKER:
		dev_info(&client->dev, "---- V4L2_CID_MTK_ANTI_FLICKER\n");
		break;

	case V4L2_CID_VSYNC_NOTIFY:
		dev_info(&client->dev, "---- V4L2_CID_VSYNC_NOTIFY\n");
		break;

	case V4L2_CID_MTK_STAGGER_AE_CTRL:
		dev_info(&client->dev, "---- V4L2_CID_MTK_STAGGER_AE_CTRL\n");
		break;

	default:
		dev_info(&client->dev, "[hi1339] %s, un-support CMD: 0x%x\n", __func__, ctrl->id);
		ret = -EINVAL;
		break;
	}

	return ret;
}

static int hi1339_g_volatile_ctrl(struct v4l2_ctrl *ctrl)
{
	int ret = 0;

	switch (ctrl->id) {
	default:
		ret = get_ext_ctrl(ctrl);
		break;
	}

	return ret;
}

static int try_ext_ctrl(struct v4l2_ctrl *ctrl)
{
	int ret = 0;
	struct hi1339 *hi1339 = container_of(ctrl->handler, struct hi1339, ctrl_handler);
	struct i2c_client *client = v4l2_get_subdevdata(&hi1339->sd);

	switch (ctrl->id) {
	/*
	 * The MTK_CID_xxx below are not necessary to implement, but they should return 0
	 * to avoid middle-ware execute error flow.
	 */
	case V4L2_CID_TEST_PATTERN:
	case V4L2_CID_MTK_SENSOR_TEST_PATTERN_DATA:
	case V4L2_CID_MTK_ANTI_FLICKER:
	case V4L2_CID_MTK_MAX_FPS:
	case V4L2_CID_MTK_STAGGER_AE_CTRL:
	case V4L2_CID_MTK_STAGGER_INFO:
	case V4L2_CID_VSYNC_NOTIFY:
		dev_info(&client->dev, "[hi1339] try ext_ctrl CMD: 0x%x (%s : %d)\n",
		  ctrl->id, __func__, __LINE__);
		ret = 0;
		break;

	case V4L2_CID_MTK_SENSOR_STATIC_PARAM:
		dev_info(&client->dev, "[hi1339] try ext_ctrl CMD: 0x%x (%s : %d)\n",
		  ctrl->id, __func__, __LINE__);
		get_ext_ctrl(ctrl);
		ret = 0;
		break;

	default:
		dev_dbg(&client->dev, "[hi1339] un-handle CMD: 0x%x (%s : %d)\n",
		  ctrl->id, __func__, __LINE__);
		ret = -EINVAL;
		break;
	}

	return ret;
}

static int hi1339_try_ctrl(struct v4l2_ctrl *ctrl)
{
	int ret = 0;

	switch (ctrl->id) {
	default:
		ret = try_ext_ctrl(ctrl);
		break;
	}

	return ret;
}


const struct v4l2_ctrl_ops hi1339_ctrl_ops = {
	.g_volatile_ctrl = hi1339_g_volatile_ctrl,
	.try_ctrl = hi1339_try_ctrl,
	.s_ctrl = hi1339_set_ctrl,
};

static const struct v4l2_ctrl_config cfg_mtkcam_pixel_rate = {
	.ops = &hi1339_ctrl_ops,
	.id = V4L2_CID_MTK_SENSOR_PIXEL_RATE,
	.name = "pixel rate",
	.type = V4L2_CTRL_TYPE_INTEGER,
	.flags = V4L2_CTRL_FLAG_READ_ONLY | V4L2_CTRL_FLAG_VOLATILE,
	.max = 0x7fffffff,
	.step = 1,
};

static const struct v4l2_ctrl_config cfg_mtkcam_cust_pixel_rate = {
	.ops = &hi1339_ctrl_ops,
	.id = V4L2_CID_MTK_CUST_SENSOR_PIXEL_RATE,
	.name = "customized pixel rate",
	.type = V4L2_CTRL_TYPE_INTEGER,
	.flags = V4L2_CTRL_FLAG_READ_ONLY | V4L2_CTRL_FLAG_VOLATILE,
	.max = 0x7fffffff,
	.step = 1,
};

static struct v4l2_ctrl_config cfg_fd_ctrl = {
	.ops = &hi1339_ctrl_ops,
	.id = V4L2_CID_MTK_FRAME_DESC,
	.name = "frame_des_ctrl",
	.type = V4L2_CTRL_TYPE_U32,
	.flags = V4L2_CTRL_FLAG_READ_ONLY | V4L2_CTRL_FLAG_VOLATILE,
	.max = 0xffffffff,
	.step = 1,
	.dims = {sizeof_u32(struct mtk_mbus_frame_desc)},
};

static struct v4l2_ctrl_config cfg_csi_param_ctrl = {
	.ops = &hi1339_ctrl_ops,
	.id = V4L2_CID_MTK_CSI_PARAM,
	.name = "mtk_csi_param",
	.type = V4L2_CTRL_TYPE_U32,
	.flags = V4L2_CTRL_FLAG_READ_ONLY | V4L2_CTRL_FLAG_VOLATILE,
	.max = 0xffffffff,
	.step = 1,
	.dims = {sizeof_u32(struct mtk_csi_param)},
};

static const struct v4l2_ctrl_config cfg_static_param = {
	.ops = &hi1339_ctrl_ops,
	.id = V4L2_CID_MTK_SENSOR_STATIC_PARAM,
	.name = "static param by scenario",
	.type = V4L2_CTRL_TYPE_U32,
	.flags = V4L2_CTRL_FLAG_VOLATILE,
	.max = 0xffff,
	.step = 1,
	.dims = {sizeof_u32(struct mtk_sensor_static_param)},
};

static struct v4l2_ctrl_config cfg_ae_ctrl = {
	.ops = &hi1339_ctrl_ops,
	.id = V4L2_CID_MTK_STAGGER_AE_CTRL,
	.name = "ae_ctrl",
	.type = V4L2_CTRL_TYPE_U32,
	.flags = V4L2_CTRL_FLAG_EXECUTE_ON_WRITE,
	.max = 0xffffffff,
	.step = 1,
	.dims = {sizeof_u32(struct mtk_hdr_ae)},
};

static const struct v4l2_ctrl_config cfg_mtkcam_sof_timeout_value = {
	.ops = &hi1339_ctrl_ops,
	.id = V4L2_CID_MTK_SOF_TIMEOUT_VALUE,
	.name = "sof timeout value",
	.type = V4L2_CTRL_TYPE_INTEGER,
	.flags = V4L2_CTRL_FLAG_READ_ONLY | V4L2_CTRL_FLAG_VOLATILE,
	.max = 0x7fffffff,
	.step = 1,
};

static const struct v4l2_ctrl_config cfg_stagger_info = {
	.ops = &hi1339_ctrl_ops,
	.id = V4L2_CID_MTK_STAGGER_INFO,
	.name = "stagger info",
	.type = V4L2_CTRL_TYPE_U32,
	.flags = V4L2_CTRL_FLAG_VOLATILE,
	.max = 0xffff,
	.step = 1,
	.dims = {sizeof_u32(struct mtk_stagger_info)},
};

static const struct v4l2_ctrl_config cfg_max_fps = {
	.ops = &hi1339_ctrl_ops,
	.id = V4L2_CID_MTK_MAX_FPS,
	.name = "max_fps",
	.type = V4L2_CTRL_TYPE_INTEGER,
	.flags = V4L2_CTRL_FLAG_EXECUTE_ON_WRITE,
	.max = 0xffff,
	.step = 1,
};

static const struct v4l2_ctrl_config cfg_anti_flicker = {
	.ops = &hi1339_ctrl_ops,
	.id = V4L2_CID_MTK_ANTI_FLICKER,
	.name = "anti_flicker",
	.type = V4L2_CTRL_TYPE_BOOLEAN,
	.max = 1,
	.step = 1,
};


static const struct v4l2_ctrl_config cfg_vsync_notify = {
	.ops = &hi1339_ctrl_ops,
	.id = V4L2_CID_VSYNC_NOTIFY,
	.name = "vsync_notify",
	.type = V4L2_CTRL_TYPE_INTEGER,
	.flags = V4L2_CTRL_FLAG_EXECUTE_ON_WRITE,
	.max = 0xffff,
	.step = 1,
};

static const struct v4l2_ctrl_config cfg_test_pattern_data = {
	.ops = &hi1339_ctrl_ops,
	.id = V4L2_CID_MTK_SENSOR_TEST_PATTERN_DATA,
	.name = "test_pattern_data",
	.type = V4L2_CTRL_TYPE_U32,
	.flags = V4L2_CTRL_FLAG_EXECUTE_ON_WRITE,
	.max = 0xffffffff,
	.step = 1,
	.dims = {sizeof_u32(struct mtk_test_pattern_data)},
};

static int hi1339_init_ext_controls(struct v4l2_ctrl_handler *ctrl_hdlr)
{
	v4l2_ctrl_new_custom(ctrl_hdlr, &cfg_fd_ctrl, NULL);

	/* pixel rate for try control*/
	v4l2_ctrl_new_custom(ctrl_hdlr, &cfg_mtkcam_pixel_rate, NULL);

	/* pixel rate for special output timing*/
	v4l2_ctrl_new_custom(ctrl_hdlr, &cfg_mtkcam_cust_pixel_rate, NULL);

	v4l2_ctrl_new_custom(ctrl_hdlr, &cfg_csi_param_ctrl, NULL);
	v4l2_ctrl_new_custom(ctrl_hdlr, &cfg_static_param, NULL);
	v4l2_ctrl_new_custom(ctrl_hdlr, &cfg_max_fps, NULL);
	v4l2_ctrl_new_custom(ctrl_hdlr, &cfg_test_pattern_data, NULL);
	v4l2_ctrl_new_custom(ctrl_hdlr, &cfg_vsync_notify, NULL);
	v4l2_ctrl_new_custom(ctrl_hdlr, &cfg_anti_flicker, NULL);
	v4l2_ctrl_new_custom(ctrl_hdlr, &cfg_stagger_info, NULL);
	v4l2_ctrl_new_custom(ctrl_hdlr, &cfg_mtkcam_sof_timeout_value, NULL);
	v4l2_ctrl_new_custom(ctrl_hdlr, &cfg_ae_ctrl, NULL);
	return 0;
}

static int hi1339_start_streaming(struct hi1339 *hi1339)
{
	const struct hi1339_mode *mode;
	const struct hi1339_reg_list *reg_list;
	int link_freq_index;

	int ret;
	u32 vals = 0;

	dev_info(hi1339->dev, "%s ++\n", __func__);

	mutex_lock(&hi1339->mutex);

	link_freq_index = hi1339->cur_mode->link_freq_index;
//	  link_freq_index = HI1339_LINK_FREQ_DEFAULT_MBPS_INDEX;
	reg_list = &link_freq_configs[link_freq_index].reg_list;
	ret = hi1339_write_reg_list(hi1339, reg_list);
	if (ret) {
		dev_err(hi1339->dev, "failed to set mode");
		return ret;
	}

#if 0
	mode = v4l2_find_nearest_size(hi1339_modes,
				ARRAY_SIZE(hi1339_modes), width, height,
				hi1339->fmt.width, hi1339->fmt.height);
#else
	mode = hi1339->cur_mode;
#endif

	dev_info(hi1339->dev, "----write regtbl: mode(W x H:%d x %d)",
		mode->width, mode->height);

	reg_list = &mode->reg_list;
	ret = hi1339_write_reg_list(hi1339, reg_list);
	if (ret < 0) {
		dev_err(hi1339->dev, "could not sent mode table %d\n", ret);
		goto error;
	}
	ret = __v4l2_ctrl_handler_setup(&hi1339->ctrl_handler);
	if (ret < 0) {
		dev_err(hi1339->dev, "could not sync v4l2 controls\n");
		goto error;
	}

	ret = hi1339_write_reg(hi1339, HI1339_STRAEMING_REG,
						  HI1339_REG_VALUE_16BIT, HI1339_MODE_STREAMING);

	if (ret) {
		dev_err(hi1339->dev, "failed to set stream on");
		return ret;
	}

	ret = hi1339_read_reg(hi1339, HI1339_STRAEMING_REG,
						HI1339_REG_VALUE_16BIT, &vals);
	if (ret) {
		dev_err(hi1339->dev, "read STRAEMING_REG register failed: %d\n", ret);
	}
	dev_info(hi1339->dev, "---- stream: 0x%x --\n", vals);

	mutex_unlock(&hi1339->mutex);

	dev_info(hi1339->dev, "%s --\n", __func__);

	return 0;

error:
	mutex_unlock(&hi1339->mutex);
	return ret;
}

static int hi1339_stop_streaming(struct hi1339 *hi1339)
{
	int ret;
	u32 vals = 0;

	dev_info(hi1339->dev, "%s ++\n", __func__);

	ret = hi1339_write_reg(hi1339, HI1339_STRAEMING_REG,
			      HI1339_REG_VALUE_16BIT, HI1339_MODE_STANDBY);
	if (ret) {
		dev_err(hi1339->dev, "failed to set stream off");
		return ret;
	}

	ret = hi1339_read_reg(hi1339, HI1339_STRAEMING_REG,
                            HI1339_REG_VALUE_16BIT, &vals);
	if (ret) {
		dev_err(hi1339->dev, "read STRAEMING_REG register failed: %d\n", ret);
	}
	dev_info(hi1339->dev, "---- stream: 0x%x --\n", vals);

	dev_info(hi1339->dev, "%s --\n", __func__);

	return ret;
}

static int hi1339_s_stream(struct v4l2_subdev *subdev, int enable)
{
	struct hi1339 *hi1339 = to_hi1339(subdev);
	int ret;

	if (hi1339->streaming == enable)
		return 0;

	if (enable) {
		ret = pm_runtime_resume_and_get(hi1339->dev);
		if (ret < 0)
			return ret;

		ret = hi1339_start_streaming(hi1339);
		if (ret < 0)
			goto err_rpm_put;
	} else {
		ret = hi1339_stop_streaming(hi1339);
		if (ret < 0)
			goto err_rpm_put;
		pm_runtime_put(hi1339->dev);
	}

	hi1339->streaming = enable;
	return 0;

err_rpm_put:
	pm_runtime_put(hi1339->dev);
	return ret;
}

static int hi1339_g_mbus_config(struct v4l2_subdev *sd, unsigned int pad,
		struct v4l2_mbus_config *config)
{
	config->type = V4L2_MBUS_CSI2_DPHY;
    config->bus.mipi_csi2.num_data_lanes = 4;
    config->bus.mipi_csi2.flags = 0;
	return 0;
}

static int hi1339_g_frame_interval(struct v4l2_subdev *subdev,
				   struct v4l2_subdev_frame_interval *fival)
{
	fival->interval.numerator = 1;
	fival->interval.denominator = HI1339_FPS;

	return 0;
}

static int hi1339_enum_frame_interval(struct v4l2_subdev *subdev,
				struct v4l2_subdev_state *sd_state,
				struct v4l2_subdev_frame_interval_enum *fie)
{
	const struct hi1339_mode *mode;

	if (fie->index != 0)
		return -EINVAL;

	mode = v4l2_find_nearest_size(hi1339_modes,
				ARRAY_SIZE(hi1339_modes), width, height,
				fie->width, fie->height);

	fie->code = HI1339_MBUS_CODE;
	fie->width = mode->width;
	fie->height = mode->height;
	fie->interval.numerator = 1;
	fie->interval.denominator = HI1339_FPS;

	return 0;
}

static const struct v4l2_subdev_video_ops hi1339_video_ops = {
	.s_stream = hi1339_s_stream,
	.g_frame_interval = hi1339_g_frame_interval,
	.s_frame_interval = hi1339_g_frame_interval,
};

static const struct v4l2_subdev_pad_ops hi1339_subdev_pad_ops = {
	.enum_mbus_code = hi1339_enum_mbus_code,
	.enum_frame_size = hi1339_enum_frame_size,
	.enum_frame_interval = hi1339_enum_frame_interval,
	.get_fmt = hi1339_get_format,
	.set_fmt = hi1339_set_format,
	.get_selection = hi1339_get_selection,
	.init_cfg = hi1339_entity_init_cfg,
	.get_mbus_config = hi1339_g_mbus_config,
};

static const struct v4l2_subdev_ops hi1339_subdev_ops = {
	.core = &hi1339_core_ops,
	.video = &hi1339_video_ops,
	.pad = &hi1339_subdev_pad_ops,
};

static const struct regmap_config sensor_regmap_config = {
	.reg_bits = 16,
	.val_bits = 8,
	.cache_type = REGCACHE_RBTREE,
};

static int hi1339_get_regulators(struct device *dev, struct hi1339 *hi1339)
{
	unsigned int i;

	for (i = 0; i < HI1339_NUM_SUPPLIES; i++)
		hi1339->supplies[i].supply = hi1339_supply_name[i];

	return devm_regulator_bulk_get(dev, HI1339_NUM_SUPPLIES,
				       hi1339->supplies);
}

static int hi1339_parse_fwnode(struct device *dev)
{
	struct fwnode_handle *endpoint;
	struct v4l2_fwnode_endpoint bus_cfg = {
		.bus_type = V4L2_MBUS_CSI2_DPHY,
	};
	unsigned int i, j;
	int ret;

	endpoint = fwnode_graph_get_next_endpoint(dev_fwnode(dev), NULL);
	if (!endpoint) {
		dev_err(dev, "endpoint node not found\n");
		return -EINVAL;
	}

	ret = v4l2_fwnode_endpoint_alloc_parse(endpoint, &bus_cfg);
	if (ret) {
		dev_err(dev, "parsing endpoint node failed\n");
		goto done;
	}

	if (!bus_cfg.nr_of_link_frequencies) {
		dev_err(dev, "no link frequencies defined");
		ret = -EINVAL;
		goto done;
	}

	for (i = 0; i < ARRAY_SIZE(link_freq_menu_items); i++) {
		for (j = 0; j < bus_cfg.nr_of_link_frequencies; j++) {
			if (link_freq_menu_items[i] == bus_cfg.link_frequencies[j])
				break;
		}

		if (j == bus_cfg.nr_of_link_frequencies) {
			dev_err(dev, "no link frequency %lld supported, please check DT",
				link_freq_menu_items[i]);
			ret = -EINVAL;
			goto done;
		}
	}

done:
	v4l2_fwnode_endpoint_free(&bus_cfg);
	fwnode_handle_put(endpoint);
	return ret;
}

static int __maybe_unused hi1339_suspend(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct hi1339 *hi1339 = to_hi1339(sd);

	if (hi1339->streaming)
		hi1339_stop_streaming(hi1339);

	return 0;
}

static int __maybe_unused hi1339_resume(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct hi1339 *hi1339 = to_hi1339(sd);
	int ret;

	if (hi1339->streaming) {
		ret = hi1339_start_streaming(hi1339);
		if (ret)
			goto error;
	}

	return 0;

error:
	hi1339_stop_streaming(hi1339);
	hi1339->streaming = 0;
	return ret;
}

static int hi1339_init_controls(struct hi1339 *hi1339)
{
	struct v4l2_ctrl_handler *ctrl_hdlr;
	s64 exposure_max, h_blank;
	int ret;

	ctrl_hdlr = &hi1339->ctrl_handler;
	ret = v4l2_ctrl_handler_init(ctrl_hdlr, 8);
	if (ret)
		return ret;

	ctrl_hdlr->lock = &hi1339->mutex;
	hi1339->link_freq = v4l2_ctrl_new_int_menu(ctrl_hdlr, &hi1339_ctrl_ops,
						  V4L2_CID_LINK_FREQ,
					ARRAY_SIZE(link_freq_menu_items) - 1,
					0, link_freq_menu_items);
	if (hi1339->link_freq)
		hi1339->link_freq->flags |= V4L2_CTRL_FLAG_READ_ONLY;

	hi1339->pixel_rate = v4l2_ctrl_new_std
				(ctrl_hdlr, &hi1339_ctrl_ops,
				 V4L2_CID_PIXEL_RATE, 0,
				 to_pixel_rate(HI1339_LINK_FREQ_1440MBPS),
				 1,
				 to_pixel_rate(HI1339_LINK_FREQ_1440MBPS));
	hi1339->vblank = v4l2_ctrl_new_std(ctrl_hdlr, &hi1339_ctrl_ops,
					  V4L2_CID_VBLANK,
					  hi1339->cur_mode->vts_min -
					  hi1339->cur_mode->height,
					  HI1339_FLL_MAX -
					  hi1339->cur_mode->height, 1,
					  hi1339->cur_mode->vts_def -
					  hi1339->cur_mode->height);

	h_blank = hi1339->cur_mode->hts - hi1339->cur_mode->width;

	hi1339->hblank = v4l2_ctrl_new_std(ctrl_hdlr, &hi1339_ctrl_ops,
					  V4L2_CID_HBLANK, h_blank, h_blank, 1,
					  h_blank);
	if (hi1339->hblank)
		hi1339->hblank->flags |= V4L2_CTRL_FLAG_READ_ONLY;

	v4l2_ctrl_new_std(ctrl_hdlr, &hi1339_ctrl_ops, V4L2_CID_ANALOGUE_GAIN,
			  HI1339_AGAIN_MIN, HI1339_AGAIN_MAX,
			  HI1339_AGAIN_STEP, HI1339_AGAIN_MIN);
	v4l2_ctrl_new_std(ctrl_hdlr, &hi1339_ctrl_ops, V4L2_CID_DIGITAL_GAIN,
			  HI1339_DGAIN_MIN, HI1339_DGAIN_MAX,
			  HI1339_DGAIN_STEP, HI1339_DGAIN_DEFAULT);
	exposure_max = hi1339->cur_mode->vts_def - HI1339_EXPOSURE_MAX_MARGIN;
	hi1339->exposure = v4l2_ctrl_new_std(ctrl_hdlr, &hi1339_ctrl_ops,
						V4L2_CID_EXPOSURE,
						HI1339_EXPOSURE_MIN, exposure_max,
						HI1339_EXPOSURE_STEP,
						exposure_max);
	v4l2_ctrl_new_std_menu_items(ctrl_hdlr, &hi1339_ctrl_ops,
					 V4L2_CID_TEST_PATTERN,
					 ARRAY_SIZE(hi1339_test_pattern_menu) - 1,
					 0, 0, hi1339_test_pattern_menu);
	hi1339->hflip = v4l2_ctrl_new_std(ctrl_hdlr, &hi1339_ctrl_ops,
					 V4L2_CID_HFLIP, 0, 1, 1, 0);
	hi1339->vflip = v4l2_ctrl_new_std(ctrl_hdlr, &hi1339_ctrl_ops,
					 V4L2_CID_VFLIP, 0, 1, 1, 0);

	if (ctrl_hdlr->error)
		return ctrl_hdlr->error;

	hi1339->sd.ctrl_handler = ctrl_hdlr;

	return 0;
}



static int hi1339_probe(struct i2c_client *client)
{
	struct device *dev = &client->dev;
	struct hi1339 *hi1339;
	int ret;

    dev_info(dev, "--- %s +", __func__);

	ret = hi1339_parse_fwnode(dev);
	if (ret)
		return ret;

	hi1339 = devm_kzalloc(dev, sizeof(*hi1339), GFP_KERNEL);
	if (!hi1339)
		return -ENOMEM;

	hi1339->dev = dev;

	hi1339->xclk = devm_clk_get(dev, NULL);
	if (IS_ERR(hi1339->xclk)) {
		dev_err(dev, "could not get xclk\n");
		return PTR_ERR(hi1339->xclk);
	}

	ret = clk_set_rate(hi1339->xclk, HI1339_DEFAULT_CLK_FREQ);
	if (ret) {
		dev_err(dev, "could not set xclk frequency\n");
		return ret;
	}

	ret = hi1339_get_regulators(dev, hi1339);
	if (ret < 0) {
		dev_err(dev, "cannot get regulators\n");
		return ret;
	}

	hi1339->enable_gpio = devm_gpiod_get(dev, "enable", GPIOD_OUT_LOW);
	if (IS_ERR(hi1339->enable_gpio)) {
		dev_err(dev, "cannot get enable gpio\n");
		return PTR_ERR(hi1339->enable_gpio);
	}

	hi1339->regmap = devm_regmap_init_i2c(client, &sensor_regmap_config);
	if (IS_ERR(hi1339->regmap)) {
		dev_err(dev, "regmap init failed\n");
		return PTR_ERR(hi1339->regmap);
	}

	v4l2_i2c_subdev_init(&hi1339->sd, client, &hi1339_subdev_ops);


	/*
	 * Enable power initially, to avoid warnings
	 * from clk_disable on power_off
	 */
	hi1339_power_on(hi1339->dev);

	ret = hi1339_identify_module(hi1339);
	if (ret) {
		dev_err(&client->dev, "failed to find sensor: %d\n", ret);
		return ret;
	}

	mutex_init(&hi1339->mutex);
	hi1339->cur_mode = &hi1339_modes[0];

	ret = hi1339_init_controls(hi1339);
	if (ret) {
		dev_err(&client->dev, "failed to init controls: %d", ret);
		goto free_ctrl;
	}

	hi1339->sd.flags |= V4L2_SUBDEV_FL_HAS_DEVNODE;
	hi1339->pad.flags = MEDIA_PAD_FL_SOURCE;
	hi1339->sd.dev = &client->dev;
	hi1339->sd.entity.function = MEDIA_ENT_F_CAM_SENSOR;

	// Init ExtCMD
	ret = hi1339_init_ext_controls(&hi1339->ctrl_handler);
	if (ret) {
		dev_err(&client->dev, "failed to init controls: %d", ret);
		goto free_ctrl;
	}

	dev_dbg(&client->dev, "hi1339->sd.name: %s, dev->of_node->name: %s\n",
		hi1339->sd.name, dev->of_node->name);
	if (V4L2_SUBDEV_NAME_SIZE - strlen(hi1339->sd.name) - 2
		< strlen(dev->of_node->name)) {
		dev_err(&client->dev,
			"the string length of (sd.name + of_node->name) is too long.\n");
		return -EINVAL;
	}
	strncat(hi1339->sd.name, " ", 1);
	strncat(hi1339->sd.name, dev->of_node->name,
		V4L2_SUBDEV_NAME_SIZE - strlen(hi1339->sd.name) - 2);
	dev_dbg(&client->dev, "after: hi1339->sd.name: %s\n", hi1339->sd.name);


	ret = media_entity_pads_init(&hi1339->sd.entity, 1, &hi1339->pad);
	if (ret < 0) {
		dev_err(dev, "could not register media entity\n");
		goto free_ctrl;
	}

	hi1339_entity_init_cfg(&hi1339->sd, NULL);

	ret = v4l2_async_register_subdev_sensor(&hi1339->sd);
	if (ret < 0) {
		dev_err(dev, "could not register v4l2 device\n");
		goto free_entity;
	}

	pm_runtime_set_active(hi1339->dev);
	pm_runtime_enable(hi1339->dev);
	pm_runtime_idle(hi1339->dev);


    dev_info(dev, "--- %s -", __func__);

	return 0;

free_entity:
	media_entity_cleanup(&hi1339->sd.entity);
free_ctrl:
	mutex_destroy(&hi1339->mutex);
	v4l2_ctrl_handler_free(&hi1339->ctrl_handler);
	pm_runtime_disable(hi1339->dev);

	return ret;
}

static int hi1339_remove(struct i2c_client *client)
{
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct hi1339 *hi1339 = to_hi1339(sd);

	v4l2_async_unregister_subdev(&hi1339->sd);
	media_entity_cleanup(&hi1339->sd.entity);
	v4l2_ctrl_handler_free(&hi1339->ctrl_handler);

	pm_runtime_disable(&client->dev);
	pm_runtime_set_suspended(&client->dev);

	mutex_destroy(&hi1339->mutex);

	return 0;
}

static const struct of_device_id hi1339_of_match[] = {
	{ .compatible = "Hynix,hi1339" },
	{ }
};
MODULE_DEVICE_TABLE(of, hi1339_of_match);

static const struct dev_pm_ops hi1339_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(hi1339_suspend, hi1339_resume)
	SET_RUNTIME_PM_OPS(hi1339_power_off, hi1339_power_on, NULL)
};

static struct i2c_driver hi1339_i2c_driver = {
	.driver = {
		.of_match_table = hi1339_of_match,
		.pm = &hi1339_pm_ops,
		.name  = "hi1339",
	},
	.probe_new  = hi1339_probe,
	.remove = hi1339_remove,
};

module_i2c_driver(hi1339_i2c_driver);

MODULE_DESCRIPTION("Hynix hi1339 Camera driver");
MODULE_AUTHOR("Zhi Mao <zhi.mao@mediatek.com>");
MODULE_LICENSE("GPL v2");
