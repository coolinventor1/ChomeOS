#include <linux/delay.h>
#include <linux/of_irq.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/nvmem-consumer.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/io.h>
#include <linux/thermal.h>
#include <linux/reset.h>
#include <linux/types.h>
#include <linux/clk.h>
#include <linux/cpu_pm.h>
#include <linux/bits.h>
#include "tz_soc_lvts.h"
#include "lvts_platform.h"
/*==================================================
 * Global variable
 *==================================================
 */
static struct tz_soc_lvts *g_tz_data;
/*==================================================
 * Function Phototype
 *==================================================
 */
static void lvts_writel_print(unsigned int val, void *addr);
static void lvts_write_device(unsigned int left_16_bits, unsigned int reg_idx,
unsigned int data, int tc_id);
static unsigned int lvts_read_device(unsigned int reg_idx, int tc_id);
static unsigned int lvts_get_efuse_by_offset(unsigned int addr_offset);
static unsigned int lvts_get_efuse_with_mask(unsigned int addr_offset,
	unsigned int mask);
static void lvts_device_wait_counting_finished(int tc_id);
static void lvts_set_hw_filter(int tc_id);
static void lvts_set_polling_speed(int tc_id);
static void lvts_tc_interrupt_handler(int tc_id);
static void mt6779_lvts_prepare_calibration_data(void);
static void mt6779_lvts_device_enable_and_init(void);
static void mt6779_lvts_device_read_count_rc_n(void);
static void mt6779_lvts_set_calibration_data(void);
static void mt6779_lvts_init_thermal_controller(void);
static irqreturn_t mt6779_lvts_all_tc_interrupt_handler(int irq, void *dev_id);
static void mt6785_lvts_prepare_calibration_data(void);
static void mt6785_lvts_device_enable_and_init(void);
static void mt6785_lvts_device_enable_auto_rck(void);
static void mt6785_lvts_device_read_count_rc_n(void);
static void mt6785_lvts_set_calibration_data(void);
static void mt6785_lvts_init_thermal_controller(void);
static irqreturn_t mt6785_lvts_all_tc_interrupt_handler(int irq, void *dev_id);
/*==================================================
 * LVTS platfrom code
 *==================================================
 */
/*==================================================
 * LVTS MT6779
 *==================================================
 */
