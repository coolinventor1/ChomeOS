#include <linux/device.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/init.h>

#include <linux/interrupt.h>
#include <linux/gpio.h>

#include <linux/i2c.h>

#include <linux/hid.h>
#include <linux/string.h>
#include "EV620_i2c.h"

#define DRIVER_AUTHOR 	"Eddie.lee <eddie.lee@egisvision.com>"
#define DRIVER_DESC   	"EV620 I2C HPD-ALS Test"

#define HID_PHY_DEV	"EV620 HPD-ALS Sensor (I2C)"

// we want GPIO_17 (pin 11 on P5 pinout raspberry pi rev. 2 board)
// to generate interrupt
#define GPIO_ANY_GPIO               17 

// text below will be seen in 'cat /proc/interrupt' command
#define GPIO_ANY_GPIO_DESC           "HPD interrupt"

// below is optional, used in more complex code, in our case, this could be
// NULL
#define GPIO_ANY_GPIO_DEVICE_DESC    "EV620-HPD"

struct i2c_client *client = NULL;
struct i2c_adapter *EV620_i2c_adapter = NULL;

struct hid_device *hid = NULL;

struct ev620_hid_data *hid_data;

int ready = 0;

/* BIOMETRIC PRESENCE*/
#if 0
static u8 report_descriptor[] = {
0x05, 0x20,          /* Usage page */
0x09, 0x11,          /* BIOMETRIC PRESENCE  */
0xA1, 0x00,          /* HID Collection (Physical) */

//feature reports(xmit/receive)
0x85, 5,           /* HID  Report ID */
0x05, 0x20,        /* HID usage page sensor */
0x0A, 0x09, 0x03,  /* Sensor property and sensor connection type */
0x15, 0,           /* HID logical MIN_8(0) */
0x25, 2,           /* HID logical MAX_8(2) */
0x75, 8,           /* HID report size(8) */
0x95, 1,           /* HID report count(1) */
0xA1, 0x02,        /* HID collection (logical) */
0x0A, 0x30, 0x08, /* Sensor property connection type intergated sel*/
0x0A, 0x31, 0x08, /* Sensor property connection type attached sel */
0x0A, 0x32, 0x08, /* Sensor property connection type external sel */
0xB1, 0x00,       /* HID feature (Data_Arr_Abs) */
0xC0,             /* HID end collection */
0x0A, 0x16, 0x03, /* HID usage sensor property reporting state */
0x15, 0,          /* HID logical Min_8(0) */
0x25, 5,          /* HID logical Max_8(5) */
0x75, 8,          /* HID report size(8) */
0x95, 1,          /* HID report count(1) */
0xA1, 0x02,       /* HID collection(logical) */
0x0A, 0x40, 0x08, /* Sensor property report state no events sel */
0x0A, 0x41, 0x08, /* Sensor property report state all events sel */
0x0A, 0x42, 0x08, /* Sensor property report state threshold events sel */
0x0A, 0x43, 0x08, /* Sensor property report state no events wake sel */
0x0A, 0x44, 0x08, /* Sensor property report state all events wake sel */
0x0A, 0x45, 0x08, /* Sensor property report state threshold events wake sel */
0xB1, 0x00,       /* HID feature (Data_Arr_Abs) */
0xC0,             /* HID end collection */
0x0A, 0x19, 0x03, /* HID usage sensor property power state */
0x15, 0,          /* HID logical Min_8(0) */
0x25, 5,          /* HID logical Max_8(5) */
0x75, 8,          /* HID report size(8) */
0x95, 1,          /* HID report count(1) */
0xA1, 0x02,       /* HID collection(logical) */
0x0A, 0x50, 0x08, /* Sensor property power state undefined sel */
0x0A, 0x51, 0x08, /* Sensor property power state D0 full power  sel */
0x0A, 0x52, 0x08, /* Sensor property power state D1 low power sel */
0x0A, 0x53, 0x08, /* Sensor property power state D2 standby with wake sel */
0x0A, 0x54, 0x08, /* Sensor property power state D3 sleep with wake  sel */
0x0A, 0x55, 0x08, /* Sensor property power state D4 power off sel */
0xB1, 0x00,       /* HID feature (Data_Arr_Abs) */
0xC0,             /* HID end collection */
0x0A, 0x01, 0x02, /* HID usage sensor state */
0x15, 0,          /* HID logical Min_8(0) */
0x25, 6,          /* HID logical Max_8(6) */
0x75, 8,          /* HID report size(8) */
0x95, 1,          /* HID report count(1) */
0xA1, 0x02,       /* HID collection(logical) */
0x0A, 0x00, 0x08, /* HID usage sensor state unknown sel */
0x0A, 0x01, 0x08, /* HID usage sensor state ready sel */
0x0A, 0x02, 0x08, /* HID usage sensor state not available sel */
0x0A, 0x03, 0x08, /* HID usage sensor state no data sel */
0x0A, 0x04, 0x08, /* HID usage sensor state initializing sel */
0x0A, 0x05, 0x08, /* HID usage sensor state access denied sel */
0x0A, 0x06, 0x08, /* HID usage sensor state error sel */
0xB1, 0x00,       /* HID feature (Data_Arr_Abs) */
0xC0,             /* HID end collection */
0x0A, 0x0E, 0x03, /* HID usage sensor property report interval */
0x15, 0,          /* HID logical Min_8(0) */
0x27, 0xFF, 0xFF, 0xFF, 0xFF, /* HID logical Max_32 */

0x75, 32,         /* HID report size(32) */
0x95, 1,          /* HID report count(1) */
0x55, 0,          /* HID unit exponent(0) */
0xB1, 0x02,       /* HID feature (Data_Var_Abs) */

//input report (transmit)
0x05, 0x20,              /* HID usage page sensors */
0x0A, 0x01, 0x02,        /* HID usage sensor state */
0x15, 0,                 /* HID logical Min_8(0) */
0x25, 6,                 /* HID logical Max_8(6) */
0x75, 8,                 /* HID report size(8) */
0x95, 1,                 /* HID report count (1) */
0xA1, 0x02,              /* HID end collection (logical) */
0x0A, 0x00, 0x08,        /* HID usage sensor state unknown sel */
0x0A, 0x01, 0x08,        /* HID usage sensor state ready sel */
0x0A, 0x02, 0x08,        /* HID usage sensor state not available sel */
0x0A, 0x03, 0x08,        /* HID usage sensor state no data sel */
0x0A, 0x04, 0x08,        /* HID usage sensor state initializing sel */
0x0A, 0x05, 0x08,        /* HID usage sensor state access denied sel */
0x0A, 0x06, 0x08,        /* HID usage sensor state error sel */
0X81, 0x00,              /* HID Input (Data_Arr_Abs) */
0xC0,                    /* HID end collection */
0x0A, 0x02, 0x02,        /* HID usage sensor event */
0x15, 0,                 /* HID logical Min_8(0) */
0x25, 5,                 /* HID logical Max_8(5) */
0x75, 8,                 /* HID report size(8) */
0x95, 1,                 /* HID report count (1) */
0xA1, 0x02,              /* HID end collection (logical) */
0x0A, 0x10, 0x08,        /* HID usage sensor event unknown sel */
0x0A, 0x11, 0x08,        /* HID usage sensor event state changed sel */
0x0A, 0x12, 0x08,        /* HID usage sensor event property changed sel */
0x0A, 0x13, 0x08,        /* HID usage sensor event data updated sel */
0x0A, 0x14, 0x08,        /* HID usage sensor event poll response sel */
0x0A, 0x15, 0x08,        /* HID usage sensor event change sensitivity sel */
0X81, 0x00,              /* HID Input (Data_Arr_Abs) */
0xC0,                    /* HID end collection */
0x0A, 0xB1, 0x04,        /* HID usage sensor data BIOMETRIC HUMAN PRESENCE */
0x15, 0,                 /* HID logical Min_8(0) */
0x25, 1,                 /* HID logical Max_8(1) */
0x75, 8,                 /* HID report size(8) */
0x95, 1,                 /* HID report count (1) */
0X81, 0x02,              /* HID Input (Data_Var_Abs) */
0xC0                     /* HID end collection */
};
#else
static u8 report_descriptor[] = {
    0x05, 0x20,										//HID_USAGE_PAGE_SENSOR,         // USAGE_PAGE (Sensor)
    0x09, 0x41,										//HID_USAGE_SENSOR_TYPE_LIGHT_AMBIENTLIGHT, // USAGE (AmbientLight)
    0xA1, 0x00,										//HID_COLLECTION(Physical),
    0x85, 0x02,                                  //   Report ID (2)
    //feature reports (xmit/receive)
    0x05, 0x20,										//HID_USAGE_PAGE_SENSOR,		
    0x0A, 0x09, 0x03,									//HID_USAGE_SENSOR_PROPERTY_SENSOR_CONNECTION_TYPE,  // NAry
    0x15, 0x00,										//HID_LOGICAL_MIN_8(0),
    0x25, 0x02,										//HID_LOGICAL_MAX_8(2),
    0x75, 0x08,										//HID_REPORT_SIZE(8),
    0x95, 0x01,										//HID_REPORT_COUNT(1),
    0xA1, 0x02,										//HID_COLLECTION(Logical),
    0x0A, 0x30, 0x08,								//HID_USAGE_SENSOR_PROPERTY_CONNECTION_TYPE_PC_INTEGRATED_SEL,
    0x0A, 0x31, 0x08,								//HID_USAGE_SENSOR_PROPERTY_CONNECTION_TYPE_PC_ATTACHED_SEL,
    0x0A, 0x32, 0x08,								//HID_USAGE_SENSOR_PROPERTY_CONNECTION_TYPE_PC_EXTERNAL_SEL,
    0xB1, 0x00,										//HID_FEATURE(Data_Arr_Abs),
    0xC0,											//HID_END_COLLECTION,
    // Reporting State - RW
    0x0A, 0x16, 0x03,								//HID_USAGE_SENSOR_PROPERTY_REPORTING_STATE,
    0x15, 0x00,										//HID_LOGICAL_MIN_8(0),
    0x25, 0x05,										//HID_LOGICAL_MAX_8(5),
    0x75, 0x08,										//HID_REPORT_SIZE(8),
    0x95, 0x01,										//HID_REPORT_COUNT(1),
    0xA1, 0x02,										//HID_COLLECTION(Logical),
    0x0A, 0x40, 0x08,								//HID_USAGE_SENSOR_PROPERTY_REPORTING_STATE_NO_EVENTS_SEL,
    0x0A, 0x41, 0x08,								//HID_USAGE_SENSOR_PROPERTY_REPORTING_STATE_ALL_EVENTS_SEL,
    0x0A, 0x42, 0x08,								//HID_USAGE_SENSOR_PROPERTY_REPORTING_STATE_THRESHOLD_EVENTS_SEL,
    0x0A, 0x43, 0x08,								//HID_USAGE_SENSOR_PROPERTY_REPORTING_STATE_NO_EVENTS_WAKE_SEL,
    0x0A, 0x44, 0x08,								//HID_USAGE_SENSOR_PROPERTY_REPORTING_STATE_ALL_EVENTS_WAKE_SEL,
    0x0A, 0x45, 0x08,								//HID_USAGE_SENSOR_PROPERTY_REPORTING_STATE_THRESHOLD_EVENTS_WAKE_SEL,
    0xB1, 0x00,										//HID_FEATURE(Data_Arr_Abs),
    0xC0,											//HID_END_COLLECTION,
    // Power State - RW
    0x0A, 0x19, 0x03,								//HID_USAGE_SENSOR_PROPERTY_POWER_STATE,
    0x15, 0x00,										//HID_LOGICAL_MIN_8(0),
    0x25, 0x05,										//HID_LOGICAL_MAX_8(5),
    0x75, 0x08,										//HID_REPORT_SIZE(8),
    0x95, 0x01,										//HID_REPORT_COUNT(1),
    0xA1, 0x02,										//HID_COLLECTION(Logical),
    0x0A, 0x50, 0x08,								//HID_USAGE_SENSOR_PROPERTY_POWER_STATE_UNDEFINED_SEL,
    0x0A, 0x51, 0x08,								//HID_USAGE_SENSOR_PROPERTY_POWER_STATE_D0_FULL_POWER_SEL,
    0x0A, 0x52, 0x08,								//HID_USAGE_SENSOR_PROPERTY_POWER_STATE_D1_LOW_POWER_SEL,
    0x0A, 0x53, 0x08,								//HID_USAGE_SENSOR_PROPERTY_POWER_STATE_D2_STANDBY_WITH_WAKE_SEL,
    0x0A, 0x54, 0x08,								//HID_USAGE_SENSOR_PROPERTY_POWER_STATE_D3_SLEEP_WITH_WAKE_SEL,
    0x0A, 0x55, 0x08,								//HID_USAGE_SENSOR_PROPERTY_POWER_STATE_D4_POWER_OFF_SEL,
    0xB1, 0x00,										//HID_FEATURE(Data_Arr_Abs),
    0xC0,											//HID_END_COLLECTION,
    // Sensor State - RW
    0x0A, 0x01, 0x02,								//HID_USAGE_SENSOR_STATE,
    0x15, 0x00,										//HID_LOGICAL_MIN_8(0),
    0x25, 0x06,										//HID_LOGICAL_MAX_8(6),
    0x75, 0x08,										//HID_REPORT_SIZE(8),
    0x95, 0x01,										//HID_REPORT_COUNT(1),
    0xA1, 0x02,										//HID_COLLECTION(Logical),
    0x0A, 0x00, 0x08,								//HID_USAGE_SENSOR_STATE_UNKNOWN_SEL,
    0x0A, 0x01, 0x08,								//HID_USAGE_SENSOR_STATE_READY_SEL,
    0x0A, 0x02, 0x08,								//HID_USAGE_SENSOR_STATE_NOT_AVAILABLE_SEL,
    0x0A, 0x03, 0x08,								//HID_USAGE_SENSOR_STATE_NO_DATA_SEL,
    0x0A, 0x04, 0x08,								//HID_USAGE_SENSOR_STATE_INITIALIZING_SEL,
    0x0A, 0x05, 0x08,								//HID_USAGE_SENSOR_STATE_ACCESS_DENIED_SEL,
    0x0A, 0x06, 0x08,								//HID_USAGE_SENSOR_STATE_ERROR_SEL,
    0xB1, 0x00,										//HID_FEATURE(Data_Arr_Abs),
    0xC0,											//HID_END_COLLECTION,
    // Report Interval - RW
    0x0A, 0x0E, 0x03,								//HID_USAGE_SENSOR_PROPERTY_REPORT_INTERVAL,
    0x15, 0x00,										//HID_LOGICAL_MIN_8(0),
    0x27, 0xFF, 0xFF, 0xFF, 0xFF,					//HID_LOGICAL_MAX_32(0xFF, 0xFF, 0xFF, 0xFF),
    0x75, 0x20,										//HID_REPORT_SIZE(32),
    0x95, 0x01,										//HID_REPORT_COUNT(1),
    0x55, 0x00,										//HID_UNIT_EXPONENT(0),
    0xB1, 0x02,										//HID_FEATURE(Data_Var_Abs),
    // Minimum Report Interval  -  RO
    0x0A, 0x04, 0x03,								//HID_USAGE_SENSOR_PROPERTY_MINIMUM_REPORT_INTERVAL,
    0x15, 0x00,										//HID_LOGICAL_MIN_8(0),
    0x27, 0xFF, 0xFF, 0xFF, 0xFF,					//HID_LOGICAL_MAX_32(0xFF, 0xFF, 0xFF, 0xFF),
    0x75, 0x20,										//HID_REPORT_SIZE(32),
    0x95, 0x01,										//HID_REPORT_COUNT(1),
    0x55, 0x00,										//HID_UNIT_EXPONENT(0),
    0xB1, 0x02,										//HID_FEATURE(Data_Var_Abs),
    // Range Maximum - RO
    0x0A, 0xD1, 0x24,								//HID_USAGE_SENSOR_DATA(HID_USAGE_SENSOR_DATA_LIGHT_ILLUMINANCE,HID_USAGE_SENSOR_DATA_MOD_MAX),
    0x15, 0x00,										//HID_LOGICAL_MIN_8(0),
    0x27, 0xFF, 0xFF, 0xFF, 0xFF,					//HID_LOGICAL_MAX_32(0xFF, 0xFF, 0xFF, 0xFF),
    0x75, 0x20,										//HID_REPORT_SIZE(32),
    0x95, 0x01,										//HID_REPORT_COUNT(1),
    0x55, 0x0F,										//HID_UNIT_EXPONENT(0x0F), // scale default unit to provide 1 digit past decimal point
    0xB1, 0x02,										//HID_FEATURE(Data_Var_Abs),
    // Range Minimum - RO
    0x0A, 0xD1, 0x34,								//HID_USAGE_SENSOR_DATA(HID_USAGE_SENSOR_DATA_LIGHT_ILLUMINANCE,HID_USAGE_SENSOR_DATA_MOD_MIN),
    0x15, 0x00,										//HID_LOGICAL_MIN_8(0),
    0x26, 0xFF, 0xFF,								//HID_LOGICAL_MAX_16(0xFF, 0xFF),
    0x75, 0x10,										//HID_REPORT_SIZE(16),
    0x95, 0x01,										//HID_REPORT_COUNT(1),
    0x55, 0x0F,										//HID_UNIT_EXPONENT(0x0F), // scale default unit to provide 1 digit past decimal point
    0xB1, 0x02,										//HID_FEATURE(Data_Var_Abs),
    // Change Sensitivity Absolute - RW
    0x0A, 0xD1, 0x14,								//HID_USAGE_SENSOR_DATA(HID_USAGE_SENSOR_DATA_LIGHT_ILLUMINANCE,HID_USAGE_SENSOR_DATA_MOD_CHANGE_SENSITIVITY_ABS),
    0x15, 0x00,										//HID_LOGICAL_MIN_8(0),
    0x26, 0xFF, 0xFF,								//HID_LOGICAL_MAX_16(0xFF, 0xFF),
    0x75, 0x10,										//HID_REPORT_SIZE(16),
    0x95, 0x01,										//HID_REPORT_COUNT(1),
    0x55, 0x0D,										//HID_UNIT_EXPONENT(0x0D),  // scale default unit to provide 3 digits past decimal point
    0xB1, 0x02,										//HID_FEATURE(Data_Var_Abs),
    //input reports (transmit)
    0x05, 0x20,									//		HID_USAGE_PAGE_SENSOR,
    0x0A, 0x01, 0x02,							//				HID_USAGE_SENSOR_STATE,
    0x15, 0x00,									//		HID_LOGICAL_MIN_8(0),
    0x25, 0x06,									//		HID_LOGICAL_MAX_8(6),
    0x75, 0x08,									//				HID_REPORT_SIZE(8),
    0x95, 0x01,									//				HID_REPORT_COUNT(1),
    0xA1, 0x02,									//		HID_COLLECTION(Logical),
    0x0A, 0x00, 0x08,							//				HID_USAGE_SENSOR_STATE_UNKNOWN_SEL,
    0x0A, 0x01, 0x08,							//				HID_USAGE_SENSOR_STATE_READY_SEL,
    0x0A, 0x02, 0x08,							//				HID_USAGE_SENSOR_STATE_NOT_AVAILABLE_SEL,
    0x0A, 0x03, 0x08,							//				HID_USAGE_SENSOR_STATE_NO_DATA_SEL,
    0x0A, 0x04, 0x08,							//				HID_USAGE_SENSOR_STATE_INITIALIZING_SEL,
    0x0A, 0x05, 0x08,							//				HID_USAGE_SENSOR_STATE_ACCESS_DENIED_SEL,
    0x0A, 0x06, 0x08,							//				HID_USAGE_SENSOR_STATE_ERROR_SEL,
    0x81, 0x00,									//		HID_INPUT(Data_Arr_Abs),
    0xC0,										//		HID_END_COLLECTION,
    0x0A, 0x02, 0x02,							//				HID_USAGE_SENSOR_EVENT,
    0x15, 0x00,									//		HID_LOGICAL_MIN_8(0),
    0x25, 0x05,									//		HID_LOGICAL_MAX_8(5),
    0x75, 0x08,									//				HID_REPORT_SIZE(8),
    0x95, 0x01,									//				HID_REPORT_COUNT(1),
    0xA1, 0x02,									//			HID_COLLECTION(Logical),
    0x0A, 0x10, 0x08,							//		HID_USAGE_SENSOR_EVENT_UNKNOWN_SEL,
    0x0A, 0x11, 0x08,							//		HID_USAGE_SENSOR_EVENT_STATE_CHANGED_SEL,
    0x0A, 0x12, 0x08,							//		HID_USAGE_SENSOR_EVENT_PROPERTY_CHANGED_SEL,
    0x0A, 0x13, 0x08,							//		HID_USAGE_SENSOR_EVENT_DATA_UPDATED_SEL,
    0x0A, 0x14, 0x08,							//		HID_USAGE_SENSOR_EVENT_POLL_RESPONSE_SEL,
    0x0A, 0x15, 0x08,							//		HID_USAGE_SENSOR_EVENT_CHANGE_SENSITIVITY_SEL,
    0x81, 0x00,									//		HID_INPUT(Data_Arr_Abs),
    0xC0,										//				HID_END_COLLECTION,
    0x0A, 0xD1, 0x04,							//		HID_USAGE_SENSOR_DATA_LIGHT_ILLUMINANCE,
    0x15, 0x00,									//		HID_LOGICAL_MIN_8(0),
    0x26, 0xFF, 0xFF,							//		HID_LOGICAL_MAX_16(0xFF,0xFF),
    0x55, 0x0F,									//		HID_UNIT_EXPONENT(0x0F), // scale default unit to provide 1 digit past decimal point
    0x75, 0x10,									//		HID_REPORT_SIZE(16),
    0x95, 0x01,									//		HID_REPORT_COUNT(1),
    0x81, 0x02,									//		HID_INPUT(Data_Var_Abs),
    0x0A, 0xD4, 0x04,							//		HID_USAGE_SENSOR_DATA_LIGHT_CHROMATICITY_X,
    0x15, 0x00,									//		HID_LOGICAL_MIN_8(0),
    0x26, 0xFF, 0xFF,							//		HID_LOGICAL_MAX_16(0xFF,0xFF),
    0x55, 0x0C,									//		HID_UNIT_EXPONENT(0x0C), // scale default unit to provide 4 digits past decimal point
    0x75, 0x10,									//		HID_REPORT_SIZE(16),
    0x95, 0x01,									//		HID_REPORT_COUNT(1),
    0x81, 0x02,									//		HID_INPUT(Data_Var_Abs),
    0x0A, 0xD5, 0x04,							//		HID_USAGE_SENSOR_DATA_LIGHT_CHROMATICITY_Y,
    0x15, 0x00,									//		HID_LOGICAL_MIN_8(0),
    0x26, 0xFF, 0xFF,							//		HID_LOGICAL_MAX_16(0xFF,0xFF),
    0x55, 0x0C,									//		HID_UNIT_EXPONENT(0x0C), // scale default unit to provide 4 digits past decimal point
    0x75, 0x10,									//		HID_REPORT_SIZE(16),
    0x95, 0x01,									//	HID_REPORT_COUNT(1),
    0x81, 0x02,									//		HID_INPUT(Data_Var_Abs),
    0xC0,										//		HID_END_COLLECTION

    0x05, 0x20,                   // Usage Page (0x20)
    0x09, 0x01,                   // Usage (0x01)
    0xA1, 0x01,                   // Collection (Application)
    0x85, 0x01,                   //   Report ID (1)
    0x05, 0x20,                   //   Usage Page (0x20)
    0x09, 0x11,                   //   Usage (0x11)
    0xA1, 0x00,                   //   Collection (Physical)
    0x05, 0x20,                   //     Usage Page (0x20)
    0x0A, 0x09, 0x03,             //     Usage (0x0309)
    0x15, 0x00,                   //     Logical Minimum (0)
    0x25, 0x02,                   //     Logical Maximum (2)
    0x75, 0x08,                   //     Report Size (8)
    0x95, 0x01,                   //     Report Count (1)
    0xA1, 0x02,                   //     Collection (Logical)
    0x0A, 0x30, 0x08,             //       Usage (0x0830)
    0x0A, 0x31, 0x08,             //       Usage (0x0831)
    0x0A, 0x32, 0x08,             //       Usage (0x0832)
    0xB1, 0x00,                   //       Feature (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0xC0,                         //     End Collection
    0x0A, 0x1F, 0x03,             //     Usage (0x031F)
    0x15, 0x00,                   //     Logical Minimum (0)
    0x25, 0x01,                   //     Logical Maximum (1)
    0x75, 0x01,                   //     Report Size (1)
    0x95, 0x01,                   //     Report Count (1)
    0xA1, 0x02,                   //     Collection (Logical)
    0x0A, 0xC0, 0x09,             //       Usage (0x09C0)
    0xB1, 0x03,                   //       Feature (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0xC0,                         //     End Collection
    0x75, 0x07,                   //     Report Size (7)
    0x95, 0x01,                   //     Report Count (1)
    0xB1, 0x03,                   //     Feature (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0x0A, 0x16, 0x03,             //     Usage (0x0316)
    0x15, 0x00,                   //     Logical Minimum (0)
    0x25, 0x05,                   //     Logical Maximum (5)
    0x75, 0x08,                   //     Report Size (8)
    0x95, 0x01,                   //     Report Count (1)
    0xA1, 0x02,                   //     Collection (Logical)
    0x0A, 0x40, 0x08,             //       Usage (0x0840)
    0x0A, 0x41, 0x08,             //       Usage (0x0841)
    0x0A, 0x42, 0x08,             //       Usage (0x0842)
    0x0A, 0x43, 0x08,             //       Usage (0x0843)
    0x0A, 0x44, 0x08,             //       Usage (0x0844)
    0x0A, 0x45, 0x08,             //       Usage (0x0845)
    0xB1, 0x00,                   //       Feature (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0xC0,                         //     End Collection
    0x0A, 0x19, 0x03,             //     Usage (0x0319)
    0x15, 0x00,                   //     Logical Minimum (0)
    0x25, 0x05,                   //     Logical Maximum (5)
    0x75, 0x08,                   //     Report Size (8)
    0x95, 0x01,                   //     Report Count (1)
    0xA1, 0x02,                   //     Collection (Logical)
    0x0A, 0x50, 0x08,             //       Usage (0x0850)
    0x0A, 0x51, 0x08,             //       Usage (0x0851)
    0x0A, 0x52, 0x08,             //       Usage (0x0852)
    0x0A, 0x53, 0x08,             //       Usage (0x0853)
    0x0A, 0x54, 0x08,             //       Usage (0x0854)
    0x0A, 0x55, 0x08,             //       Usage (0x0855)
    0xB1, 0x00,                   //       Feature (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0xC0,                         //     End Collection
    0x0A, 0x01, 0x02,             //     Usage (0x0201)
    0x15, 0x00,                   //     Logical Minimum (0)
    0x25, 0x06,                   //     Logical Maximum (6)
    0x75, 0x08,                   //     Report Size (8)
    0x95, 0x01,                   //     Report Count (1)
    0xA1, 0x02,                   //     Collection (Logical)
    0x0A, 0x00, 0x08,             //       Usage (0x0800)
    0x0A, 0x01, 0x08,             //       Usage (0x0801)
    0x0A, 0x02, 0x08,             //       Usage (0x0802)
    0x0A, 0x03, 0x08,             //       Usage (0x0803)
    0x0A, 0x04, 0x08,             //       Usage (0x0804)
    0x0A, 0x05, 0x08,             //       Usage (0x0805)
    0x0A, 0x06, 0x08,             //       Usage (0x0806)
    0xB1, 0x00,                   //       Feature (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0xC0,                         //     End Collection
    0x0A, 0x1F, 0x03,             //     Usage (0x031F)
    0x15, 0x00,                   //     Logical Minimum (0)
    0x25, 0x01,                   //     Logical Maximum (1)
    0x75, 0x01,                   //     Report Size (1)
    0x95, 0x08,                   //     Report Count (8)
    0xA1, 0x02,                   //     Collection (Logical)
    0x0A, 0xC0, 0x09,             //       Usage (0x09C0)
    0x0A, 0xC1, 0x09,             //       Usage (0x09C1)
    0x0A, 0xC2, 0x09,             //       Usage (0x09C2)
    0x0A, 0xC3, 0x09,             //       Usage (0x09C3)
    0xB1, 0x03,                   //       Feature (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0xC0,                         //     End Collection
    0x0A, 0x0E, 0x03,             //     Usage (0x030E)
    0x15, 0x00,                   //     Logical Minimum (0)
    0x27, 0xFF, 0xFF, 0xFF, 0x7F, //     Logical Maximum (2147483646)
    0x75, 0x20,                   //     Report Size (32)
    0x95, 0x01,                   //     Report Count (1)
    0x55, 0x00,                   //     Unit Exponent (0)
    0xB1, 0x02,                   //     Feature (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0x0A, 0x04, 0x03,             //     Usage (0x0304)
    0x15, 0x00,                   //     Logical Minimum (0)
    0x27, 0xFF, 0xFF, 0xFF, 0x7F, //     Logical Maximum (2147483646)
    0x75, 0x20,                   //     Report Size (32)
    0x95, 0x01,                   //     Report Count (1)
    0x55, 0x00,                   //     Unit Exponent (0)
    0xB1, 0x02,                   //     Feature (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x05, 0x20,                   //     Usage Page (0x20)
    0x0A, 0x01, 0x02,             //     Usage (0x0201)
    0x15, 0x00,                   //     Logical Minimum (0)
    0x25, 0x06,                   //     Logical Maximum (6)
    0x75, 0x08,                   //     Report Size (8)
    0x95, 0x01,                   //     Report Count (1)
    0xA1, 0x02,                   //     Collection (Logical)
    0x0A, 0x00, 0x08,             //       Usage (0x0800)
    0x0A, 0x01, 0x08,             //       Usage (0x0801)
    0x0A, 0x02, 0x08,             //       Usage (0x0802)
    0x0A, 0x03, 0x08,             //       Usage (0x0803)
    0x0A, 0x04, 0x08,             //       Usage (0x0804)
    0x0A, 0x05, 0x08,             //       Usage (0x0805)
    0x0A, 0x06, 0x08,             //       Usage (0x0806)
    0x81, 0x00,                   //       Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,                         //     End Collection
    0x0A, 0x02, 0x02,             //     Usage (0x0202)
    0x15, 0x00,                   //     Logical Minimum (0)
    0x25, 0x05,                   //     Logical Maximum (5)
    0x75, 0x08,                   //     Report Size (8)
    0x95, 0x01,                   //     Report Count (1)
    0xA1, 0x02,                   //     Collection (Logical)
    0x0A, 0x10, 0x08,             //       Usage (0x0810)
    0x0A, 0x11, 0x08,             //       Usage (0x0811)
    0x0A, 0x12, 0x08,             //       Usage (0x0812)
    0x0A, 0x13, 0x08,             //       Usage (0x0813)
    0x0A, 0x14, 0x08,             //       Usage (0x0814)
    0x0A, 0x15, 0x08,             //       Usage (0x0815)
    0x81, 0x00,                   //       Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,                         //     End Collection
    0x0A, 0xB1, 0x04,             //     Usage (0x04B1)
    0x15, 0x00,                   //     Logical Minimum (0)
    0x25, 0x01,                   //     Logical Maximum (1)
    0x75, 0x08,                   //     Report Size (8)
    0x95, 0x01,                   //     Report Count (1)
    0x55, 0x00,                   //     Unit Exponent (0)
    0x81, 0x02,                   //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x0A, 0xBD, 0x04,             //     Usage (0x04BD)
    0x15, 0x00,                   //     Logical Minimum (0)
    0x25, 0x01,                   //     Logical Maximum (1)
    0x75, 0x08,                   //     Report Size (8)
    0x95, 0x01,                   //     Report Count (1)
    0x55, 0x00,                   //     Unit Exponent (0)
    0x81, 0x02,                   //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,                         //   End Collection
    0xC0,                         // End Collection

    0x06, 0x00, 0xFF,             // Usage Page (Vendor Defined 0xFF00)
    0x09, 0x01,                   // Usage (0x01)
    0xA1, 0x01,                   // Collection (Application)
    0x85, 0x0E,                   //   Report ID (14)
    0x15, 0x00,                   //   Logical Minimum (0)
    0x25, 0xFF,                   //   Logical Maximum (-1)
    0x75, 0x08,                   //   Report Size (8)
    0x95, 0x37,                   //   Report Count (23)
    0x09, 0x01,                   //   Usage (0x01)
    0x91, 0x02,                   //   Output (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0x95, 0x37,                   //   Report Count (23)
    0x09, 0x01,                   //   Usage (0x01)
    0x81, 0x02,                   //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x95, 0x37,                   //   Report Count (23)
    0x09, 0x01,                   //   Usage (0x01)
    0xB1, 0x02,                   //   Feature (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0xC0,                         // End Collection
};
#endif

