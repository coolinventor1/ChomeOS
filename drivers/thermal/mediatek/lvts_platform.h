#ifndef __LVTS_PLATFORM_H__
#define __LVTS_PLATFORM_H__
/*==================================================
 * MT6779
 *==================================================
 */
#define MT6779_NUM_LVTS (4)
#define MT6779_DEFAULT_EFUSE_GOLDEN_TEMP	(50)
#define MT6779_DEFAULT_EFUSE_COUNT		(350000)
#define MT6779_DEFAULT_EFUSE_COUNT_RC		(350000)

enum mt6779_lvts_sensor_enum {
	MT6779_TS1_0 = 0,
	MT6779_TS1_1,
	MT6779_TS2_0,
	MT6779_TS2_1,
	MT6779_TS2_2,
	MT6779_TS3_0,
	MT6779_TS3_1,
	MT6779_TS4_0,
	MT6779_TS4_1,
	MT6779_TS9_0,
	MT6779_NUM_TS
};
struct mt6779_sensor_calibration_data {
	int use_fake_efuse;	/* 1: Use fake efuse, 0: Use real efuse */
	unsigned int golden_temp;
	unsigned int count[MT6779_NUM_TS];
	unsigned int count_rc[MT6779_NUM_TS];
	unsigned int count_rc_now[MT6779_NUM_TS];
};
/*==================================================
 * MT6785
 *==================================================
 */
#define MT6785_NUM_LVTS (4)
#define MT6785_DEFAULT_EFUSE_GOLDEN_TEMP	(50)
#define MT6785_DEFAULT_EFUSE_COUNT_R		(19000)
#define MT6785_DEFAULT_EFUSE_COUNT_RC		(5350)

enum mt6785_lvts_sensor_enum {
	MT6785_TS1_0 = 0,
	MT6785_TS1_1,
	MT6785_TS2_0,
	MT6785_TS2_1,
	MT6785_TS2_2,
	MT6785_TS3_0,
	MT6785_TS3_1,
	MT6785_TS4_0,
	/* There is no LVTS4_1 in MT6785 compared with MT6779 */
	/* LVTS9_0 always has no temperature data because
	 * there is no HW route to it
	 */
	MT6785_TS9_0,
	MT6785_NUM_TS
};
struct mt6785_sensor_calibration_data {
	int use_fake_efuse;	/* 1: Use fake efuse, 0: Use real efuse */
	unsigned int golden_temp;
	unsigned int count_r[MT6785_NUM_TS];
	unsigned int count_rc[MT6785_NUM_TS];
	unsigned int count_rc_now[MT6785_NUM_TS];
};
#endif /* __LVTS_PLATFORM_H__ */
