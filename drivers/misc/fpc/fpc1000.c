/**
 * Copyright (c) 2016 Fingerprint Cards AB <tech@fingerprints.com>
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */
#include <linux/cdev.h>
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/idr.h>
#include <linux/interrupt.h>
#include <linux/poll.h>
#include <linux/regulator/consumer.h>
#include <linux/spi/spi.h>
#include <linux/types.h>

#define FPC_NUM_SUPPLIES    2

#define REG_IRQ             0x18

#define FNGR_PRESENT_MASK   0x01

#define SMALL_ACCESSBUFFER_SIZE   32

#define IOCTL_WAKEUP_WAIT_QUEUE _IO(100, 0)

struct fpc_data {
	struct device dev;
	struct cdev cdev;

	struct spi_device *spi;

	struct regulator_bulk_data supplies[FPC_NUM_SUPPLIES];
	struct gpio_desc *reset_gpio;

	struct mutex mutex;

	bool opened;

	bool canceled;
	u8 *large_accessbuffer;
	u8 *small_accessbuffer;
	size_t large_accessbuffer_size;
	bool data_available;
};


static struct class *fpc_class;
static const char fpc_char_device_name[] = "fpc_sensor";
static int fpc_major;
static DEFINE_IDA(fpc_minor_ida);
static wait_queue_head_t irq_wait_queue;

static irqreturn_t fpc1000_irq_handler(int irq, void *_dev)
{
	(void)irq;
	(void)_dev;
	wake_up(&irq_wait_queue);
	return IRQ_HANDLED;
}

static int read_sensor_register(struct spi_device *spi,
	u8 *buf, int32_t accessbytes_length)
{
	struct spi_transfer xfer;
	int retval;

	xfer.tx_buf = buf;
	xfer.rx_buf = buf;
	xfer.len = accessbytes_length;

	retval = spi_sync_transfer(spi, &xfer, 1);
	if (retval)
		dev_err(&spi->dev, "failed to read register: %d\n", retval);
	return retval;
}

static int get_finger_present(struct spi_device *spi, bool *finger_present)
{
	int retval = -1;
	u8 *irq_accessbytes = NULL;
	int accessbytes_length = 2;
	*finger_present = false;

	irq_accessbytes = kmalloc(accessbytes_length, GFP_KERNEL);
	if (!irq_accessbytes)
		return -ENOMEM;

	irq_accessbytes[0] = REG_IRQ;
	retval = read_sensor_register(spi, irq_accessbytes, accessbytes_length);
	if (retval)
		goto out;

	if ((irq_accessbytes[1] & FNGR_PRESENT_MASK) == FNGR_PRESENT_MASK)
		*finger_present = true;

out:
	if (retval)
		dev_err(&spi->dev, "get_finger_present failed %d\n", retval);

	kfree(irq_accessbytes);
	return retval;
}

static int fpc1000_spi_writeread(struct spi_device *spi,
				 uint8_t *buf, int len)
{
	struct spi_transfer transfer = {
		.rx_buf = buf,
		.tx_buf = buf,
		.len = len,
	};

	return spi_sync_transfer(spi, &transfer, 1);
}

static int fpc1000_power_on(struct fpc_data *fpc)
{
	int error;

	if (fpc->reset_gpio)
		gpiod_set_value_cansleep(fpc->reset_gpio, 1);

	error = regulator_bulk_enable(ARRAY_SIZE(fpc->supplies), fpc->supplies);
	if (error) {
		dev_err(&fpc->spi->dev, "failed to enable regulators: %d\n", error);
		return error;
	}

	if (fpc->reset_gpio) {
		usleep_range(100, 200);
		gpiod_set_value_cansleep(fpc->reset_gpio, 0);
	}

	usleep_range(10000, 20000);

	return 0;
}

static unsigned int fpc1000_poll(struct file *filp,
	struct poll_table_struct *wait)
{
	struct fpc_data *fpc = filp->private_data;
	bool finger_present = false;
	unsigned int retval = POLLOUT;
	mutex_lock(&fpc->mutex);
	if (fpc->canceled) {
		retval = POLLHUP;
		goto out;
	}