/****************************************************************************/
/* Interrupts variables block                                               */
/****************************************************************************/
short int irq_any_gpio = 0;

unsigned int ev620_int_en = 0;
module_param(ev620_int_en, uint, S_IRUGO | S_IWUSR);
MODULE_PARM_DESC(ev620_int_en, "parameter to enable or disable GPIO pin interrupt output");

/******************************************************************************/
/* EV610 I2C write                                                             */
/******************************************************************************/
#if 0
static int EV610_i2c_write(struct i2c_client *client, unsigned int addr, int len, unsigned char *data)
{
	int ret = 0;
	unsigned char *buf = 0;
	unsigned char *address;
	unsigned char addr_buf[2];
	unsigned short buf_length = 0;

	struct i2c_msg msgs[1] = { 0 };

	address = (unsigned char *)addr;

	if (addr > 0 ) {
		addr_buf[0] = (addr >> 8) & 0xFF;
		addr_buf[1] = addr & 0xFF;
		printk("%s addr buf[0]: %X, buf[1]: %X\n", __func__, addr_buf[0], addr_buf[1]); 
		address = addr_buf;

		printk("%s data: %X %d\n", __func__, *data, *data);

		buf_length = (sizeof(unsigned short int) + (sizeof(unsigned char) * len));
		printk("%s buf_length: %d\n", __func__, buf_length);

		buf = kzalloc(sizeof(unsigned char) * buf_length, GFP_KERNEL);

		memcpy(buf, address, sizeof(unsigned int));
		memcpy(buf + sizeof(unsigned short int), data, len);
//		printk("%s buf: %X, %X, %X\n", __func__, *buf, *(buf+1), *(buf+2));

		msgs[0].len = buf_length;
		msgs[0].addr = client->addr;
		msgs[0].flags = 0;
		msgs[0].buf = buf;

		ret = i2c_transfer(client->adapter, msgs, 1);
	}
	else {
	}

	if (buf)
		kfree(buf);

	return ret;
}
#endif