static struct lvts_tc_settings g_mt6779_tc_settings[MT6779_NUM_LVTS] = {
	[0] = {
		.num_sensor = 2,
		.sensor_map = {MT6779_TS1_0, MT6779_TS1_1},
		.tc_addr_offset = 0x0,
		.tc_speed = {
			.period_unit = 0x00C,
			.group_interval_delay = 0x04F,
			.filter_interval_delay = 0x001,
			.sensor_interval_delay = 0x001,
		},
		.hw_filter = LVTS_FILTER_2_OF_4,
		.dominator_sensing_point = SENSING_POINT1,
		.hw_reboot_trip_point = 117000,
	},
	[1] = {
		.num_sensor = 3,
		.sensor_map = {MT6779_TS2_0, MT6779_TS2_1, MT6779_TS2_2},
		.tc_addr_offset = 0x100,
		.tc_speed = {
			.period_unit = 0x00C,
			.group_interval_delay = 0x04F,
			.filter_interval_delay = 0x001,
			.sensor_interval_delay = 0x001,
		},
		.hw_filter = LVTS_FILTER_2_OF_4,
		.dominator_sensing_point = SENSING_POINT0,
		.hw_reboot_trip_point = 117000,
	},
	[2] = {
		.num_sensor = 2,
		.sensor_map = {MT6779_TS3_0, MT6779_TS3_1},
		.tc_addr_offset = 0x200,
		.tc_speed = {
			.period_unit = 0x00C,
			.group_interval_delay = 0x04F,
			.filter_interval_delay = 0x001,
			.sensor_interval_delay = 0x001,
		},
		.hw_filter = LVTS_FILTER_2_OF_4,
		.dominator_sensing_point = SENSING_POINT1,
		.hw_reboot_trip_point = 117000,
	},
	[3] = {
		.num_sensor = 2,
		.sensor_map = {MT6779_TS4_0, MT6779_TS4_1},
		.tc_addr_offset = 0x300,
		.tc_speed = {
			.period_unit = 0x00C,
			.group_interval_delay = 0x04F,
			.filter_interval_delay = 0x001,
			.sensor_interval_delay = 0x001,
		},
		.hw_filter = LVTS_FILTER_2_OF_4,
		.dominator_sensing_point = SENSING_POINT1,
		.hw_reboot_trip_point = 117000,
	}
};
static struct lvts_platform_data mt6779_lvts_data = {
	.num_tc = MT6779_NUM_LVTS,
	.tc = g_mt6779_tc_settings,
	.num_sensors = MT6779_NUM_TS,
	.msr_raw_mask = 0x7FFF,
	.ops = {
		.lvts_prepare_calibration_data =
			mt6779_lvts_prepare_calibration_data,
		.lvts_device_enable_and_init =
			mt6779_lvts_device_enable_and_init,
		.lvts_device_read_count_rc_n = mt6779_lvts_device_read_count_rc_n,
		.lvts_set_calibration_data = mt6779_lvts_set_calibration_data,
		.lvts_init_thermal_controller = mt6779_lvts_init_thermal_controller,
		.irq_handler = mt6779_lvts_all_tc_interrupt_handler,
	},
	.features = {
		.lvts_device_auto_rck = FEATURE_NOT_SUPPORT,
	},
	.coefficient = {
		.a = -204650,
		.b = 204650,
	},
};
static void mt6779_lvts_prepare_calibration_data(void)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct mt6779_sensor_calibration_data *cal_data;
	int i, offset;
	char buffer[512];

	cal_data = devm_kzalloc(dev, sizeof(*cal_data), GFP_KERNEL);
	if (!cal_data)
		return;

	cal_data->golden_temp =
		lvts_get_efuse_with_mask(0x01B0, GENMASK(7,0));
	cal_data->count[MT6779_TS1_0] =
		lvts_get_efuse_with_mask(0x01C8, GENMASK(23,0));
	cal_data->count_rc[MT6779_TS1_0] =
		lvts_get_efuse_with_mask(0x095C, GENMASK(23,0));
	cal_data->count[MT6779_TS1_1] =
		lvts_get_efuse_with_mask(0x01CC, GENMASK(23,0));
	cal_data->count_rc[MT6779_TS1_1] =
		lvts_get_efuse_with_mask(0x0960, GENMASK(23,0));
	cal_data->count[MT6779_TS2_0] =
		lvts_get_efuse_with_mask(0x093C, GENMASK(23,0));
	cal_data->count_rc[MT6779_TS2_0] =
		lvts_get_efuse_with_mask(0x0964, GENMASK(23,0));
	cal_data->count[MT6779_TS2_1] =
		lvts_get_efuse_with_mask(0x0940, GENMASK(23,0));
	cal_data->count_rc[MT6779_TS2_1] =
		lvts_get_efuse_with_mask(0x0968, GENMASK(23,0));
	cal_data->count[MT6779_TS2_2] =
		lvts_get_efuse_with_mask(0x0944, GENMASK(23,0));
	cal_data->count_rc[MT6779_TS2_2] =
		lvts_get_efuse_with_mask(0x096C, GENMASK(23,0));
	cal_data->count[MT6779_TS3_0] =
		lvts_get_efuse_with_mask(0x0948, GENMASK(23,0));
	cal_data->count_rc[MT6779_TS3_0] =
		(lvts_get_efuse_with_mask(0x01C8, GENMASK(31,24)) >> 8) +
		(lvts_get_efuse_with_mask(0x01CC, GENMASK(31,24)) >> 16)+
		(lvts_get_efuse_with_mask(0x093C, GENMASK(31,24)) >> 24);
	cal_data->count[MT6779_TS3_1] =
		lvts_get_efuse_with_mask(0x094C, GENMASK(23,0));
	cal_data->count_rc[MT6779_TS3_1] =
		(lvts_get_efuse_with_mask(0x0940, GENMASK(31,24)) >> 8) +
		(lvts_get_efuse_with_mask(0x0944, GENMASK(31,24)) >> 16) +
		(lvts_get_efuse_with_mask(0x0948, GENMASK(31,24)) >> 24);
	cal_data->count[MT6779_TS4_0] =
		lvts_get_efuse_with_mask(0x0950, GENMASK(23,0));
	cal_data->count_rc[MT6779_TS4_0] =
		(lvts_get_efuse_with_mask(0x094C, GENMASK(31,24)) >> 8) +
		(lvts_get_efuse_with_mask(0x0950, GENMASK(31,24)) >> 16) +
		(lvts_get_efuse_with_mask(0x0954, GENMASK(31,24)) >> 24);
	cal_data->count[MT6779_TS4_1] =
		lvts_get_efuse_with_mask(0x0954, GENMASK(23,0));
	cal_data->count_rc[MT6779_TS4_1] =
		(lvts_get_efuse_with_mask(0x0958, GENMASK(31,24)) >> 8) +
		(lvts_get_efuse_with_mask(0x095C, GENMASK(31,24)) >> 16) +
		(lvts_get_efuse_with_mask(0x0960, GENMASK(31,24)) >> 24);
	cal_data->count[MT6779_TS9_0] =
		lvts_get_efuse_with_mask(0x0958, GENMASK(23,0));
	cal_data->count_rc[MT6779_TS9_0] =
		(lvts_get_efuse_with_mask(0x0964, GENMASK(31,24)) >> 8) +
		(lvts_get_efuse_with_mask(0x0968, GENMASK(31,24)) >> 16) +
		(lvts_get_efuse_with_mask(0x096C, GENMASK(31,24)) >> 24);

	cal_data->use_fake_efuse = 1;
	if (cal_data->golden_temp != 0) {
		cal_data->use_fake_efuse = 0;
	} else {
		for (i = 0; i < MT6779_NUM_TS; i++) {
			if (cal_data->count[i] != 0 ||
				cal_data->count_rc[i] != 0) {
				cal_data->use_fake_efuse = 0;
				break;
			}
		}
	}

	if (cal_data->use_fake_efuse) {
		/* It means all efuse data are equal to 0 */
		dev_err(dev,
			"[lvts_cal] This sample is not calibrated, fake !!\n");

		cal_data->golden_temp = MT6779_DEFAULT_EFUSE_GOLDEN_TEMP;
		for (i = 0; i < MT6779_NUM_TS; i++) {
			cal_data->count[i] = MT6779_DEFAULT_EFUSE_COUNT;
			cal_data->count_rc[i] = MT6779_DEFAULT_EFUSE_COUNT_RC;
		}
	}

	lvts_data->calibration_data = (void *)(cal_data);
	lvts_data->coefficient.golden_temp = cal_data->golden_temp;

	dev_info(dev, "[lvts_cal] golden_temp = %d\n", cal_data->golden_temp);

	offset = sprintf(buffer, "[lvts_cal] num:g_count:g_count_rc ");
	for (i = 0; i < MT6779_NUM_TS; i++)
		offset += sprintf(buffer + offset, "%d:%d:%d ",
				i, cal_data->count[i], cal_data->count_rc[i]);

	buffer[offset] = '\0';
	dev_info(dev, "%s\n", buffer);
}
static void mt6779_lvts_device_enable_and_init(void)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	int i;

	for (i = 0; i < lvts_data->num_tc; i++) {
		/* Release Counting StateMachine */
		lvts_write_device(0x8103, 0x03, 0x00, i);
		/* TS_EN */
		lvts_write_device(0x8103, 0x08, 0x07, i);
		/* Enable CHOP_EN */
		lvts_write_device(0x8103, 0x09, 0x81, i);
		/* Set TS_RSV */
		lvts_write_device(0x8103, 0x0C, 0x7C, i);
		/* Update TSBG_RSV */
		lvts_write_device(0x8103, 0x0A, 0xA8, i);
		/* Toggle TSDIV_EN & TSVCO_TG */
		lvts_write_device(0x8103, 0x08, 0x0E, i);
		/* Toggle TSDIV_EN & TSVCO_TG */
		lvts_write_device(0x8103, 0x08, 0x07, i);
	}
}
static void mt6779_lvts_device_read_count_rc_n(void)
{

	/* Resistor-Capacitor Calibration */
	/* count_RC_N: count RC now */
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	struct mt6779_sensor_calibration_data *cal_data;
	unsigned int offset, s_index, data;
	int i, j;
	char buffer[512];

	cal_data = (struct mt6779_sensor_calibration_data *)
			lvts_data->calibration_data;

	for (i = 0; i < lvts_data->num_tc; i++) {
		/* RG_TSV2F_RSV[3:0] = 4'hC */
		lvts_write_device(0x8103, 0x0B, 0x0C, i);
		/* Set LVTS device window 50us */
		lvts_write_device(0x8103, 0x05, 0x00, i);
		lvts_write_device(0x8103, 0x04, 0x50, i);
		for (j = 0; j < lvts_tc[i].num_sensor; j++) {
			s_index = lvts_tc[i].sensor_map[j];

			/* Select sensor-N with RCK */
			lvts_write_device(0x8103, 0x0D, j, i);
			/* Set Device Single mode */
			lvts_write_device(0x8103, 0x06, 0x78, i);
			/* Wait 8us for device settle + 2us buffer*/
			udelay(10);
			/* Kick-off RCK counting */
			lvts_write_device(0x8103, 0x03, 0x02, i);
			/* wait 1ms */
			usleep_range(1000, 2000);

			lvts_device_wait_counting_finished(i);

			/* Get RCK count data (sensor-N) */
			data = lvts_read_device(0x00, i);

			/* Get RCK value from LSB[23:0] */
			cal_data->count_rc_now[s_index] = (data & GENMASK(23,0));
		}

		/* Recover Setting for Normal Access on
		 * temperature fetch
		 */
		/* RG_TSV2F_RSV[3:0] = 4’h0 */
		lvts_write_device(0x8103, 0x0B, 0x00, i);
		/* Select Sensor-N without RCK */
		lvts_write_device(0x8103, 0x0D, 0x10, i);
		/* Set Device single mode */
		lvts_write_device(0x8103, 0x06, 0xB8, i);
	}

	offset = sprintf(buffer, "[COUNT_RC_NOW] ");
	for (i = 0; i < MT6779_NUM_TS; i++)
		offset += sprintf(buffer + offset, "%d:%d ",
				i, cal_data->count_rc_now[i]);

	buffer[offset] = '\0';
	dev_info(dev, "%s\n", buffer);
}
static void mt6779_lvts_set_calibration_data(void)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	struct mt6779_sensor_calibration_data *cal_data;
	unsigned int offset, s_index, e_data;
	int i, j;

	cal_data = (struct mt6779_sensor_calibration_data *)
		lvts_data->calibration_data;

	for (i = 0; i < lvts_data->num_tc; i++) {
		offset = lvts_tc[i].tc_addr_offset;
		for (j = 0; j < lvts_tc[i].num_sensor; j++) {
			s_index = lvts_tc[i].sensor_map[j];

			e_data = (((unsigned long long int)
				cal_data->count_rc_now[s_index]) *
				cal_data->count[s_index]) /
				cal_data->count_rc[s_index];

			lvts_writel_print(e_data,
					LVTSEDATA00_0 + offset + 0x4 * j);
		}
	}
}
static void mt6779_lvts_init_thermal_controller(void)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset;
	int i;

	for (i = 0; i < lvts_data->num_tc; i++) {
		offset = lvts_tc[i].tc_addr_offset;

		/*  set sensor index of LVTS */
		lvts_writel_print(0x13121110, LVTSTSSEL_0 + offset);
		/*  set calculation scale rules */
		lvts_writel_print(0x00000300, LVTSCALSCALE_0 + offset);

		lvts_set_polling_speed(i);
		lvts_set_hw_filter(i);
	}

}
static irqreturn_t mt6779_lvts_all_tc_interrupt_handler(int irq, void *dev_id)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	unsigned int ret = 0, i, mask = 1;

	ret = readl(THERMINTST);
	ret = ret & 0x7F;
	/* MSB LSB NAME
	 * 6   6   LVTSINT3
	 * 5   5   LVTSINT2
	 * 4   4   LVTSINT1
	 * 3   3   LVTSINT0
	 * 2   2   THERMINT2
	 * 1   1   THERMINT1
	 * 0   0   THERMINT0
	 */

	dev_info(dev, "%s : THERMINTST = 0x%x\n", __func__, ret);
	for (i = 0; i < lvts_data->num_tc; i++) {
		mask = 1 << (i+3); /* shift 3 to skip THERMINT0,1,2 */

		if ((ret & mask) == 0)
			lvts_tc_interrupt_handler(i);
	}

	return IRQ_HANDLED;
}
/*==================================================
 * LVTS MT6785
 *==================================================
 */