	if (get_finger_present(fpc->spi, &finger_present)) {
		retval = POLLERR;
		goto out;
	}

	if (finger_present) {
		retval = POLLIN;
	} else {
		poll_wait(filp, &irq_wait_queue, wait);
	}
out:
	fpc->canceled = false;
	mutex_unlock(&fpc->mutex);
	return retval;
}

static int fpc1000_open(struct inode *inode, struct file *file)
{
	struct fpc_data *fpc = container_of(inode->i_cdev, struct fpc_data, cdev);
	int retval;

	mutex_lock(&fpc->mutex);

	if (fpc->opened) {
		retval = -EBUSY;
		goto out;
	}

	fpc->opened = true;
	get_device(&fpc->dev);

	file->private_data = fpc;

	fpc->canceled = false;
	retval = 0;

out:
	mutex_unlock(&fpc->mutex);
	return retval;
}

static int fpc1000_release(struct inode *inode, struct file *file)
{
	struct fpc_data *fpc = file->private_data;
	(void)inode;

	mutex_lock(&fpc->mutex);
	fpc->opened = false;
	mutex_unlock(&fpc->mutex);

	put_device(&fpc->dev);
	return 0;
}

static ssize_t fpc1000_read(struct file *filp, char *buff, size_t count,
	loff_t *offp)
{
	ssize_t retval = -EIO;
	struct fpc_data *fpc = filp->private_data;
	u8 *accessbuffer = NULL;
	(void) offp;

	mutex_lock(&fpc->mutex);

	if (!fpc->data_available) {
		pr_err("No data available to read.\n");
		goto out;
	}

	if ((fpc->large_accessbuffer_size != 0) &&
		count <= fpc->large_accessbuffer_size) {
		accessbuffer = fpc->large_accessbuffer;
	} else if (count <= SMALL_ACCESSBUFFER_SIZE) {
		accessbuffer = fpc->small_accessbuffer;
	} else {
		pr_err("Invalid read size, count = %zu.\n", count);
		goto out;
	}

	if (copy_to_user(buff, accessbuffer, count) == 0)
		retval = count;

	kfree(fpc->large_accessbuffer);
	fpc->large_accessbuffer_size = 0;
	fpc->large_accessbuffer = NULL;
	fpc->data_available = false;
out:
	mutex_unlock(&fpc->mutex);
	return retval;
}

static ssize_t fpc1000_write(struct file *filp, const char *buff, size_t count,
	loff_t *offp)
{
	struct fpc_data *fpc = filp->private_data;
	ssize_t retval = -EIO;
	u8 *accessbuffer = fpc->small_accessbuffer;
	(void) offp;


	mutex_lock(&fpc->mutex);
	if (fpc->data_available) {
		pr_err("Cannot write, there is data available to read.\n");
		goto out;
	}

	if (count > SMALL_ACCESSBUFFER_SIZE) {
		fpc->large_accessbuffer = kmalloc(count, GFP_KERNEL);
		if (!fpc->large_accessbuffer) {
			pr_err("Could not allocate memory to accessbytes\n");
			retval = -ENOMEM;
			goto out;
		}
		accessbuffer = fpc->large_accessbuffer;
		fpc->large_accessbuffer_size = count;
	}

	if (copy_from_user(accessbuffer, buff, count))
		goto err_free_large_buffer;

	if (fpc1000_spi_writeread(fpc->spi, accessbuffer, count))
		goto err_free_large_buffer;

	retval = count;
	fpc->data_available = true;
	goto out;

err_free_large_buffer:
	kfree(fpc->large_accessbuffer);
out:
	mutex_unlock(&fpc->mutex);
	return retval;
}

