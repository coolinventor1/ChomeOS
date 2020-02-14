#ifndef __MTK_TZ_SOC_LVTS_H__
#define __MTK_TZ_SOC_LVTS_H__
/*==================================================
 * Macro functions
 *==================================================
 */
#define MAX_LVTS_SENSING_POINT (4)
#define DISABLE_THERMAL_HW_REBOOT (-274000)
/* LVTS HW filter settings
 * 000: Get one sample
 * 001: Get 2 samples and average them
 * 010: Get 4 samples, drop max and min, then average the rest of 2 samples
 * 011: Get 6 samples, drop max and min, then average the rest of 4 samples
 * 100: Get 10 samples, drop max and min, then average the rest of 8 samples
 * 101: Get 18 samples, drop max and min, then average the rest of 16 samples
 */
#define LVTS_FILTER_1 (0)
#define LVTS_FILTER_2 (1)
#define LVTS_FILTER_2_OF_4 (2)
#define LVTS_FILTER_4_OF_6 (3)
#define LVTS_FILTER_8_OF_10 (4)
#define LVTS_FILTER_16_OF_18 (5)
/* Dominator_sensing point is used to select a sensing point
 * and reference its temperature to trigger Thermal HW Reboot
 * When it is -1, it will select all sensing points
 */
#define ALL_SENSING_POINTS (-1)
#define SENSING_POINT0 (0)
#define SENSING_POINT1 (1)
#define SENSING_POINT2 (2)
#define SENSING_POINT3 (3)

#define FEATURE_ENABLE (1)
#define FEATURE_DISABLE (0)
#define FEATURE_NOT_SUPPORT (-1)
/*==================================================
 * Data structure
 *==================================================
 */
struct lvts_speed_settings {
	unsigned int period_unit;
	unsigned int group_interval_delay;
	unsigned int filter_interval_delay;
	unsigned int sensor_interval_delay;
};
struct lvts_tc_settings {
	unsigned int num_sensor;
	unsigned int sensor_map[MAX_LVTS_SENSING_POINT]; /* In sensor ID */
	unsigned int current_temp[MAX_LVTS_SENSING_POINT]; /* Current temperature */
	unsigned int msr_raw[MAX_LVTS_SENSING_POINT]; /* MSR raw data from LVTS */
	unsigned int tc_addr_offset;
	struct lvts_speed_settings tc_speed;
	/* HW filter setting
	 * 000: Get one sample
	 * 001: Get 2 samples and average them
	 * 010: Get 4 samples, drop max and min, then average the rest of 2 samples
	 * 011: Get 6 samples, drop max and min, then average the rest of 4 samples
	 * 100: Get 10 samples, drop max and min, then average the rest of 8 samples
	 * 101: Get 18 samples, drop max and min, then average the rest of 16 samples
	 */
	unsigned int hw_filter;
	/* Dominator_sensing point is used to select a sensing point
	 * and reference its temperature to trigger Thermal HW Reboot
	 * When it is -1, it will select all sensing points
	 */
	int dominator_sensing_point;
	int hw_reboot_trip_point; /* -274000: Disable HW reboot */
};
struct formula_coefficient {
	int a;
	int b;
	unsigned int golden_temp;
};
struct lvts_platform_ops {
	void (*lvts_prepare_calibration_data)(void);
	void (*lvts_device_enable_and_init)(void);
	void (*lvts_device_enable_auto_rck)(void);
	void (*lvts_device_read_count_rc_n)(void);
	void (*lvts_set_calibration_data)(void);
	void (*lvts_init_thermal_controller)(void);
	irqreturn_t (*irq_handler)(int irq, void *dev_id);
};
struct lvts_features {
	int lvts_device_auto_rck;
};
struct lvts_platform_data {
	int num_tc; /* Number of LVTS thermal controllers */
	struct lvts_tc_settings *tc;
	int num_sensors; /* Number of sensors in this platform */
	unsigned int msr_raw_mask;
	struct lvts_platform_ops ops;
	struct lvts_features features;
	struct formula_coefficient coefficient;
	void *calibration_data;
};
struct tz_soc_lvts {
	struct device *dev;
	struct clk *clk_therm;
	void __iomem *controller_base;
	unsigned int irq_num;
	struct lvts_platform_data *lvts_data;

	unsigned int num_efuse;
	/* Free them after calibration data stored
	 * in platform calibration data structure */
	unsigned int *efuse_value;
	unsigned int *efuse_offset;
};
/*==================================================
 * LVTS controller registers
 *==================================================
 */