static struct lvts_tc_settings g_mt6785_tc_settings[MT6785_NUM_LVTS] = {
	[0] = {
		.num_sensor = 2,
		.sensor_map = {MT6785_TS1_0, MT6785_TS1_1},
		.tc_addr_offset = 0x0,
		.tc_speed = {
			.period_unit = 0x00C,
			.group_interval_delay = 0x001,
			.filter_interval_delay = 0x001,
			.sensor_interval_delay = 0x001,
		},
		.hw_filter = LVTS_FILTER_2_OF_4,
		.dominator_sensing_point = ALL_SENSING_POINTS,
		.hw_reboot_trip_point = 117000,
	},
	[1] = {
		.num_sensor = 3,
		.sensor_map = {MT6785_TS2_0, MT6785_TS2_1, MT6785_TS2_2},
		.tc_addr_offset = 0x100,
		.tc_speed = {
			.period_unit = 0x007,
			.group_interval_delay = 0x001,
			.filter_interval_delay = 0x001,
			.sensor_interval_delay = 0x001,
		},
		.hw_filter = LVTS_FILTER_2_OF_4,
		.dominator_sensing_point = ALL_SENSING_POINTS,
		.hw_reboot_trip_point = 117000,
	},
	[2] = {
		.num_sensor = 2,
		.sensor_map = {MT6785_TS3_0, MT6785_TS3_1},
		.tc_addr_offset = 0x200,
		.tc_speed = {
			.period_unit = 0x00C,
			.group_interval_delay = 0x001,
			.filter_interval_delay = 0x001,
			.sensor_interval_delay = 0x001,
		},
		.hw_filter = LVTS_FILTER_2_OF_4,
		.dominator_sensing_point = ALL_SENSING_POINTS,
		.hw_reboot_trip_point = 117000,
	},
	[3] = {
		.num_sensor = 1,
		.sensor_map = {MT6785_TS4_0},
		.tc_addr_offset = 0x300,
		.tc_speed = {
			.period_unit = 0x00C,
			.group_interval_delay = 0x005,
			.filter_interval_delay = 0x001,
			.sensor_interval_delay = 0x001,
		},
		.hw_filter = LVTS_FILTER_2_OF_4,
		.dominator_sensing_point = ALL_SENSING_POINTS,
		.hw_reboot_trip_point = 117000,
	}
};
static struct lvts_platform_data mt6785_lvts_data = {
	.num_tc = MT6785_NUM_LVTS,
	.tc = g_mt6785_tc_settings,
	.num_sensors = MT6785_NUM_TS,
	.msr_raw_mask = 0xFFFF,
	.ops = {
		.lvts_prepare_calibration_data =
			mt6785_lvts_prepare_calibration_data,
		.lvts_device_enable_and_init =
			mt6785_lvts_device_enable_and_init,
		.lvts_device_enable_auto_rck = mt6785_lvts_device_enable_auto_rck,
		.lvts_device_read_count_rc_n = mt6785_lvts_device_read_count_rc_n,
		.lvts_set_calibration_data = mt6785_lvts_set_calibration_data,
		.lvts_init_thermal_controller = mt6785_lvts_init_thermal_controller,
		.irq_handler = mt6785_lvts_all_tc_interrupt_handler,
	},
	.features = {
		.lvts_device_auto_rck = FEATURE_ENABLE,
	},
	.coefficient = {
		.a = -204650,
		.b = 204650,
	},
};
static void mt6785_lvts_prepare_calibration_data(void)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct mt6785_sensor_calibration_data *cal_data;
	int i, offset;
	char buffer[512];

	cal_data = devm_kzalloc(dev, sizeof(*cal_data), GFP_KERNEL);
	if (!cal_data)
		return;

	cal_data->golden_temp =
		lvts_get_efuse_with_mask(0x01B0, GENMASK(7,0));
	cal_data->count_r[MT6785_TS1_0] =
		lvts_get_efuse_with_mask(0x01C8, GENMASK(23,0));
	cal_data->count_rc[MT6785_TS1_0] =
		lvts_get_efuse_with_mask(0x095C, GENMASK(23,0));
	cal_data->count_r[MT6785_TS1_1] =
		lvts_get_efuse_with_mask(0x01CC, GENMASK(23,0));
	cal_data->count_rc[MT6785_TS1_1] =
		lvts_get_efuse_with_mask(0x0960, GENMASK(23,0));
	cal_data->count_r[MT6785_TS2_0] =
		lvts_get_efuse_with_mask(0x093C, GENMASK(23,0));
	cal_data->count_rc[MT6785_TS2_0] =
		lvts_get_efuse_with_mask(0x0964, GENMASK(23,0));
	cal_data->count_r[MT6785_TS2_1] =
		lvts_get_efuse_with_mask(0x0940, GENMASK(23,0));
	cal_data->count_rc[MT6785_TS2_1] =
		lvts_get_efuse_with_mask(0x0968, GENMASK(23,0));
	cal_data->count_r[MT6785_TS2_2] =
		lvts_get_efuse_with_mask(0x0944, GENMASK(23,0));
	cal_data->count_rc[MT6785_TS2_2] =
		lvts_get_efuse_with_mask(0x096C, GENMASK(23,0));
	cal_data->count_r[MT6785_TS3_0] =
		lvts_get_efuse_with_mask(0x0948, GENMASK(23,0));
	cal_data->count_rc[MT6785_TS3_0] =
		(lvts_get_efuse_with_mask(0x01C8, GENMASK(31,24)) >> 8) +
		(lvts_get_efuse_with_mask(0x01CC, GENMASK(31,24)) >> 16) +
		(lvts_get_efuse_with_mask(0x093C, GENMASK(31,24)) >> 24);
	cal_data->count_r[MT6785_TS3_1] =
		lvts_get_efuse_with_mask(0x094C,  GENMASK(23,0));
	cal_data->count_rc[MT6785_TS3_1] =
		(lvts_get_efuse_with_mask(0x0940, GENMASK(31,24)) >> 8) +
		(lvts_get_efuse_with_mask(0x0944, GENMASK(31,24)) >> 16) +
		(lvts_get_efuse_with_mask(0x0948, GENMASK(31,24)) >> 24);
	cal_data->count_r[MT6785_TS4_0] =
		lvts_get_efuse_with_mask(0x0950, GENMASK(23,0));
	cal_data->count_rc[MT6785_TS4_0] =
		(lvts_get_efuse_with_mask(0x094C, GENMASK(31,24)) >> 8) +
		(lvts_get_efuse_with_mask(0x0950, GENMASK(31,24)) >> 16) +
		(lvts_get_efuse_with_mask(0x0954, GENMASK(31,24)) >> 24);
	cal_data->count_r[MT6785_TS9_0] =
		lvts_get_efuse_with_mask(0x958, GENMASK(23,0));
	cal_data->count_rc[MT6785_TS9_0] =
		(lvts_get_efuse_with_mask(0x0964, GENMASK(31,24)) >> 8) +
		(lvts_get_efuse_with_mask(0x0968, GENMASK(31,24)) >> 16) +
		(lvts_get_efuse_with_mask(0x096C, GENMASK(31,24)) >> 24);

	cal_data->use_fake_efuse = 1;
	if (cal_data->golden_temp != 0) {
		cal_data->use_fake_efuse = 0;
	} else {
		for (i = 0; i < MT6785_NUM_TS; i++) {
			if (cal_data->count_r[i] != 0 ||
				cal_data->count_rc[i] != 0) {
				cal_data->use_fake_efuse = 0;
				break;
			}
		}
	}

	if (cal_data->use_fake_efuse) {
		/* It means all efuse data are equal to 0 */
		dev_err(dev,
			"[lvts_cal] This sample is not calibrated, fake !!\n");

		cal_data->golden_temp = MT6785_DEFAULT_EFUSE_GOLDEN_TEMP;
		for (i = 0; i < MT6785_NUM_TS; i++) {
			cal_data->count_r[i] = MT6785_DEFAULT_EFUSE_COUNT_R;
			cal_data->count_rc[i] = MT6785_DEFAULT_EFUSE_COUNT_RC;
		}
	}

	lvts_data->calibration_data = (void *)(cal_data);
	lvts_data->coefficient.golden_temp = cal_data->golden_temp;

	dev_info(dev, "[lvts_cal] golden_temp = %d\n", cal_data->golden_temp);

	offset = sprintf(buffer, "[lvts_cal] num:g_count_r:g_count_rc ");
	for (i = 0; i < MT6785_NUM_TS; i++)
		offset += sprintf(buffer + offset, "%d:%d:%d ",
				i, cal_data->count_r[i], cal_data->count_rc[i]);

	buffer[offset] = '\0';
	dev_info(dev, "%s\n", buffer);
}
static void mt6785_lvts_device_enable_and_init(void)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_features *features = &mt6785_lvts_data.features;
	int i;

	for (i = 0; i < lvts_data->num_tc; i++) {
		/* Set LVTS device counting window 20us */
		lvts_write_device(0x8103, 0x04, 0x20, i);
		lvts_write_device(0x8103, 0x05, 0x00, i);
		/* Release Counting StateMachine */
		lvts_write_device(0x8103, 0x03, 0x00, i);
		/* TSV2F_CHOP_CKSEL & TSV2F_EN */
		lvts_write_device(0x8103, 0x08, 0xC3, i);
		/* TSBG_DEM_CKSEL * TSBG_CHOP_EN */
		lvts_write_device(0x8103, 0x09, 0x8D, i);
		/* Set TS_RSV */
		lvts_write_device(0x8103, 0x0C, 0x7C, i);
		/* TSBG_RSV[3:0] = 4'ha */
		lvts_write_device(0x8103, 0x0A, 0xA8, i);
		/* TSV2F_RSV = 4’h4 (Str_EN) */
		lvts_write_device(0x8103, 0x0B, 0x04, i);

		if (features->lvts_device_auto_rck == FEATURE_DISABLE) {
			/* Device low power mode can ignore these settings and
			 * Device auto RCK mode will force device in low power
			 * mode
			 */

			/* Enable TS_EN */
			lvts_write_device(0x8103, 0x08, 0xC7, i);
			/* Toggle TSDIV_EN & TSVCO_TG */
			lvts_write_device(0x8103, 0x08, 0xCE, i);
			/* Toggle TSDIV_EN & TSVCO_TG */
			lvts_write_device(0x8103, 0x08, 0xC7, i);
		}
	}
}
static void mt6785_lvts_device_enable_auto_rck(void)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	int i;

	for (i = 0; i < lvts_data->num_tc; i++)
		/* Set LVTS AUTO-RCK operation */
		lvts_write_device(0x8103, 0x0E, 0x01, i);
}
static void mt6785_lvts_device_read_count_rc_n(void)
{

	/* Resistor-Capacitor Calibration */
	/* count_RC_N: count RC now */
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	struct mt6785_sensor_calibration_data *cal_data;
	unsigned int offset, s_index, data;
	int i, j;
	char buffer[512];

	cal_data = (struct mt6785_sensor_calibration_data *)
			lvts_data->calibration_data;

	for (i = 0; i < lvts_data->num_tc; i++) {
		for (j = 0; j < lvts_tc[i].num_sensor; j++) {
			s_index = lvts_tc[i].sensor_map[j];

			/* Select sensor-N with RCK */
			lvts_write_device(0x8103, 0x0D, j, i);
			/* Set Device Single mode */
			lvts_write_device(0x8103, 0x06, 0x78, i);
			/* Wait 8us for device settle + 2us buffer*/
			udelay(10);
			/* Kick-off RCK counting */
			lvts_write_device(0x8103, 0x03, 0x02, i);
			/* wait 1ms */
			usleep_range(1000, 2000);

			lvts_device_wait_counting_finished(i);

			/* Get RCK count data (sensor-N) */
			data = lvts_read_device(0x00, i);

			/* Get RCK value from LSB[23:0] */
			cal_data->count_rc_now[s_index] = (data & GENMASK(23,0));
		}

		/* Recover Setting for Normal Access on
		 * temperature fetch
		 */
		/* Select Sensor-N without RCK */
		lvts_write_device(0x8103, 0x0D, 0x10, i);
	}

	offset = sprintf(buffer, "[COUNT_RC_NOW] ");
	for (i = 0; i < MT6785_NUM_TS; i++)
		offset += sprintf(buffer + offset, "%d:%d ",
				i, cal_data->count_rc_now[i]);

	buffer[offset] = '\0';
	dev_info(dev, "%s\n", buffer);
}
static void mt6785_lvts_set_calibration_data(void)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	struct lvts_features *features = &lvts_data->features;
	struct mt6785_sensor_calibration_data *cal_data;
	unsigned int offset, s_index, e_data;
	int i, j;

	cal_data = (struct mt6785_sensor_calibration_data *)
		lvts_data->calibration_data;

	for (i = 0; i < lvts_data->num_tc; i++) {
		offset = lvts_tc[i].tc_addr_offset;
		for (j = 0; j < lvts_tc[i].num_sensor; j++) {
			s_index = lvts_tc[i].sensor_map[j];

			if (features->lvts_device_auto_rck == FEATURE_ENABLE)
				e_data = cal_data->count_r[s_index];
			else
				e_data = cal_data->count_rc_now[s_index] *
					cal_data->count_r[s_index];

			lvts_writel_print(e_data,
					LVTSEDATA00_0 + offset + 0x4 * j);
		}
	}
}
static void mt6785_lvts_init_thermal_controller(void)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset;
	int i;

	for (i = 0; i < lvts_data->num_tc; i++) {
		offset = lvts_tc[i].tc_addr_offset;

		/*  set sensor index of LVTS */
		lvts_writel_print(0x13121110, LVTSTSSEL_0 + offset);
		/*  set calculation scale rules */
		lvts_writel_print(0x00000300, LVTSCALSCALE_0 + offset);
		/* Set Device Single mode */
		lvts_write_device(0x8103, 0x06, 0xB8, i);

		lvts_set_polling_speed(i);
		lvts_set_hw_filter(i);
	}

}
static irqreturn_t mt6785_lvts_all_tc_interrupt_handler(int irq, void *dev_id)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	unsigned int ret = 0, i, mask = 1;

	ret = readl(THERMINTST);
	ret = ret & 0x7F;
	/* MSB LSB NAME
	 * 6   6   LVTSINT3
	 * 5   5   LVTSINT2
	 * 4   4   LVTSINT1
	 * 3   3   LVTSINT0
	 * 2   2   THERMINT2
	 * 1   1   THERMINT1
	 * 0   0   THERMINT0
	 */

	dev_info(dev, "%s : THERMINTST = 0x%x\n", __func__, ret);
	for (i = 0; i < lvts_data->num_tc; i++) {
		mask = 1 << (i+3); /* shift 3 to skip THERMINT0,1,2 */

		if ((ret & mask) == 0)
			lvts_tc_interrupt_handler(i);
	}


	return IRQ_HANDLED;
}
/*==================================================
 * LVTS common code
 *==================================================
 */