static long fpc1000_ioctl(struct file *filp, unsigned int ioctl_num, unsigned long ioctl_param)
{
	struct fpc_data *fpc = filp->private_data;
	mutex_lock(&fpc->mutex);
	if(ioctl_num == IOCTL_WAKEUP_WAIT_QUEUE) {
		fpc->canceled = true;
		wake_up(&irq_wait_queue);
	}
	mutex_unlock(&fpc->mutex);
	return 0;
}

static const struct file_operations fpc_fops = {
	.owner		= THIS_MODULE,
	.poll		= fpc1000_poll,
	.open		= fpc1000_open,
	.release	= fpc1000_release,
	.read		= fpc1000_read,
	.write		= fpc1000_write,
	.unlocked_ioctl = fpc1000_ioctl,
	.compat_ioctl = fpc1000_ioctl,
	.llseek		= no_llseek,
};

static void fpc1000_free(struct device *dev)
{
	struct fpc_data *fpc = container_of(dev, struct fpc_data, dev);

	if (fpc) {
		kfree(fpc->large_accessbuffer);
		kfree(fpc->small_accessbuffer);
	}
	kfree(fpc);
}

static int fpc1000_spi_probe(struct spi_device *spi)
{
	struct fpc_data *fpc;
	int minor;
	int error = -1;

	minor = ida_simple_get(&fpc_minor_ida, 0, 0, GFP_KERNEL);
	if (minor < 0) {
		error = minor;
		dev_err(&spi->dev, "failed to get a new minor number: %d\n", error);
		return error;
	}

	fpc = kzalloc(sizeof(*fpc), GFP_KERNEL);
	if (!fpc)
		goto err_free_minor;

	dev_set_name(&fpc->dev, "fpc_sensor%d", minor);
	fpc->dev.devt = MKDEV(fpc_major, minor);
	fpc->dev.class = fpc_class;
	fpc->dev.parent = &spi->dev;
	fpc->dev.release = fpc1000_free;
	device_initialize(&fpc->dev);

	fpc->spi = spi;
	mutex_init(&fpc->mutex);
	fpc->opened = false;

	fpc->supplies[0].supply = "vdd";
	fpc->supplies[1].supply = "vddio";

	error = regulator_bulk_get(&spi->dev,
		ARRAY_SIZE(fpc->supplies), fpc->supplies);
	if (error) {
		dev_err(&spi->dev, "couldn't get regulators: %d\n", error);
		goto err_free_fpc;
	}

	fpc->reset_gpio = gpiod_get_optional(&spi->dev, "reset", GPIOD_OUT_LOW);
	if (IS_ERR(fpc->reset_gpio)) {
		error = PTR_ERR(fpc->reset_gpio);
		dev_err(&spi->dev, "failed to acquire reset gpio: %d\n", error);
		goto err_free_regulators;
	}

	error = fpc1000_power_on(fpc);
	if (error) {
		dev_err(&spi->dev, "failed to power on chip: %d\n", error);
		goto err_free_gpio;
	}

	spi->mode = SPI_MODE_0;
	spi->bits_per_word = 8;
	error = spi_setup(spi);
	if (error) {
		dev_err(&spi->dev, "failed to set up SPI device: %d\n", error);
		goto err_power_off;
	}

	cdev_init(&fpc->cdev, &fpc_fops);
	fpc->cdev.kobj.parent = &fpc->dev.kobj;
	error = cdev_add(&fpc->cdev, fpc->dev.devt, 1);
	if (error)
		goto err_power_off;

	error = device_add(&fpc->dev);
	if (error)
		goto err_remove_cdev;

	error = request_irq(spi->irq, fpc1000_irq_handler,
		IRQF_TRIGGER_FALLING, "fpc1000", fpc);
	if (error) {
		dev_err(&spi->dev, "failed to request irq %d: %d",
			spi->irq, error);
		goto err_device_del;
	}

	fpc->data_available = false;
	fpc->large_accessbuffer = NULL;
	fpc->large_accessbuffer_size = 0;
	/* Command heap buffer, spanning the lifetime of the device */
	fpc->small_accessbuffer = kmalloc(SMALL_ACCESSBUFFER_SIZE, GFP_KERNEL);
	if (!fpc->small_accessbuffer) {
		error = -ENOMEM;
		goto err_device_del;
	}

	spi_set_drvdata(spi, fpc);

	return 0;

err_device_del:
	device_del(&fpc->dev);
err_remove_cdev:
	cdev_del(&fpc->cdev);
err_power_off:
	regulator_bulk_disable(ARRAY_SIZE(fpc->supplies), fpc->supplies);
err_free_gpio:
	if (fpc->reset_gpio)
		gpiod_put(fpc->reset_gpio);
err_free_regulators:
	regulator_bulk_free(ARRAY_SIZE(fpc->supplies), fpc->supplies);
err_free_fpc:
	put_device(&fpc->dev);
err_free_minor:
	ida_simple_remove(&fpc_minor_ida, minor);
	return error;
}