/******************************************************************************/
/* EV610 I2C read                                                             */ 
/******************************************************************************/
static int EV620_i2c_read(struct i2c_client *client, unsigned int addr, int len, unsigned char *data)
{
	int ret = 0;
	struct i2c_msg msgs[2] = { 0 };

	unsigned char *address;
	unsigned char addr_buf[2];
	if (addr > 0) {
		address = (unsigned char *)&addr;
//		printk("%s address: %02X%02X\n", __func__, *address, *(address + 1));

		addr_buf[0] = (addr >> 8) & 0xFF;
		addr_buf[1] = addr & 0xFF;
		address = addr_buf;
//		printk("%s addr_buf[0]: %X, addr_buf[1]: %X\n", __func__, addr_buf[0], addr_buf[1]);


		msgs[0].len = sizeof(unsigned short);
		msgs[0].addr = client->addr;
		msgs[0].flags = 0;
		msgs[0].buf = address;
//		printk("buf: %s\n", msgs[0].buf);

		msgs[1].len = len;
		msgs[1].addr = client->addr;
		msgs[1].flags = I2C_M_RD;
		msgs[1].buf = data;

		ret = i2c_transfer(client->adapter, msgs, 2);
//		printk("%s ret: %d, data: %s\n", __func__, ret, data);
	}
	else {
		msgs[0].len = len;
		msgs[0].addr = client->addr;
		msgs[0].flags = 1;
		msgs[0].buf = data;

		ret = i2c_transfer(client->adapter, msgs, 1);
	}
	
	return ret;
}