static void lvts_writel_print(unsigned int val, void *addr)
{
/* TODO: Add Ftrace here
	if (p_data->lvts_debug_log)
		dev_info(dev, "### LVTS_REG: addr 0x%p, val 0x%x\n",
								addr, val);
*/
	writel(val, addr);
}
static void lvts_device_wait_read_write_finished(int tc_id)
{
	/* Check this when LVTS device is doing a register
	 * read or write operation
	 */
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset, cnt;

	offset = lvts_tc[tc_id].tc_addr_offset;

	cnt = 0;
	while ((readl(LVTS_CONFIG_0 + offset) & BIT(24))) {
		cnt++;

		if (cnt == 100) {
			dev_err(dev,
				"Error: LVTS %d DEVICE_ACCESS_START didn't ready\n",
				tc_id);
			break;
		}
		udelay(2);
	}
}
static void lvts_device_wait_counting_finished(int tc_id)
{
	/* Check this when LVTS device is counting for
	 * a temperature or a RC now
	 */
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset, cnt;

	offset = lvts_tc[tc_id].tc_addr_offset;

	cnt = 0;
	while ((readl(LVTS_CONFIG_0 + offset) & BIT(25))) {
		cnt++;

		if (cnt == 100) {
			dev_err(dev,
				"Error: LVTS %d DEVICE_SENSING_STATUS didn't ready\n",
				tc_id);
			break;
		}
		udelay(2);
	}
}
static void lvts_write_device(unsigned int left_16_bits, unsigned int reg_idx,
unsigned int data, int tc_id)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int config, offset;

	reg_idx &= 0xFF;
	data &= 0xFF;

	config = left_16_bits << 16 | (reg_idx << 8) | data;

	offset = lvts_tc[tc_id].tc_addr_offset;

	lvts_writel_print(config, LVTS_CONFIG_0 + offset);

	udelay(5);
}
static unsigned int lvts_read_device(unsigned int reg_idx, int tc_id)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset, data;

	lvts_write_device(0x8102, reg_idx, 0x00, tc_id);
	lvts_device_wait_read_write_finished(tc_id);

	offset = lvts_tc[tc_id].tc_addr_offset;
	data = (readl(LVTSRDATA0_0 + offset));

	return data;
}
static int lvts_thermal_clock_on(void)
{
	struct device *dev = g_tz_data->dev;
	int ret;

	ret = clk_prepare_enable(g_tz_data->clk_therm);
	if (ret)
		dev_err(dev, "Can't enable thermal controller clock: %d\n", ret);

	return ret;
}
static void lvts_thermal_clock_off(void)
{
	clk_disable_unprepare(g_tz_data->clk_therm);
}
static unsigned int lvts_get_efuse_by_offset(unsigned int addr_offset)
{
	struct device *dev = g_tz_data->dev;
	int i;

	for (i = 0; i < g_tz_data->num_efuse; i++)
		if (g_tz_data->efuse_offset[i] == addr_offset)
			return g_tz_data->efuse_value[i];

	dev_notice(dev, "Cannot find efuse value of addr_offset 0x%x\n",
		addr_offset);

	return 0;
}
static unsigned int lvts_get_efuse_with_mask(unsigned int addr_offset,
	unsigned int mask)
{
	return lvts_get_efuse_by_offset(addr_offset) & mask;

}
static void lvts_device_identification(void)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset, data;
	int i;

	for (i = 0; i < lvts_data->num_tc; i++) {
		offset = lvts_tc[i].tc_addr_offset;

		/*  Enable LVTS_CTRL Clock */
		lvts_writel_print(0x00000001, LVTSCLKEN_0 + offset);

		/*  Reset All Devices */
		lvts_write_device(0x8103, 0xFF, 0xFF, i);
		/* udelay(100); */

		/*  Read back Dev_ID with Update */
		lvts_write_device(0x8502, 0xFF, 0x55, i);

		/*  Check LVTS device ID */
		data = (readl(LVTS_ID_0 + offset) & GENMASK(7,0));
		if (data != (0x81 + i))
			dev_err(dev, "LVTS_TC_%d, Device ID should be 0x%x, but 0x%x\n",
				i, (0x81 + i), data);
	}
}
static int lvts_wait_sensing_point_idle(int tc_id)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset, cnt = 0, temp, mask, error_code;

	offset = lvts_tc[tc_id].tc_addr_offset;
	mask = BIT(10) | BIT(7) | BIT(0);

	while (1) {
		temp = readl(LVTSMSRCTL1_0 + offset);
		if ((temp & mask) == 0)
			break;

		cnt++;

		if (cnt == 100) {
			/*
			 * Error code
			 * 000: IDLE
			 * 001: Write transaction
			 * 010: Waiting for read after Write
			 * 011: Disable Continue fetching on Device
			 * 100: Read transaction
			 * 101: Set Device special Register for Voltage threshold
			 * 111: Set TSMCU number for Fetch
			 */
			error_code = ((temp & BIT(10)) >> 10) * 4 +
				((temp & BIT(7)) >> 7) * 2 +
				(temp & BIT(0)) * 1;
			dev_err(dev,
				"Error LVTS %d sensing points aren't idle, error_code %d\n",
				tc_id, error_code);
			return error_code;
		}
		udelay(2);
	}

	return 0;
}
static void lvts_wait_all_tc_sensing_point_idle(void)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	unsigned int error_code, offset, lvts_error_map;
	int i, cnt;
	char buffer[100];

	for (cnt = 0; cnt < 2; cnt++) {
		lvts_error_map = 0;
		offset = sprintf(buffer, "Error: Sensing point of LVTS ");

		for (i = 0; i < lvts_data->num_tc; i++) {
			error_code = lvts_wait_sensing_point_idle(i);
			if (error_code != 0) {
				lvts_error_map |= 1 << i;
				offset += sprintf(buffer + offset, "%d, ",i);
			}
		}

		if (lvts_error_map == 0)
			break;

		offset += sprintf(buffer + offset, "are not idle\n");
		dev_info(dev, "%s", buffer);
	}
}
static void lvts_disable_all_sensing_points(void)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset;
	int i;

	for (i = 0; i < lvts_data->num_tc; i++) {
		offset = lvts_tc[i].tc_addr_offset;
		lvts_writel_print(0x00000000, offset + LVTSMONCTL0_0);
	}
}