static int fpc1000_spi_remove(struct spi_device *spi)
{
	struct fpc_data *fpc = spi_get_drvdata(spi);
	int minor = MINOR(fpc->dev.devt);

	device_del(&fpc->dev);
	cdev_del(&fpc->cdev);
	regulator_bulk_disable(ARRAY_SIZE(fpc->supplies), fpc->supplies);
	regulator_bulk_free(ARRAY_SIZE(fpc->supplies), fpc->supplies);
	if (fpc->reset_gpio)
		gpiod_put(fpc->reset_gpio);
	put_device(&fpc->dev);
	ida_simple_remove(&fpc_minor_ida, minor);
	return 0;
}

static int __maybe_unused fpc1000_suspend(struct device *dev)
{
	/* TODO handle sensor power here */
	return 0;
}

static int __maybe_unused fpc1000_resume(struct device *dev)
{
	/* TODO handle sensor power here */
	return 0;
}

static SIMPLE_DEV_PM_OPS(fpc1000_pm_ops, fpc1000_suspend, fpc1000_resume);

#ifdef CONFIG_OF
static const struct of_device_id fpc_of_match[] = {
	{ .compatible = "fpc,fpc1000" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, fpc_of_match);
#else
#define fpc_of_match NULL
#endif

static struct spi_driver fpc1000_spi_driver = {
	.driver = {
		.name = "fpc,fpc1000",
		.pm = &fpc1000_pm_ops,
		.of_match_table = of_match_ptr(fpc_of_match),
	},
	.probe =	fpc1000_spi_probe,
	.remove =	fpc1000_spi_remove
};

static int __init fpc1000_init(void)
{
	int error;

	fpc_class = class_create(THIS_MODULE, "fpc_sensor");
	if (IS_ERR(fpc_class)) {
		error = PTR_ERR(fpc_class);
		pr_err("failed to create fpc_sensor class: %d\n", error);
		return error;
	}

	fpc_major = register_chrdev(0, fpc_char_device_name, &fpc_fops);
	if (fpc_major < 0) {
		error = fpc_major;
		pr_err("failed to register char device: %d\n", error);
		goto err_destroy_class;
	}

	error = spi_register_driver(&fpc1000_spi_driver);
	if (error) {
		pr_err("failed to register FPC SPI driver: %d\n", error);
		goto err_unregister_chrdev;
	}

	init_waitqueue_head(&irq_wait_queue);

	return 0;

err_unregister_chrdev:
	unregister_chrdev(fpc_major, fpc_char_device_name);
err_destroy_class:
	class_destroy(fpc_class);
	return error;
}
module_init(fpc1000_init);

static void __exit fpc1000_exit(void)
{
	spi_unregister_driver(&fpc1000_spi_driver);
	unregister_chrdev(fpc_major, fpc_char_device_name);
	class_destroy(fpc_class);
}
module_exit(fpc1000_exit);

MODULE_AUTHOR("Fingerprint Cards AB <tech@fingerprints.com>");
MODULE_DESCRIPTION("FPC1000 touch sensor driver.");
MODULE_LICENSE("GPL v2");