static int EV620_i2c_get_hpd_feature(struct i2c_client *client, unsigned int addr, int len, unsigned char *data)
{
//	int i = 0;
	int ret = 0;
        unsigned char *buf = 0;
	unsigned char get_feature[6] = {0x00, 0x03, 0x31, 0x02, 0x00, 0x04};
        struct i2c_msg msgs[1] = { 0 };
	
	buf = get_feature;
#if 0
	for (i=0; i<6; i++) {
//		printk("%s buf[%d]: 0x%02X\n", __func__, i, *(buf + i));
	}
#endif
	msgs[0].len = 6;
	msgs[0].addr = client->addr;
	msgs[0].flags = 0;
	msgs[0].buf = buf;
	
	ret = i2c_transfer(client->adapter, msgs, 1);
	msleep(5);

	return ret;
}

static int EV620_i2c_set_hpd_feature1(struct i2c_client *client, unsigned int addr, int len, unsigned char *data)
{
	int i = 0;
        int ret = 0;
        unsigned char *buf = 0;
	unsigned char set_feature_cmd[6] = {0x00, 0x03, 0x31, 0x03, 0x00, 0x04};
	unsigned char set_feature1[23] = {0};
#if 0
        unsigned char set_feature[31] = {0x00, 0x03, 0x31, 0x03, 0x00, 0x04, 0x19, 0x00,
                                        0x01, 0x01, 0x01, 0x01, 0x03, 0x02, 0x02, 0xC8,
                                        0x00, 0x00, 0x00, 0xC8, 0x00, 0x00, 0x00, 0x01,
                                        0x80, 0x00, 0x00, 0x00, 0x00, 0x02, 0x80};
#endif
	struct i2c_msg msgs[1] = { 0 };

	memcpy(set_feature1, set_feature_cmd, 6);
	memcpy(&set_feature1[6], data, 0xF);
#if 1
	for (i=0; i<23; i++) {
#if 0
		if (set_feature[i] != set_feature1[i])
			printk("%s set_feature[%d]: 0x%02X, set_feature[%d]: 0x%02X\n", __func__, i, set_feature[i], i, set_feature1[i]);
#else
//		printk("%s set_feature1[%d]: 0x%02X\n", __func__, i, set_feature1[i]);
#endif
	}
#endif
#if 0
        buf = set_feature;
#else
	buf = set_feature1;
#endif	
	msgs[0].len = 23;
        msgs[0].addr = client->addr;
        msgs[0].flags = 0;
        msgs[0].buf = buf;

        ret = i2c_transfer(client->adapter, msgs, 1);
	msleep(5);

        return ret;
}

