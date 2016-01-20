#include <asm/uaccess.h>
#include <linux/cdev.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/dma-mapping.h>
#include <linux/file.h>
#include <linux/firmware.h>
#include <linux/fs.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of_gpio.h>
#include <linux/platform_device.h>
#include <linux/poll.h>
#include <linux/spi/spi.h>
#include <linux/vmalloc.h>
#include <linux/wait.h>
#include <linux/workqueue.h>

#include <linux/spi/spi-lucid.h>

// TODO(cecille): Add a new device / read / poll / mmap function for feature
// data, along with a separate wait queue and buffer.

#define DEBUG 0
//#define DEBUG_PACKET_STATS

// Theoretical max from Myriad 2 Datasheet boot table (section 2.2) is 10.5 MHz.
// Because the host SPI can only use a discrete set of clock rates, setting
// the speed to 10.5 MHz actually causes the rate to be set to 9.6 MHz.
// Unforuntaely, it looks like this is actually too fast for boot, so the next
// fastest rate (4.8 MHz) is used.
#define LUCID_SPI_BOOT_FREQ 4800000
#define LUCID_SPI_RUN_FREQ  19200000
#define LUCID_SPI_TEST_FREQ  2400000

// Load different FW for factory test
// Factory test FW sends boot ack then a report.
// Regular FW sends boot ack then packetized data.
#define LUCID_SPI_FW_FILE_R0_FACTORY "Lucid_sensor_hub_R0_test.mvcmd"
#define LUCID_SPI_FW_FILE_R1_FACTORY "Lucid_sensor_hub_R1_test.mvcmd"
#define LUCID_SPI_FW_FILE_R0 "Lucid_sensor_hub_R0.mvcmd"
#define LUCID_SPI_FW_FILE_R1 "Lucid_sensor_hub_R1.mvcmd"