static void lvts_enable_all_sensing_points(void)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset;
	int i;

	for (i = 0; i < lvts_data->num_tc; i++) {
		offset = lvts_tc[i].tc_addr_offset;

		switch (lvts_tc[i].num_sensor) {
		case 1:
			/* enable sensing point 0 */
			lvts_writel_print(0x00000201, offset + LVTSMONCTL0_0);
			break;
		case 2:
			/* enable sensing point 0,1 */
			lvts_writel_print(0x00000203, offset + LVTSMONCTL0_0);
			break;
		case 3:
			/* enable sensing point 0,1,2 */
			lvts_writel_print(0x00000207, offset + LVTSMONCTL0_0);
			break;
		case 4:
			/* enable sensing point 0,1,2,3*/
			lvts_writel_print(0x0000020F, offset + LVTSMONCTL0_0);
			break;
		default:
			dev_err(dev,
				"%s, LVTS%d, illegal number of sensors: %d\n",
				__func__, i, lvts_tc[i].num_sensor);
			break;
		}
	}
}
static void lvts_set_hw_filter(int tc_id)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset, option;

	offset = lvts_tc[tc_id].tc_addr_offset;
	option = lvts_tc[tc_id].hw_filter;
        /* hw filter
	 * 000: Get one sample
         * 001: Get 2 samples and average them
         * 010: Get 4 samples, drop max and min, then average the rest of 2 samples
         * 011: Get 6 samples, drop max and min, then average the rest of 4 samples
         * 100: Get 10 samples, drop max and min, then average the rest of 8 samples
         * 101: Get 18 samples, drop max and min, then average the rest of 16 samples
         */
        option = (((option & 0x7) << 9) | ((option & 0x7) << 6) |
                ((option & 0x7) << 3) | (option & 0x7));

        lvts_writel_print(option, LVTSMSRCTL0_0 + offset);
	dev_info(dev, "%s %d, LVTSMSRCTL0_0= 0x%x\n",
		__func__, tc_id, readl(LVTSMSRCTL0_0 + offset));
}
static void lvts_set_polling_speed(int tc_id)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset, lvtsMonCtl1, lvtsMonCtl2;

	offset = lvts_tc[tc_id].tc_addr_offset;

	lvtsMonCtl1 = (((lvts_tc[tc_id].tc_speed.group_interval_delay
			<< 20) & GENMASK(29,20)) |
			(lvts_tc[tc_id].tc_speed.period_unit &
			GENMASK(9,0)));
	lvtsMonCtl2 = (((lvts_tc[tc_id].tc_speed.filter_interval_delay
			<< 16) & GENMASK(25,16)) |
			(lvts_tc[tc_id].tc_speed.sensor_interval_delay
			& GENMASK(9,0)));
	/*
	 * Clock source of LVTS thermal controller is 26MHz.
	 * Period unit is a base for all interval delays
	 * All interval delays must multiply it to convert a setting to time.
	 * Filter interval delay is a delay between two samples of the same sensor
	 * Sensor interval delay is a delay between two samples of differnet sensors
	 * Group interval delay is a delay between different rounds.
	 * For example:
	 *     If Period unit = C, filter delay = 1, sensor delay = 2, group delay = 1,
         *     and two sensors, TS1 and TS2, are in a LVTS thermal controller
	 *     and then
	 *     Period unit = C * 1/26M * 256 = 12 * 38.46ns * 256 = 118.149us
	 *     Filter interval delay = 1 * Period unit = 118.149us
	 *     Sensor interval delay = 2 * Period unit = 236.298us
	 *     Group interval delay = 1 * Period unit = 118.149us
	 *
	 *     TS1    TS1 ... TS1    TS2    TS2 ... TS2    TS1...
         *        <--> Filter interval delay
         *                       <--> Sensor interval delay
         *                                             <--> Group interval delay
	 */
	lvts_writel_print(lvtsMonCtl1, LVTSMONCTL1_0 + offset);
	lvts_writel_print(lvtsMonCtl2, LVTSMONCTL2_0 + offset);

	udelay(1);
	dev_info(dev, "%s %d, LVTSMONCTL1_0= 0x%x,LVTSMONCTL2_0= 0x%x\n",
		__func__, tc_id,
		readl(LVTSMONCTL1_0 + offset),
		readl(LVTSMONCTL2_0 + offset));
}
static void lvts_tc_interrupt_handler(int tc_id)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset, ret = 0;

	offset = lvts_tc[tc_id].tc_addr_offset;

	ret = readl(LVTSMONINTSTS_0 + offset);
	/* Write back to clear interrupt status */
	lvts_writel_print(ret, LVTSMONINTSTS_0 + offset);

	dev_info(dev, "[Thermal IRQ] LVTS thermal controller %d, LVTSMONINTSTS=0x%08x\n",
		tc_id, ret);

	if (ret & THERMAL_COLD_INTERRUPT_0)
		dev_info(dev, "[Thermal IRQ]: Cold interrupt triggered, sensor point 0\n");

	if (ret & THERMAL_HOT_INTERRUPT_0)
		dev_info(dev, "[Thermal IRQ]: Hot interrupt triggered, sensor point 0\n");

	if (ret & THERMAL_LOW_OFFSET_INTERRUPT_0)
		dev_info(dev, "[Thermal IRQ]: Low offset interrupt triggered, sensor point 0\n");

	if (ret & THERMAL_HIGH_OFFSET_INTERRUPT_0)
		dev_info(dev, "[Thermal IRQ]: High offset interrupt triggered, sensor point 0\n");

	if (ret & THERMAL_HOT2NORMAL_INTERRUPT_0)
		dev_info(dev, "[Thermal IRQ]: Hot to normal interrupt triggered, sensor point 0\n");

	if (ret & THERMAL_COLD_INTERRUPT_1)
		dev_info(dev, "[Thermal IRQ]: Cold interrupt triggered, sensor point 1\n");

	if (ret & THERMAL_HOT_INTERRUPT_1)
		dev_info(dev, "[Thermal IRQ]: Hot interrupt triggered, sensor point 1\n");

	if (ret & THERMAL_LOW_OFFSET_INTERRUPT_1)
		dev_info(dev, "[Thermal IRQ]: Low offset interrupt triggered, sensor point 1\n");

	if (ret & THERMAL_HIGH_OFFSET_INTERRUPT_1)
		dev_info(dev, "[Thermal IRQ]: High offset interrupt triggered, sensor point 1\n");

	if (ret & THERMAL_HOT2NORMAL_INTERRUPT_1)
		dev_info(dev, "[Thermal IRQ]: Hot to normal interrupt triggered, sensor point 1\n");

	if (ret & THERMAL_COLD_INTERRUPT_2)
		dev_info(dev, "[Thermal IRQ]: Cold interrupt triggered, sensor point 2\n");

	if (ret & THERMAL_HOT_INTERRUPT_2)
		dev_info(dev, "[Thermal IRQ]: Hot interrupt triggered, sensor point 2\n");

	if (ret & THERMAL_LOW_OFFSET_INTERRUPT_2)
		dev_info(dev, "[Thermal IRQ]: Low offset interrupt triggered, sensor point 2\n");

	if (ret & THERMAL_HIGH_OFFSET_INTERRUPT_2)
		dev_info(dev, "[Thermal IRQ]: High offset interrupt triggered, sensor point 2\n");

	if (ret & THERMAL_HOT2NORMAL_INTERRUPT_2)
		dev_info(dev, "[Thermal IRQ]: Hot to normal interrupt triggered, sensor point 2\n");

	if (ret & THERMAL_DEVICE_TIMEOUT_INTERRUPT)
		dev_info(dev, "[Thermal IRQ]: Device access timeout triggered\n");

	if (ret & THERMAL_IMMEDIATE_INTERRUPT_0)
		dev_info(dev, "[Thermal IRQ]: Immediate sense interrupt triggered, sensor point 0\n");

	if (ret & THERMAL_IMMEDIATE_INTERRUPT_1)
		dev_info(dev, "[Thermal IRQ]: Immediate sense interrupt triggered, sensor point 1\n");

	if (ret & THERMAL_IMMEDIATE_INTERRUPT_2)
		dev_info(dev, "[Thermal IRQ]: Immediate sense interrupt triggered, sensor point 2\n");

	if (ret & THERMAL_FILTER_INTERRUPT_0)
		dev_info(dev, "[Thermal IRQ]: Filter sense interrupt triggered, sensor point 0\n");

	if (ret & THERMAL_FILTER_INTERRUPT_1)
		dev_info(dev, "[Thermal IRQ]: Filter sense interrupt triggered, sensor point 1\n");

	if (ret & THERMAL_FILTER_INTERRUPT_2)
		dev_info(dev, "[Thermal IRQ]: Filter sense interrupt triggered, sensor point 2\n");

	if (ret & THERMAL_COLD_INTERRUPT_3)
		dev_info(dev, "[Thermal IRQ]: Cold interrupt triggered, sensor point 3\n");

	if (ret & THERMAL_HOT_INTERRUPT_3)
		dev_info(dev, "[Thermal IRQ]: Hot interrupt triggered, sensor point 3\n");

	if (ret & THERMAL_LOW_OFFSET_INTERRUPT_3)
		dev_info(dev, "[Thermal IRQ]: Low offset interrupt triggered, sensor point 3\n");

	if (ret & THERMAL_HIGH_OFFSET_INTERRUPT_3)
		dev_info(dev, "[Thermal IRQ]: High offset triggered, sensor point 3\n");

	if (ret & THERMAL_HOT2NORMAL_INTERRUPT_3)
		dev_info(dev, "[Thermal IRQ]: Hot to normal interrupt triggered, sensor point 3\n");

	if (ret & THERMAL_IMMEDIATE_INTERRUPT_3)
		dev_info(dev, "[Thermal IRQ]: Immediate sense interrupt triggered, sensor point 3\n");

	if (ret & THERMAL_FILTER_INTERRUPT_3)
		dev_info(dev, "[Thermal IRQ]: Filter sense interrupt triggered, sensor point 3\n");

	if (ret & THERMAL_PROTECTION_STAGE_1)
		dev_info(dev, "[Thermal IRQ]: Thermal protection stage 1 interrupt triggered\n");

	if (ret & THERMAL_PROTECTION_STAGE_2)
		dev_info(dev, "[Thermal IRQ]: Thermal protection stage 2 interrupt triggered\n");

	if (ret & THERMAL_PROTECTION_STAGE_3)
		dev_err(dev, "[Thermal IRQ]: Thermal protection stage 3 interrupt triggered, Thermal HW reboot\n");
}
static int lvts_raw_to_temp(unsigned int msr_raw, unsigned int ts_name)
{
	/* This function returns degree mC
	 * temp[i] = a * MSR_RAW/16384 + GOLDEN_TEMP/2 + b
	 * a = -204.65
	 * b =  204.65
	 */
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct formula_coefficient *co = &lvts_data->coefficient;
	int temp;

	temp = (co->a * ((unsigned long long int)msr_raw)) >> 14;
	temp = temp + co->golden_temp * 500 + co->b;

	return temp;
}
static unsigned int lvts_temp_to_raw(int temp, unsigned int ts_name)
{
	/* MSR_RAW = ((temp[i] - GOLDEN_TEMP/2 - b) * 16384) / a
	 * a = -204.65
	 * b =  204.65
	 */
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct formula_coefficient *co = &lvts_data->coefficient;
	unsigned int msr_raw = 0;

	msr_raw = ((long long int)((co->golden_temp * 500 + co->b - temp)) << 14)
		/ (-1 * co->a);

	return msr_raw;
}
static int lvts_check_and_get_dominator_index(int tc_id)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	int d_index;

	if (lvts_tc[tc_id].dominator_sensing_point == -1){
		d_index = -1;
	} else if (lvts_tc[tc_id].dominator_sensing_point <
		lvts_tc[tc_id].num_sensor){
		d_index = lvts_tc[tc_id].dominator_sensing_point;
	} else {
		dev_err(dev,
			"Error: LVTS%d, dominator_sensing_point= %d should smaller than num_sensor= %d\n",
			tc_id, lvts_tc[tc_id].dominator_sensing_point,
			lvts_tc[tc_id].num_sensor);

		dev_err(dev, "Use the sensing point 0 as the dominated sensor\n");
		d_index = 0;
	}

	return d_index;
}
static void lvts_disable_hw_reboot_interrupt(int tc_id)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset, temp;

	offset = lvts_tc[tc_id].tc_addr_offset;

	/* LVTS thermal controller has two interrupts for thermal HW reboot
	 * One is for AP SW and the other is for RGU
	 * The interrupt of AP SW can turn off by a bit of a register, but
	 * the other for RGU cannot.
	 * To prevent rebooting device accidentally, we are going to add
	 * a huge offset to LVTS and make LVTS always report extremely low
	 * temperature.
	 */

	/* After adding the huge offset 0x3FFF, LVTS alawys adds the
	 * offset to MSR_RAW.
         * When MSR_RAW is larger, SW will convert lower temperature/
	 */
	temp = readl(LVTSPROTCTL_0 + offset);
	lvts_writel_print(temp | 0x3FFF, offset + LVTSPROTCTL_0);

	/* Disable the interrupt of AP SW */
	temp = readl(LVTSMONINT_0 + offset);
	lvts_writel_print(temp & ~(0x80000000), LVTSMONINT_0 + offset);
}
static void lvts_enable_hw_reboot_interrupt(int tc_id)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset, temp;

	offset = lvts_tc[tc_id].tc_addr_offset;

	/* Enable the interrupt of AP SW */
	temp = readl(LVTSMONINT_0 + offset);
	lvts_writel_print(temp | 0x80000000, LVTSMONINT_0 + offset);
	/* Clear the offset */
	temp = readl(LVTSPROTCTL_0 + offset);
	lvts_writel_print(temp & ~0xFFFF, offset + LVTSPROTCTL_0);
}
static void lvts_set_tc_hw_reboot_threshold(int trip_point, int tc_id)
{
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset, msr_raw, temp, config, ts_name;
	int d_index;

	offset = lvts_tc[tc_id].tc_addr_offset;
	d_index = lvts_check_and_get_dominator_index(tc_id);

	dev_info(dev, "%s: LVTS%d, the dominator sensing point= %d\n",
		__func__, tc_id, d_index);

	lvts_disable_hw_reboot_interrupt(tc_id);

	temp = readl(LVTSPROTCTL_0 + offset);
	if (d_index == -1) {
		ts_name = 0;
		/* Maximum of 4 sensing points */
		config = (0x1 << 16);
		lvts_writel_print(config | temp, LVTSPROTCTL_0 + offset);
	} else {
		ts_name = lvts_tc[tc_id].sensor_map[d_index];
		/* Select protection sensor */
		config = ((d_index << 2) + 0x2) << 16;
		lvts_writel_print(config | temp, LVTSPROTCTL_0 + offset);
	}

	msr_raw = lvts_temp_to_raw(trip_point, ts_name);
	lvts_writel_print(msr_raw, LVTSPROTTC_0 + offset);

	lvts_enable_hw_reboot_interrupt(tc_id);
}
static void lvts_set_all_tc_hw_reboot(void)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset;
	int i, trip_point;

	for (i = 0; i < lvts_data->num_tc; i++) {
		offset = lvts_tc[i].tc_addr_offset;
		trip_point = lvts_tc[i].hw_reboot_trip_point;

		if (lvts_tc[i].num_sensor == 0)
			continue;

		if (trip_point == DISABLE_THERMAL_HW_REBOOT)
			continue;

		lvts_set_tc_hw_reboot_threshold(trip_point, i);
	}
}
static int lvts_read_tc_msr_raw(unsigned int *msr_reg)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	int valid_bit, msr_raw, temp;

	if (msr_reg == 0)
		return 0;

	temp = readl((msr_reg));
	valid_bit = (temp & 0x10000) >> 16; //bit 16 : valid bit
	msr_raw = temp & lvts_data->msr_raw_mask;

	return msr_raw;
}
static int lvts_read_all_tc_temperature(void)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset, s_index, msr_raw, current_temp;
	int i, j, are_all_raw_zero = 1, max_temp;

	for (i = 0; i < lvts_data->num_tc; i++) {
		offset = lvts_tc[i].tc_addr_offset;
		for (j = 0; j < lvts_tc[i].num_sensor; j++) {
			s_index = lvts_tc[i].sensor_map[j];

			msr_raw = lvts_read_tc_msr_raw(
				LVTSMSR0_0 + offset + 0x4 * j);
			current_temp = lvts_raw_to_temp(msr_raw, s_index);

			if (msr_raw != 0)
				are_all_raw_zero = 0;

			if (i == 0 && j == 0)
				max_temp = current_temp;
			else if (current_temp > max_temp)
				max_temp = current_temp;

			lvts_tc[i].msr_raw[j] = msr_raw;
			lvts_tc[i].current_temp[j] = current_temp;
		}
	}

	if (are_all_raw_zero == 1)
		max_temp = THERMAL_TEMP_INVALID;

	return max_temp;
}
static void lvts_device_close(void)
{
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_tc_settings *lvts_tc = lvts_data->tc;
	unsigned int offset;
	int i;

	for (i = 0; i < lvts_data->num_tc; i++) {
		offset = lvts_tc[i].tc_addr_offset;
		/*  Reset All Devices */
		lvts_write_device(0x81030000, 0xFF, 0xFF, i);

		/*  Disable LVTS_CTRL Clock */
		lvts_writel_print(0x00000000, LVTSCLKEN_0 + offset);
	}
}
static int lvts_init(void)
{
	int ret;
	struct device *dev = g_tz_data->dev;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_platform_ops *ops = &lvts_data->ops;
	struct lvts_features *features = &lvts_data->features;

	ret = lvts_thermal_clock_on();
	if (ret)
		return ret;

/* TODO: Use reset framework
	ret = device_reset(dev);
	if (ret)
		return ret;
*/

	lvts_device_identification();
	if (ops->lvts_device_enable_and_init)
		ops->lvts_device_enable_and_init();

	if (features->lvts_device_auto_rck == FEATURE_ENABLE) {
		if (ops->lvts_device_enable_auto_rck)
			ops->lvts_device_enable_auto_rck();
	} else {
		if (ops->lvts_device_read_count_rc_n)
			ops->lvts_device_read_count_rc_n();
	}

	if (ops->lvts_set_calibration_data)
		ops->lvts_set_calibration_data();

	lvts_disable_all_sensing_points();
	lvts_wait_all_tc_sensing_point_idle();
	if(ops->lvts_init_thermal_controller)
		ops->lvts_init_thermal_controller();
	lvts_enable_all_sensing_points();

	if(ops->irq_handler) {
		ret = request_irq(g_tz_data->irq_num, ops->irq_handler,
				IRQF_TRIGGER_LOW, "mtk_lvts", NULL);
		if (ret) {
			dev_err(dev, "LVTS IRQ register fail\n");
			return ret;
		}
	}

	lvts_set_all_tc_hw_reboot();

	return 0;
}
static int lvts_close(void)
{
	lvts_disable_all_sensing_points();
	lvts_wait_all_tc_sensing_point_idle();
	lvts_device_close();
	lvts_thermal_clock_off();

	return 0;
}
static int lvts_get_max_temp(void)
{
	int max_temp;

	max_temp = lvts_read_all_tc_temperature();

	return max_temp;
}
static int lvts_suspend(void)
{
	lvts_disable_all_sensing_points();
	lvts_wait_all_tc_sensing_point_idle();
	lvts_device_close();
	lvts_thermal_clock_off();

	return 0;
}
static int lvts_resume(void)
{
	int ret;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_platform_ops *ops = &lvts_data->ops;
	struct lvts_features *features = &lvts_data->features;

	ret = lvts_thermal_clock_on();
	if (ret)
		return ret;

/* TODO: Use reset framework
	ret = device_reset(dev);
	if (ret)
		return ret;
*/

	lvts_device_identification();
	if (ops->lvts_device_enable_and_init)
		ops->lvts_device_enable_and_init();

	if (features->lvts_device_auto_rck == FEATURE_ENABLE) {
		if (ops->lvts_device_enable_auto_rck)
			ops->lvts_device_enable_auto_rck();
	} else {
		if (ops->lvts_device_read_count_rc_n)
			ops->lvts_device_read_count_rc_n();
	}

	if (ops->lvts_set_calibration_data)
		ops->lvts_set_calibration_data();

	lvts_disable_all_sensing_points();
	lvts_wait_all_tc_sensing_point_idle();
	if(ops->lvts_init_thermal_controller)
		ops->lvts_init_thermal_controller();
	lvts_enable_all_sensing_points();

	lvts_set_all_tc_hw_reboot();

	return 0;
}
/*==================================================
 * Thermal zone SoC platform code
 *==================================================
 */