static int EV620_i2c_set_hpd_feature2(struct i2c_client *client, unsigned int addr, int len, unsigned char *data)
{
//      int i = 0;
        int ret = 0;
        unsigned char *buf = 0;
        unsigned char set_feature[23] = { 0x00, 0x03, 0x31, 0x03, 0x00, 0x04, 0x0F, 0x00,
                                          0x01, 0x01, 0x01, 0x02, 0x02, 0x02, 0x02, 0xC8,
                                          0x00, 0x00, 0x00, 0xC8, 0x00, 0x00, 0x00
                                        };
        struct i2c_msg msgs[1] = { 0 };

        buf = set_feature;
#if 0
        for (i=0; i<31; i++) {
//              printk("%s buf[%d]: 0x%02X\n", __func__, i, *(buf + i));
        }
#endif
        msgs[0].len = 23;
        msgs[0].addr = client->addr;
        msgs[0].flags = 0;
        msgs[0].buf = buf;

        ret = i2c_transfer(client->adapter, msgs, 1);
	msleep(5);

        return ret;
}

static int EV620_i2c_get_acs_feature(struct i2c_client *client, unsigned int addr, int len, unsigned char *data)
{
//      int i = 0;
        int ret = 0;
        unsigned char *buf = 0;
        unsigned char get_feature[6] = {0x00, 0x03, 0x32, 0x02, 0x00, 0x04};
        struct i2c_msg msgs[1] = { 0 };

        buf = get_feature;
#if 0
        for (i=0; i<6; i++) {
//              printk("%s buf[%d]: 0x%02X\n", __func__, i, *(buf + i));
        }
#endif
        msgs[0].len = 6;
        msgs[0].addr = client->addr;
        msgs[0].flags = 0;
        msgs[0].buf = buf;

        ret = i2c_transfer(client->adapter, msgs, 1);
	msleep(5);

        return ret;
}

static int EV620_i2c_set_acs_feature1(struct i2c_client *client, unsigned int addr, int len, unsigned char *data)
{
//	int i = 0;
        int ret = 0;
        unsigned char *buf = 0;
	unsigned char set_feature_cmd[6] = {0x00, 0x03, 0x32, 0x03, 0x00, 0x04};
	unsigned char set_feature1[29] = {0};
#if 0
        unsigned char set_feature[31] = {0x00, 0x03, 0x31, 0x03, 0x00, 0x04, 0x0F, 0x00,
                                        0x01, 0x01, 0x01, 0x01, 0x03, 0x02, 0x02, 0xC8,
                                        0x00, 0x00, 0x00, 0xC8, 0x00, 0x00, 0x00, 0x01,
                                        0x80, 0x00, 0x00, 0xC8, 0x00, 0xB0, 0x04};
#endif
        struct i2c_msg msgs[1] = { 0 };

	memcpy(set_feature1, set_feature_cmd, 6);
	memcpy(&set_feature1[6], data, 0x17);

        buf = set_feature1;
#if 0
        for (i=0; i<29; i++) {
//		printk("%s buf[%d]: 0x%02X\n", __func__, i, *(buf + i));
        }
#endif
        msgs[0].len = 29;
        msgs[0].addr = client->addr;
        msgs[0].flags = 0;
        msgs[0].buf = buf;

        ret = i2c_transfer(client->adapter, msgs, 1);
	msleep(5);

        return ret;
}

static int EV620_i2c_set_acs_feature2(struct i2c_client *client, unsigned int addr, int len, unsigned char *data)
{
//	int i = 0;
        int ret = 0;
        unsigned char *buf = 0;
        unsigned char set_feature[29] = { 0x00, 0x03, 0x32, 0x03, 0x00, 0x04, 0x15, 0x00,
					  0x02, 0x02, 0x02, 0x02, 0x02, 0xE8, 0x03, 0x00,
					  0x00, 0xC8, 0x00, 0x00, 0x00, 0x88, 0x13, 0x00,
					  0x00, 0x00, 0x00, 0x64, 0x00 };
        struct i2c_msg msgs[1] = { 0 };

        buf = set_feature;
#if 0
        for (i=0; i<31; i++) {
//		printk("%s buf[%d]: 0x%02X\n", __func__, i, *(buf + i));
        }
#endif
        msgs[0].len = 29;
        msgs[0].addr = client->addr;
        msgs[0].flags = 0;
        msgs[0].buf = buf;

        ret = i2c_transfer(client->adapter, msgs, 1);
	msleep(5);

        return ret;
}

static int EV620_i2c_get_desc(struct i2c_client *client)
{
	int ret = 0;
	unsigned char *buf = 0;
	unsigned char get_desc[2] = {0x01, 0x00};
	struct i2c_msg msgs[1] = { 0 };
	
	buf = get_desc;
        
	msgs[0].len = sizeof(get_desc);
	msgs[0].addr = client->addr;
	msgs[0].flags = 0;
	msgs[0].buf = buf;

        ret = i2c_transfer(client->adapter, msgs, 1);
	
	return ret;
}

#if 0
static int EV610_i2c_get_input_report(struct i2c_client *client)
{
//	int i = 0;
	int ret = 0;
	unsigned char *buf = 0;
	unsigned char get_input[6] = {0x00, 0x03, 0x10, 0x02, 0x00, 0x04};
	struct i2c_msg msgs[1] = { 0 };

	printk("%s Enter\n", __func__);

        buf = get_input;
#if 0
        for (i=0; i<6; i++) {
//              printk("%s buf[%d]: 0x%02X\n", __func__, i, *(buf + i));
        }
#endif
        msgs[0].len = 6;
        msgs[0].addr = client->addr;
        msgs[0].flags = 0;
        msgs[0].buf = buf;

        ret = i2c_transfer(client->adapter, msgs, 1);

	return ret;
}
#endif

