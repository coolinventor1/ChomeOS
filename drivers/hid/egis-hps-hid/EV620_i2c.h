#ifndef __EV620_I2C_H__
#define __EV620_I2C_H__

#include <i2c-hid.h>
#include <linux/hid-sensor-hub.h>

#define FW_VER_LEN              3

#define EV610_FW_VAR_OFFSET	0x3000

#define GPIO_LEVEL_REG_15_8	EV610_FW_VAR_OFFSET + 0x33

#define FW_VER_REG_MAJOR        EV610_FW_VAR_OFFSET + 0xBFD

enum EV620_feature_report_id {
	REPORT_ID,
	CONNECT_TYPE,
	DETECT_TYPE,
	REPORT_STATE,
	POWER_STATE,
	SENSOR_STATE,
	DETECT_TYPE_MULTI,
	MIN_REPORT_INTERVAL_0,
	MIN_REPORT_INTERVAL_1,
	MIN_REPORT_INTERVAL_2,
	REPORT_INTERVAL,
	MAX_REPORT_INTERVAL_0,
	MAX_REPORT_INTERVAL_1,
	MAX_REPORT_INTERVAL_2,
	HUMAN_PRESENCE_MAX_0,
	HUMAN_PRESENCE_MAX_1,
	PROXIMITY_SENSITVITY_0,
	PROXIMITY_SENSITVITY_1,
	HUMAN_PRESENCE_THRESHOLD_0,
	HUMAN_PRESENCE_THRESHOLD_1,
};

struct feature_report {
	u8 report_id;
	u8 connect_type;
	u8 detect_type;
	u8 reporting_state;
	u8 power_state;
	u8 sensor_state;
	u8 detect_type_multi;
	u8 min_report_interval_0;
	u8 min_report_interval_1;
	u8 min_report_interval_2;
	u8 report_interval;
	u8 max_report_interval_0;
	u8 max_report_interval_1;
	u8 max_report_interval_2;
	u8 human_presence_max_0;
	u8 human_presence_max_1;
	u8 proximity_sensitvity_0;
	u8 proximity_sensitvity_1;
	u8 human_presence_threshold_0;
	u8 human_presence_threshold_1;
} __packed;
#if 0
struct feature_report ev610_init_feature = { 
	.report_id = 0x01,
	.connect_type = 0x01,
	.detect_type = 0x01,
	.reporting_state = 0x01,
	.power_state = 0x02,
	.sensor_state = 0x02,
	.detect_type_multi = 0x02,
	.min_report_interval_0 = 0xC8,
	.min_report_interval_1 = 0x0,
	.min_report_interval_2 = 0x0,
	.report_interval = 0x0,
	.max_report_interval_0 = 0xC8,
	.max_report_interval_1 = 0x0,
	.max_report_interval_2 = 0x0,
	.human_presence_max_0 = 0x80,
	.human_presence_max_1 = 0x0,
	.proximity_sensitvity_0 = 0x01,
	.proximity_sensitvity_1 = 0x80,
	.human_presence_threshold_0 = 0x01,
	.human_presence_threshold_1 = 0x80
};
#endif
struct HPD_input_report {
	u8 report_id;
	u8 sensor_state;
	u8 sensor_event;
	u8 human_presence;
	u8 human_attention;
	u8 temp0;
	u8 temp1;
	u8 temp2;
	u8 temp3;
} __packed;

struct ALS_input_report {
	u8 report_id;
	u8 sensor_state;
	u8 sensor_event;
	u8 IlluminanceValue0;
	u8 IlluminanceValue1;
	u8 ChromaticityX_Value0;
	u8 ChromaticityX_Value1;
	u8 ChromaticityY_Value0;
	u8 ChromaticityY_Value1;
} __packed;

struct i2c_hid_desc {
        __le16 wHIDDescLength;
        __le16 bcdVersion;
        __le16 wReportDescLength;
        __le16 wReportDescRegister;
        __le16 wInputRegister;
        __le16 wMaxInputLength;
        __le16 wOutputRegister;
        __le16 wMaxOutputLength;
        __le16 wCommandRegister;
        __le16 wDataRegister;
        __le16 wVendorID;
        __le16 wProductID;
        __le16 wVersionID;
        __le32 reserved;
} __packed;

struct ev620_hid_data {
	struct i2c_hid *ihid;
	struct i2chid_ops *ops;
        struct delayed_work hpd_work;
	struct delayed_work int_work;
	struct delayed_work hdesc_work;
        struct hid_device *hid;
	struct hid_report *report;
	struct HPD_input_report *hpd_input;
	struct ALS_input_report *als_input;
	struct feature_report *feature;
	struct i2c_hid_desc *hdesc;
	struct hid_sensor_hub_device *hsdev;
	struct hid_sensor_hub_callbacks callbacks;
};

#endif /* __EV610_I2C_H__ */
