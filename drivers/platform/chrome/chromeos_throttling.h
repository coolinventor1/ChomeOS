#ifndef _CHROMEOS_THROTTLING_H_
#define _CHROMEOS_THROTTLING_H_

struct chromeos_throttling {
	struct device *dev;
	struct device *hwmon_dev;
	struct thermal_zone_device *tz;
	int cur_level;
	int prev_level;
	int temp_offset;
};

int chromeos_throttling_init(struct chromeos_throttling *ct);
void chromeos_throttling_set_level(struct chromeos_throttling *ct, int level);

#endif /* _CHROMEOS_THROTTLING_H_ */