static void hid_ll_int(struct work_struct *work)
{
//	int i = 0;
	int ret = 0;
	int len = 0;
	int report_id = 0;
	u8 input_buf[11] = {0};
	struct ev620_hid_data *hid_data;

	hid_data = container_of(work, struct ev620_hid_data, int_work.work);

	if (ready) {
#if 0
		struct hid_report *report;

		report = hid_register_report(hid_data->hid, HID_INPUT_REPORT, 1, 1);
		if (report) {
			hid_hw_request(hid_data->hid, report, HID_REQ_GET_REPORT);
		}
#else
		ret = EV620_i2c_read(client, 0x0, 11, input_buf);
		len = input_buf[0];
		report_id = input_buf[2];

		switch (report_id) {
			case 1:
				if (len != 0) {
					memcpy(hid_data->hpd_input, &input_buf[2], sizeof(struct HPD_input_report));
					printk("%s report id: %d\n", __func__, hid_data->hpd_input->report_id);
					printk("%s sensor state: %d\n", __func__, hid_data->hpd_input->sensor_state);
					printk("%s sensor event: %d\n", __func__, hid_data->hpd_input->sensor_event);
					printk("%s human presence: %d\n", __func__, hid_data->hpd_input->human_presence);
					printk("%s human attention: %d\n", __func__, hid_data->hpd_input->human_attention);
				}
				break;
			case 2:
				if (len != 0) {
					memcpy(hid_data->als_input, &input_buf[2], sizeof(struct ALS_input_report));
					printk("%s report id: %d\n", __func__, hid_data->als_input->report_id);
					printk("%s sensor state: %d\n", __func__, hid_data->als_input->sensor_state);
					printk("%s sensor event: %d\n", __func__, hid_data->als_input->sensor_event);
					printk("%s IlluminanceValue0: 0x%X\n", __func__, hid_data->als_input->IlluminanceValue0);
					printk("%s IlluminanceValue1: 0x%X\n", __func__, hid_data->als_input->IlluminanceValue1);
					printk("%s ChromaticityX_Value0: 0x%X\n", __func__, hid_data->als_input->ChromaticityX_Value0);
					printk("%s ChromaticityX_Value1: 0x%X\n", __func__, hid_data->als_input->ChromaticityX_Value1);
					printk("%s ChromaticityY_Value0: 0x%X\n", __func__, hid_data->als_input->ChromaticityY_Value0);
					printk("%s ChromaticityY_Value1: 0x%X\n", __func__, hid_data->als_input->ChromaticityY_Value1);
				}
				break;
			default:
				printk("%s Unknown input report data: %s\n", __func__, input_buf);
				break;
		}
#endif
	}
}

/****************************************************************************/
/* IRQ handler - fired on interrupt                                         */
/****************************************************************************/
static irqreturn_t EV620_irq_handler(int irq, void *dev_id, struct pt_regs *regs) {
   	int value;
   	unsigned long flags;
 
   	// disable hard interrupts (remember them in flag 'flags')
   	local_irq_save(flags);

   	// NOTE:
   	// Anonymous Sep 17, 2013, 3:16:00 PM:
   	// You are putting printk while interupt are disabled. printk can block.
   	// It's not a good practice.
   	// 
   	// hardware.coder:
   	// http://stackoverflow.com/questions/8738951/printk-inside-an-interrupt-handler-is-it-really-that-bad

   	value = gpio_get_value(GPIO_ANY_GPIO);
   	printk(KERN_NOTICE "Interrupt [%d] for device %s was triggered %d !.\n", irq, (char *) dev_id, value);

//	gpio_set_value(GPIO_ANY_GPIO, ~value);

   	// restore hard interrupts
   	local_irq_restore(flags);

	if (ready )
		schedule_delayed_work(&hid_data->int_work, 200);

   	return IRQ_HANDLED;
}

#if 0
static int i2c_hid_alloc_buffers(struct i2c_hid *ihid, size_t report_size)
{
        /*
         * The worst case is computed from the set_report command with a
         * reportID > 15 and the maximum report length.
         */
        int cmd_len = sizeof(__le16) +  /* command register */
                      sizeof(u8) +      /* encoded report type/ID */
                      sizeof(u8) +      /* opcode */
                      sizeof(u8) +      /* optional 3rd byte report ID */
                      sizeof(__le16) +  /* data register */
                      sizeof(__le16) +  /* report data size */
                      sizeof(u8) +      /* report ID if numbered report */
                      report_size;

        ihid->inbuf = kzalloc(report_size, GFP_KERNEL);
        ihid->rawbuf = kzalloc(report_size, GFP_KERNEL);
        ihid->cmdbuf = kzalloc(cmd_len, GFP_KERNEL);

        if (!ihid->inbuf || !ihid->rawbuf || !ihid->cmdbuf) {
                i2c_hid_free_buffers(ihid);
                return -ENOMEM;
        }

        ihid->bufsize = report_size;

        return 0;
}
#endif

static int EV620_remove(struct i2c_client *client)
{
	printk("%s Enter\n", __func__);
	
	return 0;
}

static const struct of_device_id ev620_of_match[] = {
        { .compatible = "EgisVision,EV620" },
        {},
};
//MODULE_DEVICE_TABLE(of, ev610_of_match);

static const struct i2c_device_id EV620_idtable[] = {
      { "EV620", 0},
      { },
};
MODULE_DEVICE_TABLE(i2c, EV620_idtable);

static const struct i2c_board_info EV620_i2c_board_info = {
        I2C_BOARD_INFO("EV620", 0x48)
};

/**
 * parse_als_descriptor - Parse the HID descriptor for the ambient light sensor.
 * @hid:        HID device
 *
 * This function gets called during call to hid_add_device().
 *
 * Returns 0 on success and non-zero on errors.
 */
int parse_hpd_descriptor(struct hid_device *hid)
{
        return hid_parse_report(hid, report_descriptor,
                                sizeof(report_descriptor));
}

void get_hpd_descriptor(struct work_struct *work)
{
	int i = 0;
	int ret = 0;
	int len = 0;
	u8 hpd_feature_buf[17] = {0};
	u8 als_feature_buf[23] = {0};
	struct ev620_hid_data *hid_data;

	hid_data = container_of(work, struct ev620_hid_data, hdesc_work.work);

	printk("%s enter\n", __func__);

	if (be16_to_cpu(hid_data->hdesc->wVendorID) != 0x00) {
		printk("%s test hdesc\n", __func__);
		kfree(hid_data->hdesc);
#if 1
		/*** HPD ***/
		ret = EV620_i2c_get_hpd_feature(client, 0, 6, NULL);
		ret = EV620_i2c_read(client, 0x0, 17, hpd_feature_buf);
		len = hpd_feature_buf[0] + 2;
		printk("%s len: %d\n", __func__, len);
		for (i=0; i<len; i++) {
			printk("%s hpd feature[%d]: %X\n", __func__, i, hpd_feature_buf[i]);
		}

		ret = EV620_i2c_set_hpd_feature1(client, 0, 0, hpd_feature_buf);
		ret = EV620_i2c_get_hpd_feature(client, 0, 6, NULL);
		ret = EV620_i2c_read(client, 0x0, 17, hpd_feature_buf);
#if 0
        	ret = EV620_i2c_set_hpd_feature2(client, 0, 0, NULL);
		ret = EV620_i2c_get_hpd_feature(client, 0, 6, NULL);
		ret = EV620_i2c_read(client, 0x0, 17, feature_buf);
#endif
		msleep(5);

		/*** ALS/ACS ***/
		ret = EV620_i2c_get_acs_feature(client, 0, 6, NULL);
		ret = EV620_i2c_read(client, 0x0, 23, als_feature_buf);
		len = als_feature_buf[0] + 2;
		printk("%s len: %d\n", __func__, len);
		for (i=0; i<len; i++) {
			printk("%s acs feature[%d]: %X\n", __func__, i, als_feature_buf[i]);
		}

		ret = EV620_i2c_set_acs_feature1(client, 0, 0, als_feature_buf);
		ret = EV620_i2c_get_acs_feature(client, 0, 6, NULL);
		ret = EV620_i2c_read(client, 0x0, 23, als_feature_buf);

	  	msleep(5);

		ret = EV620_i2c_set_hpd_feature2(client, 0, 0, NULL);	
		ret = EV620_i2c_set_acs_feature2(client, 0, 0, NULL);
#if 0
		ret = EV620_i2c_get_acs_feature(client, 0, 6, NULL);
		ret = EV620_i2c_read(client, 0x0, 23, feature_buf);
#endif
#else
		u8 dummy[2] = {0};

                /*** HPD ***/
                ret = EV620_i2c_get_hpd_feature(client, 0, 6, NULL);
                ret = EV620_i2c_read(client, 0x0, 17, hpd_feature_buf);
                len = hpd_feature_buf[0] + 2;
                printk("%s len: %d\n", __func__, len);
                for (i=0; i<len; i++) {
                        printk("%s hpd feature[%d]: %X\n", __func__, i, hpd_feature_buf[i]);
                }
//              printk("%s get_feature %d\n", __func__, j);

                ret = EV620_i2c_set_hpd_feature1(client, 0, 0, hpd_feature_buf);
                ret = EV620_i2c_get_hpd_feature(client, 0, 6, NULL);
                ret = EV620_i2c_read(client, 0x0, 17, hpd_feature_buf);
#if 1
                ret = EV620_i2c_set_hpd_feature2(client, 0, 0, NULL);
		ret = EV620_i2c_read(client, 0, 2, dummy);
                ret = EV620_i2c_get_hpd_feature(client, 0, 6, NULL);
                ret = EV620_i2c_read(client, 0x0, 17, hpd_feature_buf);
#endif
                /*** ALS/ACS ***/
		ret = EV620_i2c_read(client, 0, 2, dummy);
                ret = EV620_i2c_get_acs_feature(client, 0, 6, NULL);
                ret = EV620_i2c_read(client, 0x0, 23, als_feature_buf);
                len = als_feature_buf[0] + 2;
                printk("%s len: %d\n", __func__, len);
                for (i=0; i<len; i++) {
                        printk("%s acs feature[%d]: %X\n", __func__, i, als_feature_buf[i]);
                }

                ret = EV620_i2c_set_acs_feature1(client, 0, 0, als_feature_buf);
		ret = EV620_i2c_read(client, 0, 2, dummy);
                ret = EV620_i2c_get_acs_feature(client, 0, 6, NULL);
                ret = EV620_i2c_read(client, 0x0, 23, als_feature_buf);

                ret = EV620_i2c_set_acs_feature2(client, 0, 0, NULL);
		ret = EV620_i2c_read(client, 0, 2, dummy);
                ret = EV620_i2c_get_acs_feature(client, 0, 6, NULL);
                ret = EV620_i2c_read(client, 0x0, 23, als_feature_buf);

#endif
		ready = 1;

		ret = delayed_work_pending(&hid_data->hdesc_work);
		printk("%s work ret: %d\n", __func__, ret);
		ret = cancel_delayed_work_sync(&hid_data->hdesc_work);
		printk("%s cancel ret: %d\n", __func__, ret);
//		flush_scheduled_work();
	}
}