#define LVTSMONCTL0_0	(g_tz_data->controller_base + 0x000)
#define LVTSMONCTL1_0	(g_tz_data->controller_base + 0x004)
#define LVTSMONCTL2_0	(g_tz_data->controller_base + 0x008)
#define LVTSMONINT_0	(g_tz_data->controller_base + 0x00C)
#define LVTSMONINTSTS_0	(g_tz_data->controller_base + 0x010)
#define LVTSMONIDET0_0	(g_tz_data->controller_base + 0x014)
#define LVTSMONIDET1_0	(g_tz_data->controller_base + 0x018)
#define LVTSMONIDET2_0	(g_tz_data->controller_base + 0x01C)
#define LVTSMONIDET3_0	(g_tz_data->controller_base + 0x020)
#define LVTSH2NTHRE_0	(g_tz_data->controller_base + 0x024)
#define LVTSHTHRE_0	(g_tz_data->controller_base + 0x028)
#define LVTSCTHRE_0	(g_tz_data->controller_base + 0x02C)
#define LVTSOFFSETH_0	(g_tz_data->controller_base + 0x030)
#define LVTSOFFSETL_0	(g_tz_data->controller_base + 0x034)
#define LVTSMSRCTL0_0	(g_tz_data->controller_base + 0x038)
#define LVTSMSRCTL1_0	(g_tz_data->controller_base + 0x03C)
#define LVTSTSSEL_0     (g_tz_data->controller_base + 0x040)
#define LVTSDEVICETO_0	(g_tz_data->controller_base + 0x044)
#define LVTSCALSCALE_0	(g_tz_data->controller_base + 0x048)
#define LVTS_ID_0	(g_tz_data->controller_base + 0x04C)
#define LVTS_CONFIG_0	(g_tz_data->controller_base + 0x050)
#define LVTSEDATA00_0	(g_tz_data->controller_base + 0x054)
#define LVTSEDATA01_0	(g_tz_data->controller_base + 0x058)
#define LVTSEDATA02_0	(g_tz_data->controller_base + 0x05C)
#define LVTSEDATA03_0	(g_tz_data->controller_base + 0x060)
#define LVTSMSR0_0	(g_tz_data->controller_base + 0x090)
#define LVTSMSR1_0	(g_tz_data->controller_base + 0x094)
#define LVTSMSR2_0	(g_tz_data->controller_base + 0x098)
#define LVTSMSR3_0	(g_tz_data->controller_base + 0x09C)
#define LVTSIMMD0_0	(g_tz_data->controller_base + 0x0A0)
#define LVTSIMMD1_0	(g_tz_data->controller_base + 0x0A4)
#define LVTSIMMD2_0	(g_tz_data->controller_base + 0x0A8)
#define LVTSIMMD3_0	(g_tz_data->controller_base + 0x0AC)
#define LVTSRDATA0_0	(g_tz_data->controller_base + 0x0B0)
#define LVTSRDATA1_0	(g_tz_data->controller_base + 0x0B4)
#define LVTSRDATA2_0	(g_tz_data->controller_base + 0x0B8)
#define LVTSRDATA3_0	(g_tz_data->controller_base + 0x0BC)
#define LVTSPROTCTL_0	(g_tz_data->controller_base + 0x0C0)
#define LVTSPROTTA_0	(g_tz_data->controller_base + 0x0C4)
#define LVTSPROTTB_0	(g_tz_data->controller_base + 0x0C8)
#define LVTSPROTTC_0	(g_tz_data->controller_base + 0x0CC)
#define LVTSCLKEN_0	(g_tz_data->controller_base + 0x0E4)
#define LVTSDBGSEL_0	(g_tz_data->controller_base + 0x0E8)
#define LVTSDBGSIG_0	(g_tz_data->controller_base + 0x0EC)
#define LVTSSPARE0_0	(g_tz_data->controller_base + 0x0F0)
#define LVTSSPARE1_0	(g_tz_data->controller_base + 0x0F4)
#define LVTSSPARE2_0	(g_tz_data->controller_base + 0x0F8)
#define LVTSSPARE3_0	(g_tz_data->controller_base + 0x0FC)

#define THERMINTST	(g_tz_data->controller_base + 0xF04)
/*==================================================
 * LVTS register mask
 *==================================================
 */
#define THERMAL_COLD_INTERRUPT_0		0x00000001
#define THERMAL_HOT_INTERRUPT_0			0x00000002
#define THERMAL_LOW_OFFSET_INTERRUPT_0		0x00000004
#define THERMAL_HIGH_OFFSET_INTERRUPT_0		0x00000008
#define THERMAL_HOT2NORMAL_INTERRUPT_0		0x00000010
#define THERMAL_COLD_INTERRUPT_1		0x00000020
#define THERMAL_HOT_INTERRUPT_1			0x00000040
#define THERMAL_LOW_OFFSET_INTERRUPT_1		0x00000080
#define THERMAL_HIGH_OFFSET_INTERRUPT_1		0x00000100
#define THERMAL_HOT2NORMAL_INTERRUPT_1		0x00000200
#define THERMAL_COLD_INTERRUPT_2		0x00000400
#define THERMAL_HOT_INTERRUPT_2			0x00000800
#define THERMAL_LOW_OFFSET_INTERRUPT_2		0x00001000
#define THERMAL_HIGH_OFFSET_INTERRUPT_2		0x00002000
#define THERMAL_HOT2NORMAL_INTERRUPT_2		0x00004000
#define THERMAL_AHB_TIMEOUT_INTERRUPT		0x00008000
#define THERMAL_DEVICE_TIMEOUT_INTERRUPT	0x00008000
#define THERMAL_IMMEDIATE_INTERRUPT_0		0x00010000
#define THERMAL_IMMEDIATE_INTERRUPT_1		0x00020000
#define THERMAL_IMMEDIATE_INTERRUPT_2		0x00040000
#define THERMAL_FILTER_INTERRUPT_0		0x00080000
#define THERMAL_FILTER_INTERRUPT_1		0x00100000
#define THERMAL_FILTER_INTERRUPT_2		0x00200000
#define THERMAL_COLD_INTERRUPT_3		0x00400000
#define THERMAL_HOT_INTERRUPT_3			0x00800000
#define THERMAL_LOW_OFFSET_INTERRUPT_3		0x01000000
#define THERMAL_HIGH_OFFSET_INTERRUPT_3		0x02000000
#define THERMAL_HOT2NORMAL_INTERRUPT_3		0x04000000
#define THERMAL_IMMEDIATE_INTERRUPT_3		0x08000000
#define THERMAL_FILTER_INTERRUPT_3		0x10000000
#define THERMAL_PROTECTION_STAGE_1		0x20000000
#define THERMAL_PROTECTION_STAGE_2		0x40000000
#define THERMAL_PROTECTION_STAGE_3		0x80000000
#endif /* __MTK_TZ_SOC_LVTS_H__ */
