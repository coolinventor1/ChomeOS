#ifndef LUCID_SPI_H_
#define LUCID_SPI_H_

#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <stdint.h>
#endif

/*******************************************************************
 * IOCTLs
 ******************************************************************/
struct lucid_spi_boot_params {
  int fd;
};

#define LUCID_SPI_TEST_RW _IO('L', 0)
#define LUCID_SPI_BOOT _IOW('L', 1, struct lucid_spi_boot_params)
#define LUCID_SPI_BOOT_FACTORY_TEST _IOW('L', 2, struct lucid_spi_boot_params)
#define LUCID_SPI_FORCE_SPI_READ _IO('L', 3)

/*******************************************************************
 * MMAP
 ******************************************************************/
// Using a double-buffered system so the GPU can read the entire buffer once
// and know there is valid data in at least 1 buffer  Each prediction time
// gets its own double buffer indicator so they can be individually updated
// by either the hex or by the myriad (sent in another packet).
// Data is still fenced by the timestamp so the applications can ensure that
// two updates do not occur during the read time.  GPU should use atomic copy.

struct lucid_sensor_hub_quat {
	uint64_t q[4];  // These are actually doubles.
} __attribute__((packed));

struct lucid_sensor_hub_vec3 {
	uint64_t v[3];  // These are actually doubles.
} __attribute__((packed));

struct lucid_sensor_hub_raw_sample {
	uint64_t timestamp;
	uint32_t x;  // These are actually floats, but are treated as
	uint32_t y;  // generic 32-bit data.
	uint32_t z;
	int error_code;
	uint64_t timestamp_end;
} __attribute__((packed));

struct lucid_sensor_hub_pose_sample {
	uint64_t timestamp;
	struct lucid_sensor_hub_quat rotation;
	struct lucid_sensor_hub_vec3 velocity;
	int error_code;
	uint64_t timestamp_end;
} __attribute__((packed));

struct lucid_sensor_hub_raw_double_buffer {
	int valid_buffer_num;
	struct lucid_sensor_hub_raw_sample buffer[2];
} __attribute__((packed));

struct lucid_sensor_hub_pose_double_buffer {
	int valid_buffer_num;
	struct lucid_sensor_hub_pose_sample pose[2];
} __attribute__((packed));

#define LUCID_SENSOR_HUB_MAX_PREDICTIONS 40
struct lucid_sensor_hub_mmap_memory {
	struct lucid_sensor_hub_raw_double_buffer accel;
	struct lucid_sensor_hub_raw_double_buffer gyro;
	struct lucid_sensor_hub_pose_double_buffer
			pose[LUCID_SENSOR_HUB_MAX_PREDICTIONS];
} __attribute__((packed));

struct lucid_sensor_hub_mmap_info {
	int num_preductions;
	int preduction_ns[LUCID_SENSOR_HUB_MAX_PREDICTIONS];
};

struct lucid_sensor_hub_read_single {
	uint64_t timestamp;
	uint32_t x;  // These are actually floats, but are treated as
	uint32_t y;  // generic 32-bit data.
	uint32_t z;
} __attribute__((packed));

struct lucid_sensor_hub_read_format {
	struct lucid_sensor_hub_read_single accel;
	struct lucid_sensor_hub_read_single gyro;
} __attribute__((packed));



#endif
