#ifndef __HX_HID_H__
#define __HX_HID_H__
// #include "hx_core.h"

/* #define HID_CFG_ID						(0x05)
#define HID_REG_RW_ID					(0x06)
#define HID_TOUCH_MONITOR_SEL_ID		(0x07)
#define HID_TOUCH_MONITOR_ID			(0x08)
#define HID_TOUCH_MONITOR_PARTIAL_ID	(0x09)
#define HID_FW_UPDATE_ID				(0x0A)
#define HID_FW_UPDATE_HANDSHAKING_ID	(0x0B)
#define HID_SELF_TEST_ID				(0x0C)
#define HID_INPUT_RD_EN_ID				(0x31) */

enum HID_ID_FUNCT {
    ID_CONTACT_COUNT = 0x03,
    ID_CFG = 0x05,
    ID_REG_RW = 0x06,
    ID_TOUCH_MONITOR_SEL = 0x07,
    ID_TOUCH_MONITOR = 0x08,
    ID_TOUCH_MONITOR_PARTIAL = 0x09,
    ID_FW_UPDATE = 0x0A,
    ID_FW_UPDATE_HANDSHAKING = 0x0B,
    ID_SELF_TEST = 0x0C,
    ID_INPUT_RD_EN = 0x31,
};

/* #define HID_SELF_TEST_SHORT			(0x11)
#define HID_SELF_TEST_OPEN			(0x12)
#define HID_SELF_TEST_MICRO_OPEN	(0x13)
#define HID_SELF_TEST_RAWDATA		(0x21)
#define HID_SELF_TEST_NOISE			(0x22) */

enum HID_SELF_TEST_TYPE {
    HID_SELF_TEST_SHORT = 0x11,
    HID_SELF_TEST_OPEN = 0x12,
    HID_SELF_TEST_MICRO_OPEN = 0x13,
    HID_SELF_TEST_RAWDATA = 0x21,
    HID_SELF_TEST_NOISE = 0x22,
};

/* #define HID_RAW_DATA_TYPE_DELTA     (0x09)
#define HID_RAW_DATA_TYPE_RAW       (0x0A)
#define HID_RAW_DATA_TYPE_BASELINE  (0x0B) */

enum HID_RAW_DATA_TYPE {
    HID_RAW_DATA_TYPE_DELTA = 0x09,
    HID_RAW_DATA_TYPE_RAW = 0x0A,
    HID_RAW_DATA_TYPE_BASELINE = 0x0B,
};

enum HID_FW_UPDATE_TYPE {
    HID_FW_UPDATE_TYPE_BL = 0x77,
    HID_FW_UPDATE_TYPE_MAIN = 0x55,
};

enum HID_FW_UPDATE_ERROR_CODE {
	FWUP_ERROR_NO_ERROR = 0x77,
	FWUP_ERROR_MCU_00 = 0x00,
	FWUP_ERROR_MCU_A0 = 0xA0,
	FWUP_ERROR_NO_BL = 0xC1,
	FWUP_ERROR_NO_MAIN = 0xC2,
	FWUP_ERROR_BL = 0xB2,
	FWUP_ERROR_PW = 0xB3,
	FWUP_ERROR_ERASE_FLASH = 0xB4,
	FWUP_ERROR_FLASH_PROGRAMMING = 0xB5,
	FWUP_ERROR_NO_DEVICE = 0xFFFFFF00,
	FWUP_ERROR_LOAD_FW_BIN = 0xFFFFFF01,
	FWUP_ERROR_INITIAL = 0xFFFFFF02,
	FWUP_ERROR_POLLING_TIMEOUT = 0xFFFFFF03,
	FWUP_ERROR_FW_TRANSFER = 0xFFFFFF04
};

typedef struct hx_hid_req_cfg {
    uint32_t processing_id;
    uint32_t data_type;
    uint32_t self_test_type;
    uint32_t reg_addr;
    uint32_t reg_data;
    uint32_t handshake_set;
    uint32_t handshake_get;
    struct firmware *fw;
} hx_hid_req_cfg_t;

struct himax_ts_data;

#define HID_FW_UPDATE_BL_CMD    (0x95)

int hx_hid_probe(struct himax_ts_data *ts);
void hx_hid_remove(struct himax_ts_data *ts);

void hx_hid_update_info(void);
int hx_hid_report(struct himax_ts_data *ts, uint8_t *data, int32_t len);

#endif