static const struct of_device_id tz_soc_of_match[] = {
	{
		.compatible = "mediatek,mt6779-lvts",
		.data = (void *)&mt6779_lvts_data,
	},
	{
		.compatible = "mediatek,mt6785-lvts",
		.data = (void *)&mt6785_lvts_data,
	},
	{
	},
};
MODULE_DEVICE_TABLE(of, tz_soc_of_match);
/*==================================================
 * Thermal zone SoC common code
 *==================================================
 */
static int tz_soc_dt_get_calibration_data(void)
{
	struct device *dev = g_tz_data->dev;
	struct device_node *node = dev->of_node;
	struct lvts_platform_data *lvts_data = g_tz_data->lvts_data;
	struct lvts_platform_ops *ops = &lvts_data->ops;
	struct nvmem_device *nvmem_dev;
	unsigned int *efuse_offset, *efuse_value, num_efuse;
	int ret = 0, i;

	dev_err(dev, "====== %s ======\n", __func__);

	num_efuse = of_property_count_elems_of_size(node,
			"lvts_efuse_offset", sizeof(unsigned int));

	if (num_efuse < 0) {
		dev_err(dev, "Error: lvts_efuse_offset is not provided\n");
		return -ENOEXEC;
	}
	if (num_efuse == 0) {
		dev_err(dev, "Error: Must have at least one efuse offset\n");
		return -ENOEXEC;
	}

	efuse_value = kcalloc(num_efuse, sizeof(unsigned int), GFP_KERNEL);
	if (!efuse_value)
		return -ENOMEM;

	efuse_offset = kcalloc(num_efuse, sizeof(unsigned int), GFP_KERNEL);
	if (!efuse_offset) {
		ret = -ENOMEM;
		goto free_efuse_value;
	}

	ret = of_property_read_u32_array(node, "lvts_efuse_offset",
				efuse_offset, num_efuse);
	if (ret) {
		dev_err(dev, "Error: Cannot get lvts_efuse_offset! ret=%d, num_cal_data=%u\n",
				ret, num_efuse);
		ret = -ENOEXEC;
		goto free_efuse_offset;
	}


	nvmem_dev = nvmem_device_get(dev, "mtk_efuse");
	if (IS_ERR(nvmem_dev)) {
		dev_err(dev, "Error: Failed to get mtk_efuse device\n");
		ret = PTR_ERR(nvmem_dev);
		goto free_efuse_offset;
	}

	for (i = 0; i < num_efuse; i++) {
		ret = nvmem_device_read(nvmem_dev,
			efuse_offset[i], sizeof(unsigned int), &efuse_value[i]);
		if (ret != sizeof(unsigned int)) {
			dev_err(dev, "Error: Read efuse 0x%x failed, ret=%d\n",
				efuse_offset[i], ret);
			ret = -EPROBE_DEFER;
			goto put_nvmen_device;
		}
	}

	ret = 0;
	g_tz_data->num_efuse = num_efuse;
	g_tz_data->efuse_value = efuse_value;
	g_tz_data->efuse_offset = efuse_offset;

	if (ops->lvts_prepare_calibration_data)
		ops->lvts_prepare_calibration_data();

put_nvmen_device:
	nvmem_device_put(nvmem_dev);
free_efuse_offset:
	kfree(efuse_offset);
free_efuse_value:
	kfree(efuse_value);

	return ret;
}
static int tz_soc_dt_get_info(struct platform_device *pdev,
	struct tz_soc_lvts *tz_data)
{
	int ret;
	struct device *dev = g_tz_data->dev;
	struct device_node *node = dev->of_node;
	struct resource *res;