/**
 * hid_ll_poll - Updates the input report for a HID device.
 * @work:       Delayed work
 *
 * Polls input reports from the respective HID devices and submits
 * them by invoking hid_hw_request() from hid.h.
 */
#if 0
static void hid_ll_poll(struct work_struct *work)
{
	struct ev610_hid_data *hid_data;
	int i = 0;
	int ret = 0;
	int len = 0;
	u8 input_buf[9] = {0};
//	struct hid_report *report;

	printk("%s enter\n", __func__);

	hid_data = container_of(work, struct ev610_hid_data, hpd_work.work);
#if 0
	report = hid_register_report(hid_data->hid, HID_INPUT_REPORT, 1, 1);
	if (report) {
		hid_hw_request(hid_data->hid, report, HID_REQ_GET_REPORT);
	}
#else
	ret = EV610_i2c_read(client, 0x0, 9, input_buf);
	len = input_buf[0];
//	printk("%s len: %d\n", __func__, len);

	if (len == 9) {
		for (i=0; i<9; i++) {
//			printk("%s read[%d]: %X\n", __func__, i, input_buf[i]);
		}
		
		memcpy(hid_data->input, &input_buf[2], sizeof(struct input_report));
		printk("%s report id: %d\n", __func__, hid_data->input->report_id);
		printk("%s sensor state: %d\n", __func__, hid_data->input->sensor_state);
		printk("%s sensor event: %d\n", __func__, hid_data->input->sensor_event);
		printk("%s human presence: %d\n", __func__, hid_data->input->human_presence);
		printk("%s human attention: %d\n", __func__, hid_data->input->human_attention);
		printk("%s proximity range0: %02X\n", __func__, hid_data->input->proximity_range0);
		printk("%s proximity range1: %02X\n", __func__, hid_data->input->proximity_range1);
	}
#endif
	schedule_delayed_work(&hid_data->hpd_work, 250);
}
#endif

/**
 * hid_ll_parse - Callback to parse HID descriptor.
 * @hid:        HID device
 *
 * This function gets called during call to hid_add_device
 *
 * Return: 0 on success and non zero on error.
 */
static int hid_ll_parse(struct hid_device *hid)
{
	int ret = 0;

	printk("%s enter, name: %s, phys: %s, uniq: %s\n", __func__, hid->name, hid->phys, hid->uniq);

	ret = parse_hpd_descriptor(hid);

	return ret;
}

/**
 * hid_ll_start - Starts the HID device.
 * @hid:        HID device
 *
 * Allocates DMA memory on the PCI device.
 * Returns 0 on success and non-zero on errors.
 */
static int hid_ll_start(struct hid_device *hid)
{
	int ret = 0;

	struct ev620_hid_data *hid_data = hid->driver_data;

	printk("%s enter\n", __func__);

//	hid_data->input = kzalloc(sizeof(struct input_report), GFP_KERNEL);

//	INIT_DELAYED_WORK(&hid_data->hpd_work, hid_ll_poll);

	INIT_DELAYED_WORK(&hid_data->int_work, hid_ll_int);

	return ret;
}

/**
 * hid_ll_stop - Stops the HID device.
 * @hid:        HID device
 *
 * Frees the DMA memory on the PCI device.
 */
static void hid_ll_stop(struct hid_device *hid)
{
//	struct ev610_hid_data *hid_data = hid->driver_data;

	printk("%s enter\n", __func__);

//	if (hid_data->input != NULL)
//		kfree(hid_data->input);

//	if (hid_data->feature != NULL)
//		kfree(hid_data->feature);

//	cancel_delayed_work_sync(&hid_data->hpd_work);

//	if (ready)	
//		cancel_delayed_work_sync(&hid_data->int_work);
}

/**
 * hid_ll_open - Opens the HID device.
 * @hid:        HID device
 *
 * Starts the corresponding sensor via the PCI driver
 * and schedules report polling.
 *
 * Return 0 on success and 1 on errors.
 */
static int hid_ll_open(struct hid_device *hid)
{
	int ret = 0;
//	struct ev610_hid_data *hid_data = hid->driver_data;

	printk("%s enter\n", __func__);

//	hid_data->input = kzalloc(sizeof(struct input_report), GFP_KERNEL);

//	schedule_delayed_work(&hid_data->hpd_work, 250);

	return ret;
}

/**
 * hid_ll_close - Closes the HID device.
 * @hid:        HID device
 *
 * Stops report polling and the corresponding sensor via the PCI driver.
 */
static void hid_ll_close(struct hid_device *hid)
{
//	struct ev610_hid_data *hid_data = hid->driver_data;

	printk("%s enter\n", __func__);

//	kfree(hid_data->input);

//	cancel_delayed_work_sync(&hid_data->hpd_work);
}

/**
 * hid_ll_raw_request - Handles HID requests.
 * @hid:        HID device
 * @reportnum:  HID report ID
 * @buf:        Write buffer for HID data
 * @len:        Size of the write buffer
 * @rtype:      Report type
 * @reqtype:    Request type
 *
 * Delegates to the reporting functions
 * defined in amd-sfh-hid-descriptor.h.
 */
static int hid_ll_raw_request(struct hid_device *hid, unsigned char reportnum, u8 *buf,
                       size_t len, unsigned char rtype, int reqtype)
{
	int i = 0;
	int ret = 0;
	int length = 0;
//	unsigned char feature[17];
	unsigned char report_desc[768];

	struct i2c_hid_desc *hdesc;	
	struct ev620_hid_data *hid_data = hid->driver_data;

	printk("%s enter rtype: %d, reqtype: %d, len: %d\n", __func__, rtype, reqtype, len);

	switch (rtype) {
		case HID_FEATURE_REPORT:
			printk("%s Feature report enter\n", __func__);
			if (reqtype == HID_REQ_GET_REPORT) {
				printk("%s GET_FEATURE reqtype: %d\n", __func__, reqtype);
#if 0
				ret = EV620_i2c_get_hpd_feature(client, 0, len, NULL);
				ret = EV620_i2c_read(client, 0x0, 17, feature);
				for (i=0; i<17; i++) {
//					printk("%s read[%d]: %X\n", __func__, i, feature[i]);
				}
				memcpy(buf, feature, 17);
#endif
			}
			else if (reqtype == HID_REQ_SET_REPORT) {
				printk("%s SET_FEATURE reqtype: %d\n", __func__, reqtype);
#if 0
				for (i=0; i<len; i++) {
					printk("%s buf[%d]: 0x%X\n", __func__, i, *(buf + i));
				}
#endif
//				ret = EV620_i2c_set_hpd_feature1(client, 0, len, buf);
			}
			else {
				printk("%s Error FEATURE REPORT\n", __func__);
			}
		break;
		case HID_INPUT_REPORT:
			printk("%s Input report enter, reportnum: %d\n", __func__, reportnum);
			ret = EV620_i2c_read(client, 0, 0x1E, buf);
			length = *(buf + 0);
			printk("%s INPUT_REPORT i2c read length: %d (%X)\n", __func__, length, length);
			if ((reportnum == 1) && (length == 0x1E)) {
#if 1
//				ret = EV620_i2c_read(client, 0, length, buf);
				for (i=0; i<length; i++) {
//					printk("%s read[%d]: %X\n", __func__, i, *(buf + i));
				}
#endif
				hdesc = (struct i2c_hid_desc *)buf;
				memcpy(hid_data->hdesc, hdesc, sizeof(struct i2c_hid_desc));
				printk("%s hdesc wHIDDescLength: %X, wVendorID: %X\n", __func__, hid_data->hdesc->wHIDDescLength, be16_to_cpu(hid_data->hdesc->wVendorID));
				printk("%s hdesc wReportDescLength: %02X, wReportDescRegister: %02X\n", __func__, 
						hid_data->hdesc->wReportDescLength, be16_to_cpu(hid_data->hdesc->wReportDescRegister));
#if 1
				if (be16_to_cpu(hid_data->hdesc->wVendorID) == 0x36EF) {
					msleep(100);
					hid_data->hdesc->wReportDescLength = 722;
					ret = EV620_i2c_read(client, be16_to_cpu(hid_data->hdesc->wReportDescRegister), hid_data->hdesc->wReportDescLength, report_desc);
					for (i=0; i<hid_data->hdesc->wReportDescLength; i++) {
//						printk("[%02X]", report_desc[i]);
					}
					printk("\n");
					schedule_delayed_work(&hid_data->hdesc_work, 500);
				}
#endif
			}
			else {
				for (i=0; i<length; i++) {
					printk("%s INPUT REPORT read[%d]: %X\n", __func__, i, *(buf + i));
				}
			}
		break;
		case HID_OUTPUT_REPORT:
			printk("%s Output report rtype: %d, reportnum: %d\n", __func__, rtype, reportnum);
			ret = EV620_i2c_read(client, 0, len, buf);
			length = *(buf + 0);
			printk("%s OUTPUT_REPORT i2c read length: %d\n", __func__, length);
			for (i=0; i<length; i++) {
				printk("%s read[%d]: %X\n", __func__, i, *(buf + i));
			}
		break;
		default:
			ret = EINVAL;
		break;
	}

	return ret;
}