#define lucid_spi_err(fmt, arg...) \
	printk(KERN_ERR "Lucid SPI: " fmt "\n", ## arg)
#define lucid_spi_warn(fmt, arg...) \
	printk(KERN_WARNING "Lucid SPI: " fmt "\n", ## arg)
#define lucid_spi_info(fmt, arg...) \
	printk(KERN_INFO "Lucid SPI: " fmt "\n", ## arg)
#define lucid_spi_debug(fmt, arg...) \
	do { \
		if (DEBUG) printk(KERN_INFO "Lucid SPI: " fmt "\n", ## arg); \
	} while (0)

// Major number for spidev (Documentation/spi/spidev.txt).
#define LUCID_SPI_MAJOR 153

#define LUCID_SPI_MAX_BUFFER_SIZE 1024
#define LUCID_SPI_PACKET_SIZE 196
#define LUCID_SPI_PACKET_START_CODE 0xDEADBEEF

enum lucid_spi_packet_type {
	LUCID_SPI_PACKET_TYPE_LEFT_FEATURE,
	LUCID_SPI_PACKET_TYPE_RIGHT_FEATURE,
	LUCID_SPI_PACKET_TYPE_IMU_DATA,
	LUCID_SPI_PACKET_TYPE_FRAME_TIME,
};

struct lucid_spi_packet_header {
	uint8_t packet_type;
	uint8_t count;
	uint16_t checksum;
} __attribute__((packed));

struct lucid_spi_generic_packet {
	struct lucid_spi_packet_header header;
	uint8_t data[188];
} __attribute__((packed));

struct lucid_spi_packet_imu_xyz {
	uint32_t x;
	uint32_t y;
	uint32_t z;
} __attribute__((packed));

struct lucid_spi_imu_packet {
  struct lucid_spi_packet_header header;
	struct lucid_spi_packet_imu_xyz accel_data;
	struct lucid_spi_packet_imu_xyz gyro_data;
	uint64_t accel_timestamp;
	uint64_t gyro_timestamp;
} __attribute__((packed));

struct lucid_spi_data_ready_queues {
	wait_queue_head_t read;		// Signals read ready.
	wait_queue_head_t poll;		// Signals poll ready.
	volatile bool data_ready;	// Data available and unread.
};

struct lucid_spi {
	struct spi_device *spi_dev;	// Spi device from base driver.
	struct cdev cdev;		// Char device for /dev user access.
	dev_t devt;			// Device number for cdev.
	struct device *dev;		// Device created from cdev.
	struct class *dev_class;	// Device class for cdev.
	struct pinctrl *pinctrl;	// Used to change pin states.
	int reset_gpio_num;		// GPIO line used for reset (from dts).
	int irq_gpio_num;		// GPIO line number for IRQ (from dts).
	int board_id_gpio_num[2];	// GPIO line number for board ID.
	int irq_out_gpio_num;		// GPIO line used to interrupt Myriad.
	int irq;			// IRQ number from irq_gpio_num.
	volatile bool boot_mode;	// Next IRQ signals boot completion.
	struct workqueue_struct *work_queue;  // Used to schedule bottom halfs.
	struct work_struct work;	// Used for bottom half of IRQ.
					// (data transfer over SPI).
	int board_rev;			// Read from board_id GPIOs.
	struct lucid_spi_data_ready_queues imu_ready;  // IMU data available.
	uint8_t buffer[LUCID_SPI_MAX_BUFFER_SIZE];  // Space for SPI data.
	wait_queue_head_t boot_ack;	// Signals boot ack has been received.
	struct lucid_sensor_hub_mmap_memory imu_data;  // MMAPable area.
	char *char_buffer;		// Points at buffer.
	bool factory_test;		// If true, loads different FW, expects
					// test results rather than packets.
	struct mutex imu_lock;		// Read/IRQ lock on imu buffer.
#ifdef DEBUG_PACKET_STATS
	struct timespec packet_stats_time;	// Last time stats were logged.
	int packet_stats_count;		// Number of packets since last log.
#endif
};

/**
 * lucid_spi_write_to_spi() -write <len> bytes of data over spi from <buffer>.
 * @spi_dev:		Master spi_device structure from base spi driver.
 * @buffer:		Data to write over SPI.
 * @len:		Number of bytes to write.
 * @speed_hz:		Transfer speed in Hz.
 *
 * Return:		Linux error code.
 */
static int lucid_spi_write_to_spi(struct spi_device *spi_dev,
				  const void* buffer, size_t len,
				  unsigned int speed_hz)
{
	struct spi_transfer t = {
		.tx_buf = (void *)buffer,
		.len = len,
		.speed_hz = speed_hz,
		.bits_per_word = spi_dev->bits_per_word,
	};
	struct spi_message m;
	spi_message_init(&m);
	spi_message_add_tail(&t, &m);
	return spi_sync(spi_dev, &m);
}

/**
 * lucid_spi_read_from_spi()-read <len> bytes of data over spi into <buffer>.
 * @spi_dev:		Master spi_device structure from base spi driver.
 * @buffer:		Pre-allocated kernel memory buffer of at least <len>.
 * @len:		Number of bytes to read.
 * @speed_hz:		Transfer speed in Hz.
 *
 * Return:		Linux error code.
 */
static int lucid_spi_read_from_spi(struct spi_device *spi_dev, void* buffer,
				   size_t len, unsigned int speed_hz)
{
	struct spi_transfer t = {
		.rx_buf = (void *)buffer,
		.len = len,
		.speed_hz = speed_hz,
		.bits_per_word = spi_dev->bits_per_word,
	};
	struct spi_message m;
	spi_message_init(&m);
	spi_message_add_tail(&t, &m);
	return spi_sync(spi_dev, &m);
}

/**
 * lucid_spi_fill_imu() -	Puts IMU data from packet into MMAP area.
 * @lucid_spi:			Driver data structure.
 *
 */
static int lucid_spi_fill_imu(struct lucid_spi *lucid_spi,
			      struct lucid_spi_imu_packet *imu_packet)
{
	int fill_buffer_id;
	struct lucid_sensor_hub_raw_double_buffer *accel =
			&lucid_spi->imu_data.accel;
	struct lucid_sensor_hub_raw_double_buffer *gyro =
			&lucid_spi->imu_data.gyro;
	// The lock is to prevent the fill_imu and read from happening at the
	// same time, so read doesn't have to deal with the timestamp fences.
	// For mmap, user is responsible for checking memory by
	// using the indicated buffer and also checking the timestamp fences
	// and re-reading the memory if the buffer is being updated.
	// With the mmap, this will be rare, and will only occur if two
	// interrupts occur between reading the valid buffer number and the
	// completion of the buffer read.  For the GPU, the read of the entire
	// mmaped area is atomic and therefore the buffer will always be valid.
	mutex_lock(&lucid_spi->imu_lock);

	// Accel.
	fill_buffer_id = accel->valid_buffer_num == 0 ?  1 : 0;
	accel->buffer[fill_buffer_id].timestamp = imu_packet->accel_timestamp;
	wmb();
	accel->buffer[fill_buffer_id].x = imu_packet->accel_data.x;
	accel->buffer[fill_buffer_id].y = imu_packet->accel_data.y;
	accel->buffer[fill_buffer_id].z = imu_packet->accel_data.z;
	accel->buffer[fill_buffer_id].error_code = 0;
	wmb();
	accel->buffer[fill_buffer_id].timestamp_end =
			imu_packet->accel_timestamp;
	wmb();
	accel->valid_buffer_num = fill_buffer_id;
	wmb();

	// Gyro.
	fill_buffer_id = gyro->valid_buffer_num == 0 ?  1 : 0;
	gyro->buffer[fill_buffer_id].timestamp = imu_packet->gyro_timestamp;
	wmb();
	gyro->buffer[fill_buffer_id].x = imu_packet->gyro_data.x;
	gyro->buffer[fill_buffer_id].y = imu_packet->gyro_data.y;
	gyro->buffer[fill_buffer_id].z = imu_packet->gyro_data.z;
	gyro->buffer[fill_buffer_id].error_code = 0;
	wmb();
	gyro->buffer[fill_buffer_id].timestamp_end = imu_packet->gyro_timestamp;
	wmb();
	gyro->valid_buffer_num = fill_buffer_id;
	wmb();

	mutex_unlock(&lucid_spi->imu_lock);
	return 0;
}

/**
 * lucid_spi_check_start_code() -	Checks if the pointer is a start code.
 * @test:				Buffer location to check.
 *
 * Return:				True if start code, false otherwise.
 */
static bool lucid_spi_check_start_code(uint8_t* test)
{
	return (test[3] == 0xDE && test[2] == 0xAD && test[1] == 0xBE &&
		test[0] == 0xEF);
}

/**
 * lucid_spi_parse_packet() -	Puts data read from buffer into MMAP area.
 * @lucid_spi:			Driver data structure.
 *
 * Return:			Packet type parsed or -ve value for error.
 */
static int lucid_spi_parse_packet(struct lucid_spi *lucid_spi)
{
	uint8_t* test = lucid_spi->buffer;
	bool found = false;
	struct lucid_spi_generic_packet *generic_packet;
	int to_check = LUCID_SPI_PACKET_SIZE -
		       sizeof(struct lucid_spi_generic_packet) -
		       sizeof(uint32_t);

	while(!(found = lucid_spi_check_start_code(test)) &&
	      test < lucid_spi->buffer + to_check) {
		test++;
	}
	if (!found) {
		return -EIO;
	}
	test += sizeof(uint32_t); // Move past start code.
	generic_packet = (struct lucid_spi_generic_packet *) test;

#ifdef DEBUG_PACKET_STATS
	{
		struct timespec now;
		getnstimeofday(&now);
		lucid_spi->packet_stats_count++;
		if ((now.tv_sec - lucid_spi->packet_stats_time.tv_sec) >= 1) {
			lucid_spi_info("Packets per second = %d\n",
				       lucid_spi->packet_stats_count);
			lucid_spi->packet_stats_time = now;
			lucid_spi->packet_stats_count = 0;
		}
	}
#endif

	switch (generic_packet->header.packet_type) {
	case LUCID_SPI_PACKET_TYPE_IMU_DATA:
		{
			struct lucid_spi_imu_packet *imu_packet =
					(struct lucid_spi_imu_packet *) test;
			int err = lucid_spi_fill_imu(lucid_spi, imu_packet);
			if (err)
				return err;
		}
		break;
	case LUCID_SPI_PACKET_TYPE_LEFT_FEATURE:
	case LUCID_SPI_PACKET_TYPE_RIGHT_FEATURE:
	case LUCID_SPI_PACKET_TYPE_FRAME_TIME:
	default:
		return -EIO;
	}

	return generic_packet->header.packet_type;
}

/**
 * lucid_spi_send_interrupt() -	Sends interrupt to device.
 * @lucid_spi:			Driver data structure.
 */
static void lucid_spi_send_interrupt(struct lucid_spi *lucid_spi)
{
	gpio_set_value(lucid_spi->irq_out_gpio_num, 0);
	usleep_range(10,20);
	gpio_set_value(lucid_spi->irq_out_gpio_num, 1);
	usleep_range(10,20);
	gpio_set_value(lucid_spi->irq_out_gpio_num, 0);
}

/**
 * lucid_spi_signal_ready() -	Wakes up the poll and read work queues.
 * @queues:			Work queues to wake.
 */
static void lucid_spi_signal_ready(struct lucid_spi_data_ready_queues *queues) {
	queues->data_ready = true;
	wake_up_poll(&queues->poll, POLLIN);
	wake_up_interruptible(&queues->read);
}

/**
 * lucid_spi_wq_func()	Work queue function for bottom half of interrupt.
 *			Reads data from spi after notification from device.
 * @work:		Work struct describing the task. MUST be the work_struct
 *			from lucid_spi as container_of is used to get private
 *			data.
 */
void lucid_spi_wq_func(struct work_struct *work)
{
	struct lucid_spi *lucid_spi =
			container_of(work, struct lucid_spi, work);
	int size = LUCID_SPI_PACKET_SIZE;
	if (lucid_spi->factory_test)
		size = LUCID_SPI_MAX_BUFFER_SIZE;

	lucid_spi_debug("in the wq");
	if (lucid_spi->boot_mode)
		usleep_range(10000, 20000);

	lucid_spi_read_from_spi(lucid_spi->spi_dev, lucid_spi->buffer,
				size, LUCID_SPI_RUN_FREQ);
	if (lucid_spi->factory_test) {
		lucid_spi->char_buffer[LUCID_SPI_MAX_BUFFER_SIZE-1] = 0;
		lucid_spi_debug("Myriad output: %s\n", lucid_spi->char_buffer);
		// Factory test runs from IMU file (for now).
		lucid_spi_signal_ready(&lucid_spi->imu_ready);
	} else {
		int ret;
		lucid_spi_send_interrupt(lucid_spi);
		ret = lucid_spi_parse_packet(lucid_spi);
		if (ret < 0)
			return;

		switch (ret) {
		case LUCID_SPI_PACKET_TYPE_IMU_DATA:
			lucid_spi_signal_ready(&lucid_spi->imu_ready);
			return;
		default:
			return;
		}
	}
}

/**
 * lucid_spi_irq_handler() -	Handles IRQs from device.
 * @irq_num:			IRQ number - unused (IRQ is not shared).
 * @data:			void pointer to struct lucid_spi.
 *
 * Returns:			IRQ return code.
 *
 * IRQ may be either a boot ack or a notification that data is available for
 * reading. If this is a notification that data is available, a bottom-half
 * handler is scheduled using the work queue.
 */
static irqreturn_t lucid_spi_irq_handler(int irq_num, void *data)
{
	struct lucid_spi *lucid_spi = (struct lucid_spi *)data;
	lucid_spi_debug("irq");
	if (lucid_spi->boot_mode) {
		// This is the boot ack.
		lucid_spi->boot_mode = false;
		wake_up_interruptible(&lucid_spi->boot_ack);
		return IRQ_HANDLED;
	}
	// Board wants to send us information - read from SPI in workqueue.
	queue_work(lucid_spi->work_queue, &lucid_spi->work);
	return IRQ_HANDLED;
}

/**
 * lucid_spi_reset() -	Resets the device using the reset line.
 * @lucid_spi:		Driver data structure.
 */
static void lucid_spi_reset(struct lucid_spi *lucid_spi)
{
	lucid_spi->boot_mode = true;
	gpio_set_value(lucid_spi->reset_gpio_num, 0);
	usleep_range(1000,2000);
	gpio_set_value(lucid_spi->reset_gpio_num, 1);
	// Unclear why such a large sleep is needed - 10000 is too fast.
	usleep_range(15000,20000);
}

/**
 * lucid_spi_boot_from_os() -	Boots myriad using FW found by request_firmware.
 * @lucid_spi:			Driver data.
 *
 */
static int lucid_spi_boot_from_os(struct lucid_spi *lucid_spi)
{
	const struct firmware *fw;
	int err;
	char *filename_R0 = LUCID_SPI_FW_FILE_R0;
	char *filename_R1 = LUCID_SPI_FW_FILE_R1;
	char *filename_R0_factory = LUCID_SPI_FW_FILE_R0_FACTORY;
	char *filename_R1_factory = LUCID_SPI_FW_FILE_R1_FACTORY;
	char *filename;
	if (lucid_spi->board_rev == 0) {
		if (lucid_spi->factory_test)
			filename = filename_R0_factory;
		else
			filename = filename_R0;
	}
	else {
		if (lucid_spi->factory_test)
			filename = filename_R1_factory;
		else
			filename = filename_R1;
	}

	err = request_firmware(&fw, filename, &lucid_spi->spi_dev->dev);
	if (err) {
		lucid_spi_err("Unable to locate firmware file %s", filename);
		return -1;
	}
	err = lucid_spi_write_to_spi(lucid_spi->spi_dev, fw->data, fw->size,
				     LUCID_SPI_BOOT_FREQ);
	release_firmware(fw);
	if (err) {
		lucid_spi_err("Unable to load firmware");
		return -1;
	}
	return 0;
}


/**
 * lucid_spi_boot_from_file() -	Boots Myriad using file specified by fd.
 * @lucid_spi			Driver data.
 * @fd:				File descriptor from user.
 *
 * Returns:			Linux error code
 */
static int lucid_spi_boot_from_file(struct lucid_spi *lucid_spi, int fd)
{
	struct file *filep;
	void *tx_buf;
	int buf_size;
	int read_size;
	int ret = 0;
	filep = fget(fd);
	if (filep == NULL) {
		lucid_spi_err("Invalid file descriptor");
		return -EINVAL;
	}

	buf_size = i_size_read(file_inode(filep));
	tx_buf = vmalloc(buf_size);
	if (tx_buf == NULL) {
		lucid_spi_err("Unable to allocate memory for transfer");
		ret = -ENOMEM;
		goto undo_filep;
	}

	read_size = kernel_read(filep, 0, (char *) tx_buf, buf_size);
	if (read_size != buf_size) {
		lucid_spi_err("Unable to read file");
		ret = -EINVAL;
		goto undo_tx_buf;
	}

	ret = lucid_spi_write_to_spi(lucid_spi->spi_dev, tx_buf, buf_size,
				     LUCID_SPI_BOOT_FREQ);
undo_tx_buf:
	vfree(tx_buf);
undo_filep:
	fput(filep);
	return ret;
}

/**
 * lucid_spi_boot() -	Boots Myriad from specified file or kernel FW.
 * @lucid_spi:		Driver data.
 * @arg:		ICOTL arg (user mem) type lucid_spi_boot_params.
 *
 * Returns:		Linux error code
 */
static int lucid_spi_boot(struct lucid_spi *lucid_spi,
			  struct lucid_spi_boot_params __user *arg,
			  bool factory)
{
	struct lucid_spi_boot_params params;
	int err;
	int time_left;

	if (copy_from_user(&params, arg, sizeof(params))) {
		lucid_spi_err("Could not read boot parameters from user");
		return -EINVAL;
	}
	disable_irq(lucid_spi->irq);
	lucid_spi_reset(lucid_spi);
	flush_workqueue(lucid_spi->work_queue);
	lucid_spi->imu_ready.data_ready = false;
	lucid_spi->factory_test = factory;
	enable_irq(lucid_spi->irq);

	if (params.fd <= 0)
		err = lucid_spi_boot_from_os(lucid_spi);
	else
		err = lucid_spi_boot_from_file(lucid_spi, params.fd);

	if (err) {
		lucid_spi_err("Error sending FW over SPI");
		return err;
	}

	// Wait for the boot completion ack - timeout 1s (HZ = jiffies/sec).
	time_left = wait_event_interruptible_timeout(lucid_spi->boot_ack,
			 (lucid_spi->boot_mode == false), HZ);
	if (time_left == 0) {
		// Timed out - board did not boot.
		return -ETIMEDOUT;
	}
	return 0;
}

/**
 * lucid_spi_test() -	Runs a loopback test and outputs results to dmesg.
 * @spi_dev:		Master spi_device from base driver.
 * @test_str:		String to send over spi loopback.
 *
 * Returns:		Linux error code
 */
static int lucid_spi_test(struct spi_device *spi_dev, char *test_str)
{
	int err = 0;
	size_t buf_size = (strlen(test_str) + 1)*sizeof(char);
	void *tx_buf = kzalloc(buf_size, GFP_KERNEL);
	void *rx_buf = kzalloc(buf_size, GFP_KERNEL);
	char *str_tx = (char *) tx_buf;
	char *str_rx = (char *) rx_buf;
	u8 *u8_rx = (u8 *) rx_buf;
	int i;
	struct spi_message m;
	struct spi_transfer t = {
		.tx_buf = tx_buf,
		.rx_buf = rx_buf,
		.len = buf_size,
		.bits_per_word = spi_dev->bits_per_word,
		.speed_hz = LUCID_SPI_TEST_FREQ,
	};
	memcpy(tx_buf, test_str, buf_size);
	spi_dev->mode |= SPI_LOOP;

	lucid_spi_info("SPI test start buf size w loop = %ld", buf_size);
	lucid_spi_info("SPI test tx buffer: %s", str_tx);

	spi_message_init(&m);
	spi_message_add_tail(&t, &m);
	spi_sync(spi_dev, &m);

	spi_dev->mode &= ~SPI_LOOP;

	// Null terminate the rx_buf string just in case.
	str_rx[buf_size-1] = 0;
	lucid_spi_info("SPI test returned value: %s", str_rx);
	for (i=0; i<buf_size; ++i) {
		lucid_spi_info("0x%x", u8_rx[i]);
	}
	kfree(tx_buf);
	kfree(rx_buf);
	return err;
}

/***********************************************************
 * Generic and helper functions for user space access.
 **********************************************************/
/**
 * lucid_spi_generic_open() -	Sets private data for the file.
 * @node:			Inode structure that contains the char device.
 * @filep:			File the user is opening.
 *
 * Returns:			Linux error code.
 *
 * Function is called when user opens the file.
 */
static int lucid_spi_generic_open(struct inode *node, struct file *filep)
{
	struct lucid_spi *lucid_spi =
			container_of(node->i_cdev, struct lucid_spi, cdev);
	filep->private_data = lucid_spi;
	return 0;
}

/**
 * lucid_spi_poll() -	Returns with POLLIN event once data is available.
 * @filep:		File pointer - contains lucid_spi in private_data.
 * @poll_table:		Poll events the user is waiting on.
 *
 * Returns:		Poll event code.
 */
static int lucid_spi_generic_poll(struct file *filep,
				  struct poll_table_struct *poll_table,
				  struct lucid_spi_data_ready_queues *queues)
{
	poll_wait(filep, &queues->poll, poll_table);
	return queues->data_ready ? POLLIN : 0;
}

/**
 * lucid_spi_poll() -	Returns with POLLIN event once data is available.
 * @filep:		File pointer - contains lucid_spi in private_data.
 * @poll_table:		Poll events the user is waiting on.
 *
 * Returns:		Poll event code.
 */
static unsigned int lucid_spi_poll(struct file *filep,
				   struct poll_table_struct *poll_table)
{
	struct lucid_spi *lucid_spi = filep->private_data;
	return lucid_spi_generic_poll(filep, poll_table, &lucid_spi->imu_ready);
}

/**
 * lucid_spi_read() -	Copies data to user on read() call.
 * @filep:		File pointer - contains lucid_spi in private_data.
 * @buf:		Place to copy data (user memory).
 * @len:		Size of buf in bytes.
 * @offset:		Offset into data (unused).
 *
 * If this is a factory test, the read function copies back the data directly
 * (Myriad sends back a string).  If this is not a factory test, Myriad is
 * sending back IMU data.  This is copied into the mmap buffer at the interrupt.
 * Read sends back the most recent accel and gyro sample as ai
 * lucid_sensor_hub_read_struct.
 *
 * Returns:		Number of bytes copied into buffer.
 */
static ssize_t lucid_spi_read(struct file *filep, char __user *buf, size_t len,
			      loff_t *offset)
{
	struct lucid_spi *lucid_spi = filep->private_data;
	int uncopied_bytes;

	if ((filep->f_flags && O_NONBLOCK) && !lucid_spi->imu_ready.data_ready)
		return -EAGAIN;

	len = len > LUCID_SPI_MAX_BUFFER_SIZE ? LUCID_SPI_MAX_BUFFER_SIZE : len;

	// Wait until data is ready.
	wait_event_interruptible(lucid_spi->imu_ready.read,
				 lucid_spi->imu_ready.data_ready);
	lucid_spi->imu_ready.data_ready = false;

	if (lucid_spi->factory_test) {
		int string_len = strlen(lucid_spi->buffer) + 1;
		len = len > string_len ? string_len : len;
		uncopied_bytes = copy_to_user(buf, lucid_spi->buffer, len);
	} else {
		int valid_buffer;
		struct lucid_sensor_hub_raw_sample *raw;
		struct lucid_sensor_hub_read_format out;
		if (len < sizeof(struct lucid_sensor_hub_read_format))
			return 0;

		mutex_lock(&lucid_spi->imu_lock);

		// Accel.
		valid_buffer = lucid_spi->imu_data.accel.valid_buffer_num;
		raw = &lucid_spi->imu_data.accel.buffer[valid_buffer];
		out.accel.timestamp = raw->timestamp;
		out.accel.x = raw->x;
		out.accel.y = raw->y;
		out.accel.z = raw->z;

		// Gyro.
		valid_buffer = lucid_spi->imu_data.gyro.valid_buffer_num;
		raw = &lucid_spi->imu_data.gyro.buffer[valid_buffer];
		out.gyro.timestamp = raw->timestamp;
		out.gyro.x = raw->x;
		out.gyro.y = raw->y;
		out.gyro.z = raw->z;

		uncopied_bytes = copy_to_user(buf, &out, sizeof(out));
		mutex_unlock(&lucid_spi->imu_lock);
	}
	return len - uncopied_bytes;
}

/**
 * lucid_spi_ioctl() -	Handles IOCLT calls.
 * @filep:		File pointer - contains lucid_spi in private_data.
 * @cmd:		IOCTL number.
 * @arg:		Pointer to IOCTL-specific parameters in user mem.
 *
 * Returns:		Linux error code.
 */
static long lucid_spi_ioctl(struct file *filep, unsigned int cmd,
			    unsigned long arg)
{
	struct lucid_spi *lucid_spi = filep->private_data;
	switch(cmd) {
	case LUCID_SPI_TEST_RW:
		return lucid_spi_test(lucid_spi->spi_dev, "SPI loopback test");
	case LUCID_SPI_BOOT_FACTORY_TEST:
		return lucid_spi_boot(lucid_spi,
			(struct lucid_spi_boot_params __user *) arg, true);
	case LUCID_SPI_BOOT:
		lucid_spi->factory_test = false;
		return lucid_spi_boot(lucid_spi,
			(struct lucid_spi_boot_params __user *) arg, false);
	case LUCID_SPI_FORCE_SPI_READ:
		queue_work(lucid_spi->work_queue, &lucid_spi->work);
		return 0;
	}
	return -EINVAL;
}

/***********************************************************
 * Device setup.
 **********************************************************/
static int lucid_spi_probe(struct spi_device *spi_dev);
static int lucid_spi_remove(struct spi_device *spi_dev);

static struct file_operations lucid_spi_fops = {
	.open = lucid_spi_generic_open,
	.unlocked_ioctl = lucid_spi_ioctl,
	.read = lucid_spi_read,
	.poll = lucid_spi_poll,
};

static struct of_device_id lucid_spi_of_match[] = {
	{.compatible = "qcom,lucidsensorhub"},
	{ },
};
static struct spi_driver lucid_spi_driver = {
	.remove = lucid_spi_remove,
	.probe = lucid_spi_probe,
	.driver = {
		.name = "lucidsensorhub",
		.owner = THIS_MODULE,
		.of_match_table = lucid_spi_of_match,
	},
};

/**
 * lucid_spi_get_gpio() -	Sets up the GPIO pin specified by of_name.
 * @lucid_spi:			Driver data.
 * @of_name:			Name of GPIOs specified in the DTS.
 * @of_num:			Index of the GPIOs with of_name.
 * @output:			If this GPIO should be set as output.
 * @output_val:			Output value to set if this is an output.
 * @gpio_num:			Place to return GPIO num from gpio driver.
 *
 * Returns:			Linux error code.
 */
static int lucid_spi_get_gpio(struct lucid_spi *lucid_spi,
			      const char *of_name, int of_num, bool output,
			      int output_value, int *gpio_num)
{
	int err;
	*gpio_num = of_get_named_gpio(lucid_spi->spi_dev->dev.of_node,
				     of_name, of_num);
	if (!gpio_is_valid(*gpio_num)) {
		lucid_spi_err("Invalid GPIO for %s %d (err = %d)", of_name,
			      of_num, *gpio_num);
		return *gpio_num;
	}

	err = gpio_request(*gpio_num, dev_name(&lucid_spi->spi_dev->dev));
	if (err) {
		lucid_spi_err("Unable to get %s %d GPIO err=%d", of_name,
			      of_num, err);
		return err;
	}

	if (output) {
		err = gpio_direction_output(*gpio_num, output_value);
		if (err) {
			lucid_spi_err("Unable to set %s %d GPIO to output",
				      of_name, of_num);
			goto undo_gpio_request;
		}
		gpio_set_value(*gpio_num, output_value);
	} else {
		err = gpio_direction_input(*gpio_num);
		if (err) {
			lucid_spi_err("Unable to set %s %d GPIO to input",
				      of_name, of_num);
			goto undo_gpio_request;
		}
	}

	return 0;

undo_gpio_request:
	gpio_free(*gpio_num);
	*gpio_num = -1;
	return err;

}

/**
 * lucid_spi_gpio_free_single() -	Frees the given GPIO.
 * @gpio_num:				Pointer to the GPIO to free.
 */
static void lucid_spi_gpio_free_single(int *gpio_num)
{
	if (*gpio_num > 0) {
		gpio_free(*gpio_num);
	}
	*gpio_num = -1;
}

/**
 * lucid_spio_undo_gpio() -	Frees all the GPIOs.
 * @lucid_spi:			Driver data.
 */
static void lucid_spi_undo_gpio(struct lucid_spi *lucid_spi)
{
	free_irq(lucid_spi->irq, lucid_spi);
	lucid_spi_gpio_free_single(&lucid_spi->reset_gpio_num);
	lucid_spi_gpio_free_single(&lucid_spi->irq_gpio_num);
	lucid_spi_gpio_free_single(&lucid_spi->board_id_gpio_num[0]);
	lucid_spi_gpio_free_single(&lucid_spi->board_id_gpio_num[1]);
	lucid_spi_gpio_free_single(&lucid_spi->irq_out_gpio_num);
}

/**
 * lucid_spi_gpio_setup() -	Sets up all the named GPIOs from the DTS.
 * @lucid_spi:			Driver data.
 *
 * Returns:			Linux error code.
 */
static int lucid_spi_gpio_setup(struct lucid_spi *lucid_spi)
{
	int err;
	struct pinctrl_state *pinctrl_state;

	lucid_spi->pinctrl = devm_pinctrl_get(&lucid_spi->spi_dev->dev);
	if (IS_ERR_OR_NULL(lucid_spi->pinctrl)) {
		lucid_spi_err("Unable to get pinctrl");
		return PTR_ERR(lucid_spi->pinctrl);
	}
	pinctrl_state = pinctrl_lookup_state(lucid_spi->pinctrl, "reset");
	if (IS_ERR_OR_NULL(pinctrl_state)) {
		lucid_spi_err("Unable to get pinctrl default state\n");
		return PTR_ERR(pinctrl_state);
	}
	err = pinctrl_select_state(lucid_spi->pinctrl, pinctrl_state);
	if (err) {
		lucid_spi_err("Unable to set pinctrl default state \n");
		return err;
	}


	// lucid_spi_get_gpio sets the gpio_num to -1 on error. The free
	// function checks for non-negative values, so the error checking can
	// be grouped.
	err = lucid_spi_get_gpio(lucid_spi, "lucidsensorhub,reset-gpio", 0,
				 true, 0, &lucid_spi->reset_gpio_num);
	err |= lucid_spi_get_gpio(lucid_spi, "lucidsensorhub,int-gpio", 0,
				  false, 0, &lucid_spi->irq_gpio_num);
	err |= lucid_spi_get_gpio(lucid_spi, "lucidsensorhub,board_id-gpio", 0,
				  false, 0, &lucid_spi->board_id_gpio_num[0]);
	err |= lucid_spi_get_gpio(lucid_spi, "lucidsensorhub,board_id-gpio", 1,
				  false, 0, &lucid_spi->board_id_gpio_num[1]);
	err |= lucid_spi_get_gpio(lucid_spi, "lucidsensorhub,int_out-gpio", 0,
				  true, 0, &lucid_spi->irq_out_gpio_num);
	if (err) {
		lucid_spi_undo_gpio(lucid_spi);
		return err;
	}

	lucid_spi->irq = gpio_to_irq(lucid_spi->irq_gpio_num);
	if (lucid_spi->irq < 0) {
		lucid_spi_err("Unable to get IRQ from GPIO");
		lucid_spi_undo_gpio(lucid_spi);
		return lucid_spi->irq;
	}

	err = request_irq(lucid_spi->irq, lucid_spi_irq_handler,
			  IRQF_TRIGGER_RISING, "lucid-spi", lucid_spi);
	if (err) {
		lucid_spi_err("Unable to request IRQ\n");
		lucid_spi_undo_gpio(lucid_spi);
		return err;
	}

	return 0;
}

/**
 * lucid_spi_set_board_rev() -	Reads/stores the board revision from the GPIOs.
 * @lucid_spi:			Driver data.
 */
static void lucid_spi_set_board_rev(struct lucid_spi *lucid_spi)
{
	int msb = gpio_get_value(lucid_spi->board_id_gpio_num[0]);
	int lsb = gpio_get_value(lucid_spi->board_id_gpio_num[1]);
	msb = msb == 1 ? 1 : 0;
	lsb = lsb == 1 ? 1 : 0;
	lucid_spi->board_rev = (msb << 1) | lsb;
}

/**
 * lucid_spi_init_queue() -	Initializes the data ready queue.
 * @queue:			Data ready queue struct to initialize.
 */
static void lucid_spi_init_queue(struct lucid_spi_data_ready_queues *queue)
{
	queue->data_ready = false;
	init_waitqueue_head(&queue->read);
	init_waitqueue_head(&queue->poll);
}

/**
 * lucid_spi_probe() -	Initializes the driver and sets up the char device.
 * @spi_dev:		Base SPI driver data.
 *
 * Returns:		Linux error code.
 *
 * Called by the kernel when it finds a device in the DTS that matches the
 * compatible string in the of_match_table.
 */
static int lucid_spi_probe(struct spi_device *spi_dev)
{
	struct lucid_spi *lucid_spi;
	int err;
	lucid_spi_info("SPI probe");

	// Allocate space for our data.
	lucid_spi = devm_kzalloc(&spi_dev->dev,
			      sizeof(struct lucid_spi), GFP_KERNEL);
	if (!lucid_spi) {
		lucid_spi_err("Unable to allocate memory for SPI driver");
		return -ENOMEM;
	}
	spi_set_drvdata(spi_dev, lucid_spi);
	lucid_spi->spi_dev = spi_dev;

	// Register a character device so we can have userspace calls.
	// Shows up in /dev.
	err = alloc_chrdev_region(&spi_dev->dev.devt, 0, 1, "lucidsensorhub");
	if (err) {
		lucid_spi_err("Unable to allocate chrdev region");
		return -EINVAL;
	}

	cdev_init(&lucid_spi->cdev, &lucid_spi_fops);
	lucid_spi->cdev.owner = THIS_MODULE;
	lucid_spi->cdev.ops = &lucid_spi_fops;
	lucid_spi->devt = MKDEV(LUCID_SPI_MAJOR,0);
	err = cdev_add(&lucid_spi->cdev, lucid_spi->devt, 1);
	if (err) {
		lucid_spi_err("Unable to register SPI cdev");
		goto undo_region;
	}

	lucid_spi->dev_class = class_create(THIS_MODULE, "lucidsensorhub");
	if (IS_ERR(lucid_spi->dev_class)) {
		lucid_spi_err("Unable to create class");
		err = PTR_ERR(lucid_spi->dev_class);
		goto undo_cdev;
	}

	lucid_spi->dev = device_create(lucid_spi->dev_class, &spi_dev->dev,
				       lucid_spi->devt, &lucid_spi,
				       "lucidsensorhub");
	if (IS_ERR(lucid_spi->dev)) {
		lucid_spi_err("Unable to create device");
		err = PTR_ERR(lucid_spi->dev);
		goto undo_class;
	}


	err = lucid_spi_gpio_setup(lucid_spi);
	if (err)
		goto undo_gpio;

	lucid_spi_set_board_rev(lucid_spi);

	lucid_spi_init_queue(&lucid_spi->imu_ready);
	init_waitqueue_head(&lucid_spi->boot_ack);

	lucid_spi->char_buffer = (char *)lucid_spi->buffer;
	mutex_init(&lucid_spi->imu_lock);

	lucid_spi->boot_mode = false;
	lucid_spi->factory_test = false;

	INIT_WORK(&lucid_spi->work, lucid_spi_wq_func);
	lucid_spi->work_queue = alloc_workqueue("lucid_spi", WQ_HIGHPRI, 1);

	return 0;

undo_gpio:
	lucid_spi_undo_gpio(lucid_spi);
	device_destroy(lucid_spi->dev_class, lucid_spi->devt);
undo_class:
	class_destroy(lucid_spi->dev_class);
undo_region:
	unregister_chrdev_region(lucid_spi->devt, 1);
undo_cdev:
	cdev_del(&lucid_spi->cdev);
	return err;
}

/**
 * lucid_spi_remove() -	Undoes all initialization from the probe function.
 * @spi_dev:		Base SPI driver data.
 *
 * Returns:		Linux error code.
 */
static int lucid_spi_remove(struct spi_device *spi_dev)
{
	struct lucid_spi *lucid_spi = spi_get_drvdata(spi_dev);
	lucid_spi_info("SPI remove");
	lucid_spi_undo_gpio(lucid_spi);
	device_destroy(lucid_spi->dev_class, lucid_spi->devt);
	class_destroy(lucid_spi->dev_class);
	unregister_chrdev_region(lucid_spi->devt, 1);
	cdev_del(&lucid_spi->cdev);
	return 0;
}

/**
 * lucid_spi_init() -	Registers the driver.
 *
 * Returns:		Linux error code.
 *
 * Called during boot, before probe.
 */
static int __init lucid_spi_init(void)
{
	int err;
	err = spi_register_driver(&lucid_spi_driver);
	lucid_spi_info("SPI init %d", err);
	return err;
}

/**
 * lucid_spi_exit() -	Unregisters the driver.
 */
static void __exit lucid_spi_exit(void)
{
	spi_unregister_driver(&lucid_spi_driver);
	lucid_spi_debug("SPI exit");
}

module_init(lucid_spi_init);
module_exit(lucid_spi_exit);
MODULE_DEVICE_TABLE(of, lucid_spi_of_match);
MODULE_LICENSE("GPL");