	dev_err(dev, "====== %s ======\n", __func__);

	g_tz_data->clk_therm = devm_clk_get(dev, "therm");
	if (IS_ERR(g_tz_data->clk_therm))
		return PTR_ERR(g_tz_data->clk_therm);

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	g_tz_data->controller_base = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(g_tz_data->controller_base))
		return PTR_ERR(g_tz_data->controller_base);

	g_tz_data->irq_num = irq_of_parse_and_map(node, 0);

	if (!g_tz_data->irq_num) {
		dev_err(dev, "Error: Cannot get irq number\n");
		return -ENOEXEC;
	}

	ret = tz_soc_dt_get_calibration_data();
	if (ret)
		return ret;

	return 0;
}
static int tz_soc_read_temp(void *data, int *temperature)
{

	*temperature = lvts_get_max_temp();

	return 0;
}

static const struct thermal_zone_of_device_ops tz_soc_thermal_ops = {
	.get_temp = tz_soc_read_temp,
};

static int tz_soc_probe(struct platform_device *pdev)
{
	int ret;
	struct device *dev = &pdev->dev;
	struct tz_soc_lvts *tz_data;
	struct thermal_zone_device *tzdev;

	dev_err(dev, "====== %s ======\n", __func__);

	tz_data = devm_kzalloc(dev, sizeof(*tz_data), GFP_KERNEL);
	if (!tz_data)
		return -ENOMEM;

	g_tz_data = tz_data;

	tz_data->dev = &pdev->dev;

	tz_data->lvts_data = (struct lvts_platform_data *)
		of_device_get_match_data(dev);

	ret = tz_soc_dt_get_info(pdev, tz_data);
	if (ret)
		return ret;

	platform_set_drvdata(pdev, tz_data);

	ret = lvts_init();
	if (ret)
		return ret;

	/* TODO: Register all thermal sensors as thermal zones for PTP */
	tzdev = devm_thermal_zone_of_sensor_register(&pdev->dev, 0, tz_data,
						     &tz_soc_thermal_ops);
	if (IS_ERR(tzdev)) {
		ret = PTR_ERR(tzdev);
		dev_err(dev,
			"Error: Unable to register mtk_tz_soc thermal zone, ret = %d\n",
			ret);
		lvts_close();
		return ret;
	}

	return 0;
}

static int tz_soc_remove(struct platform_device *pdev)
{
	lvts_close();

	return 0;
}
static int tz_soc_suspend(struct platform_device *pdev, pm_message_t state)
{
	/* TODO: Guarantee suspend sequence with PTP
	 * PTP -> LVTS
	 */

	lvts_suspend();

	return 0;
}
static int tz_soc_resume(struct platform_device *pdev)
{
	/* TODO: Guarantee resume sequence with PTP
	 * LVTS -> PTP
	 */

	lvts_resume();

	return 0;
}
static struct platform_driver tz_soc = {
	.probe = tz_soc_probe,
	.remove = tz_soc_remove,
	.suspend = tz_soc_suspend,
	.resume = tz_soc_resume,
	.driver = {
		.name = "mtk_tz_soc",
		.of_match_table = tz_soc_of_match,
	},
};

module_platform_driver(tz_soc);
MODULE_AUTHOR("Yu-Chia Chang <ethan.chang@mediatek.com>");
MODULE_DESCRIPTION("Mediatek thermal zone soc driver");
MODULE_LICENSE("GPL v2");