struct hid_ll_driver ev620_hid_ll_driver = {
        .parse  =       hid_ll_parse,
        .start  =       hid_ll_start,
        .stop   =       hid_ll_stop,
        .open   =       hid_ll_open,
        .close  =       hid_ll_close,
        .raw_request  = hid_ll_raw_request,
};

static int EV620_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
//	int i = 0;
        int ret = 0;
	int recv = 0;
//	int check = 0;
//	char int_en = 0;
//	struct i2c_timings *t = kzalloc(sizeof(struct i2c_timings), GFP_KERNEL);

//	struct ev610_hid_data *hid_data;

	hid_data = devm_kzalloc(&client->dev, sizeof(*hid_data), GFP_KERNEL);
	
	hid_data->hdesc = kzalloc(sizeof(struct i2c_hid_desc), GFP_KERNEL);
	hid_data->hpd_input = kzalloc(sizeof(struct HPD_input_report), GFP_KERNEL);
	hid_data->als_input = kzalloc(sizeof(struct ALS_input_report), GFP_KERNEL);
	hid_data->feature = kzalloc(sizeof(struct feature_report), GFP_KERNEL);

	if (hid_data->feature != NULL) {
//		memcpy(hid_data->feature, &ev610_init_feature, sizeof(struct feature_report));
//		printk("%s feature report_id: %d, power_state: %d\n", __func__, hid_data->feature->report_id, hid_data->feature->power_state);
	}

	printk("%s Client name: %s, Addr: 0x%X, Adapter name: %s\n", __func__, client->name, client->addr, client->adapter->name);
	printk("%s init_irq: %d, irq: %d\n", __func__, client->init_irq, client->irq);
#if 0
	check = i2c_check_functionality(client->adapter, I2C_FUNC_I2C /*| I2C_FUNC_NOSTART | I2C_FUNC_SMBUS_EMUL*/);
	printk("%s check: %d\n", __func__, check);

	check = i2c_get_functionality(client->adapter);
	printk("%s get check: %X\n", __func__, check);
        
	i2c_parse_fw_timings(&client->dev, t, true);
	printk("%s bus_freq_hz: %u, scl_rise_ns: %u\n", __func__, t->bus_freq_hz, t->scl_rise_ns);
#endif

	client->irq = irq_any_gpio;

	if (!client->irq) {
                dev_err(&client->dev,
                        "HID over i2c has not been provided an Int IRQ\n");
                return -EINVAL;
        }

        if (client->irq < 0) {
                if (client->irq != -EPROBE_DEFER)
                        dev_err(&client->dev,
                                "HID over i2c doesn't have a valid IRQ\n");
                return client->irq;
        }
#if 1
	hid_data->ihid = devm_kzalloc(&client->dev, sizeof(struct i2c_hid *), GFP_KERNEL);
	if (!hid_data->ihid)
		return -ENOMEM;

//	i2c_set_clientdata(client, hid_data->ihid);
//	hid_data->ihid->client = client;
#if 0
	ret = i2c_hid_alloc_buffers(ihid, HID_MIN_BUFFER_SIZE);
	if (ret < 0) {
		i2c_hid_free_buffers(ihid);
		return ret;
	}

	ret = i2c_hid_fetch_hid_descriptor(ihid);
	if (ret < 0) {
		i2c_hid_free_buffers(ihid);
		return ret;
	}
	else {
//		devm_kfree(&client->dev, ihid);
	}
#endif
#endif
#if 1
	hid = hid_allocate_device();
        if (IS_ERR(hid)) {
		printk("%s hid allocate fail\n", __func__);
	}
	else {
		hid->bus = BUS_I2C;
        	hid->group = HID_GROUP_SENSOR_HUB;
//		hid->group = HID_GROUP_ANY;
        	hid->vendor = 0x36EF;
        	hid->product = 0x0620;
        	hid->version = 0x0100;
        	hid->type = HID_TYPE_OTHER;
        	hid->ll_driver = &ev620_hid_ll_driver;
		hid->driver_data = hid_data;

		recv = strscpy(hid->phys, HID_PHY_DEV, sizeof(hid->phys));
		recv = strscpy(hid->name, GPIO_ANY_GPIO_DESC, sizeof(hid->name));
	}

	recv = hid_add_device(hid);
        if (recv) {
                hid_err(hid, "Failed to add HID device: %d\n", recv);
        }
	else {
		hid_data->hid = hid;
		INIT_DELAYED_WORK(&hid_data->hdesc_work, get_hpd_descriptor);
		
		recv = EV620_i2c_get_desc(client);
		msleep(250);

		hid_data->report = hid_register_report(hid_data->hid, HID_INPUT_REPORT, 1, 1);
		if (hid_data->report) {
			hid_hw_request(hid_data->hid, hid_data->report, HID_REQ_GET_REPORT);
		}
		
		schedule_delayed_work(&hid_data->hdesc_work, 500);
	
		i2c_set_clientdata(client, hid_data->ihid);
	}
#endif
#if 0
	if (t != NULL)
		kfree(t);
#endif
	return ret;
}

static struct i2c_driver EV620_i2c_driver = {
	.driver = {
		.name = "EV620",
		.owner = THIS_MODULE,
		.of_match_table = of_match_ptr(ev620_of_match),
	},

	.probe = EV620_probe,
	.remove = EV620_remove,
	.id_table = EV620_idtable,
};

/****************************************************************************/
/* This function configures interrupts.                                     */
/****************************************************************************/
int EV620_int_config(void) {
	int ret = 0;
#if 0
	EV610_i2c_adapter = i2c_get_adapter(1);
	client = i2c_new_client_device(EV610_i2c_adapter, &EV610_i2c_board_info);
	ret = i2c_add_driver(&EV610_i2c_driver);
#endif
//	client = kzalloc(sizeof(struct i2c_client), GFP_KERNEL);
#if 1
   	if (gpio_request(GPIO_ANY_GPIO, GPIO_ANY_GPIO_DESC)) {
      		printk("GPIO request faiure: %s\n", GPIO_ANY_GPIO_DESC);
      		return -EIO;
   	}

   	if (gpio_direction_input(GPIO_ANY_GPIO) != 0) {
      		printk("GPIO %s Set Input failed\n", GPIO_ANY_GPIO_DESC);
      		gpio_free(GPIO_ANY_GPIO);
      		return -EIO;
   	}

   	if ( (irq_any_gpio = gpio_to_irq(GPIO_ANY_GPIO)) < 0 ) {
      		printk("GPIO to IRQ mapping faiure %s\n", GPIO_ANY_GPIO_DESC);
      		return -EIO;
   	}

   	printk(KERN_NOTICE "Mapped int %d\n", irq_any_gpio);

   	if (request_irq(irq_any_gpio,
                   	(irq_handler_t ) EV620_irq_handler,
                   	IRQF_TRIGGER_RISING /*| IRQF_TRIGGER_FALLING*/,
                   	GPIO_ANY_GPIO_DESC,
                   	GPIO_ANY_GPIO_DEVICE_DESC)) {
      		printk("Irq Request failure\n");
      		return -EIO;
   	}

	EV620_i2c_adapter = i2c_get_adapter(1);
	
	client = i2c_new_client_device(EV620_i2c_adapter, &EV620_i2c_board_info);

	ret = i2c_add_driver(&EV620_i2c_driver);

#endif
   	return ret;
}


/****************************************************************************/
/* This function releases interrupts.                                       */
/****************************************************************************/
void EV620_int_release(void)
{
	cancel_delayed_work_sync(&hid_data->int_work);

	free_irq(irq_any_gpio, GPIO_ANY_GPIO_DEVICE_DESC);
   	gpio_free(GPIO_ANY_GPIO);

	kfree(hid_data->hpd_input);
	kfree(hid_data->als_input);
	kfree(hid_data->feature);

	devm_kfree(&client->dev, hid->driver_data);

	hid_destroy_device(hid);

   	i2c_unregister_device(client);
   	i2c_put_adapter(EV620_i2c_adapter);
   	i2c_del_driver(&EV620_i2c_driver);

//	devm_kfree(&client->dev, hid->driver_data);

//	hid_destroy_device(hid);

	return;
}


/****************************************************************************/
/* Module init / cleanup block.                                             */
/****************************************************************************/
int EV620_init(void) 
{
	int ret = 0;

	printk(KERN_NOTICE "Hello !\n");
	
	ret = EV620_int_config();

	return ret;
}

void EV620_cleanup(void)
{
   	printk(KERN_NOTICE "Goodbye\n");
   
   	EV620_int_release();

   	return;
}

module_init(EV620_init);
module_exit(EV620_cleanup);

/****************************************************************************/
/* Module licensing/description block.                                      */
/****************************************************************************/
MODULE_LICENSE("GPL");
MODULE_AUTHOR(DRIVER_AUTHOR);
MODULE_DESCRIPTION(DRIVER_DESC);
