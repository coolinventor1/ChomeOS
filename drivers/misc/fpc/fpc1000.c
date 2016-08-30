/**
 * Copyright (c) 2016 Fingerprint Cards AB <tech@fingerprints.com>
 *
 * All rights are reserved.
 * Proprietary and confidential.
 * Unauthorized copying of this file, via any medium is strictly prohibited.
 * Any use is subject to an appropriate license granted by Fingerprint Cards AB.
 *
 */

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/errno.h>
#include <linux/types.h>
#include <linux/fcntl.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/spi/spi.h>
#include <linux/irq.h>
#include <linux/interrupt.h>
#include <linux/gpio.h>
#include <linux/poll.h>
#include <linux/wait.h>
#include <linux/delay.h>
#include <linux/fdtable.h>
#include <linux/eventfd.h>

#include <linux/gpio/consumer.h>
#include <linux/regulator/consumer.h>

#include "fpc_ioctl.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Fingerprint Cards AB <tech@fingerprints.com>");
MODULE_DESCRIPTION("FPC1000 touch sensor driver.");

static long fpc1000_ioctl(struct file *filp, unsigned int ioctl_num, unsigned long ioctl_param);
static int fpc1000_suspend(struct device *dev);
static int fpc1000_resume(struct device *dev);
static int fpc1000_spi_probe(struct spi_device *spi);
static int fpc1000_spi_remove(struct spi_device *spi);

static int major_version = 0;
static struct device* device = NULL;
static struct class *class = NULL;
static struct spi_device *spi_device = NULL;

static int irq_number = -1;
static int reset_gpio = -1;
static int irq_gpio = -1;

static struct task_struct * userspace_task = NULL;
static struct file * eventfd_file = NULL;
static struct eventfd_ctx * eventfd_context = NULL;

static struct file_operations fpc_device_file_operations = {
	.unlocked_ioctl = fpc1000_ioctl,
};

#ifdef CONFIG_OF
static const struct of_device_id fpc_of_match[] = {
	{ .compatible = "fpc1000" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, fpc_of_match);
#endif

static struct spi_driver fpc1000_spi_driver = {
	.driver = {
		.name =     "fpc1000",
		.of_match_table = of_match_ptr(fpc_of_match),
	},
	.probe =    fpc1000_spi_probe,
	.remove =   fpc1000_spi_remove
};

static const struct dev_pm_ops fpc1000_pm_ops = {
	.suspend    = fpc1000_suspend,
	.resume     = fpc1000_resume,
};

static int setup_event_fd(int userspace_eventfd, int userspace_pid) {
	int result = -1;
	struct pid *vpid_user = NULL;
	vpid_user = find_vpid(userspace_pid);
	if(vpid_user != NULL)  {
		userspace_task = pid_task(vpid_user, PIDTYPE_PID);
		if(userspace_task != NULL) {
			rcu_read_lock();
			eventfd_file = fcheck_files(userspace_task->files, userspace_eventfd);
			rcu_read_unlock();
			if(eventfd_file != NULL) {
				if(eventfd_context != NULL) {
					eventfd_ctx_put(eventfd_context);
				}
				eventfd_context = eventfd_ctx_fileget(eventfd_file);
				if (eventfd_context != NULL) {
					result = 0;
				}
			}
		}
	}
	return result;
}

static void notify_userspace_irq_event(void) {
	if(eventfd_context != NULL) {
		eventfd_signal(eventfd_context, 1);
	}
}

#if 0
static int request_gpio_irq(struct spi_device *spi) {
	int result = -1;
	/*struct device *dev = &spi->dev;

	const void *irq_property = of_get_property(dev->of_node, "fpc,gpio_irq",   NULL);
	if(irq_property == NULL) {
		printk(KERN_ERR "f:%s, l:%d\n", __FUNCTION__, __LINE__);
	} else {
		irq_gpio = be32_to_cpup(irq_property);*/
		result = gpio_request(32, "fpc,gpio_irq");
		if(result == 0) {
			result = gpio_direction_input(irq_gpio);
		}
	//}

	if(result != 0) {
		irq_gpio = -1;
	}
	return result;
}
#endif

static irqreturn_t fpc1000_irq_handler(int irq, void *_dev)
{
	printk(KERN_ERR "f:%s, l:%d\n", __FUNCTION__, __LINE__);
	notify_userspace_irq_event();

	return IRQ_HANDLED;
}

#if 0
static int fpc1000_setup_irq(struct spi_device *spi) {
	int result = -1;

	result = request_gpio_irq(spi);
	if(result == 0) {
		irq_number = gpio_to_irq(irq_gpio);
		if (request_irq(irq_number, (irq_handler_t) fpc1000_irq_handler, IRQF_TRIGGER_RISING,
					"fpc1000_irq_handler", NULL) ) {
			irq_number = -1;
			printk(KERN_ERR "f:%s, l:%d\n", __FUNCTION__, __LINE__);
		} else {
			disable_irq(irq_number);
			result = 0;
		}

	}
	return result;
}
#endif

#if 0
static void fpc1000_hw_reset(void) {
	/*gpio_set_value(reset_gpio, 1);
	usleep_range(100,200);
	gpio_set_value(reset_gpio, 0);
	usleep_range(200,300);
	gpio_set_value(reset_gpio, 1);
	usleep_range(5000,5100);*/
}
#endif

#if 0
static int request_gpio_reset(struct spi_device *spi) {
	int result = -1;
	/*struct device *dev = &spi->dev;

	const void *reset_property = of_get_property(dev->of_node, "fpc,gpio_reset",   NULL);
	if(reset_property == NULL) {
		printk(KERN_ERR "f:%s, l:%d\n", __FUNCTION__, __LINE__);
	} else {
		reset_gpio = be32_to_cpup(reset_property);*/
		result = gpio_request(33, "fpc,gpio_reset");
		if(result == 0) {
			result = gpio_direction_output(reset_gpio, 1);
		}
	//}

	if(result != 0) {
		printk(KERN_ERR "f:%s, l:%d\n", __FUNCTION__, __LINE__);
		reset_gpio = -1;
	}

	return result;
}
#endif

static int fpc1000_suspend(struct device *dev) {
	//@TODO handle sensor power here
	return 0;
}

static int fpc1000_resume(struct device *dev) {
	//@TODO handle sensor power here
	return 0;
}

static int fpc1000_spi_writeread(uint8_t *buf, int len);
static void fpc1000_get_hwid(struct spi_device *spi)
{
	u8 *tx = devm_kzalloc(&spi->dev, 3, GFP_KERNEL);

	memcpy(tx, "\xfc\x0\x0", 3);
	fpc1000_spi_writeread(tx, 3);
	dev_info(&spi->dev, "%*ph\n", 3, tx);
}

#define FPC_NUM_SUPPLIES	2

struct fpc_data {
	struct spi_device *spi;

	struct regulator_bulk_data supplies[FPC_NUM_SUPPLIES];
	struct gpio_desc *reset_gpio;
};

static int fpc1000_power_on(struct fpc_data *fpc)
{
	int error;

	if (fpc->reset_gpio)
		gpiod_set_value_cansleep(fpc->reset_gpio, 1);

	error = regulator_bulk_enable(ARRAY_SIZE(fpc->supplies), fpc->supplies);
	if (error) {
		dev_err(&fpc->spi->dev,
			"failed to enable regulators: %d\n", error);
		return error;
	}

	msleep(100);

	if (fpc->reset_gpio)
		gpiod_set_value_cansleep(fpc->reset_gpio, 0);

	return 0;
}

static int fpc1000_spi_probe(struct spi_device *spi)
{
	struct fpc_data *fpc;
	int error;

dev_err(&spi->dev, "XXX %s\n", __func__);

	fpc = devm_kzalloc(&spi->dev, sizeof(*fpc), GFP_KERNEL);
	if (!fpc)
		return -ENOMEM;

	fpc->spi = spi;

	spi_device = spi; // FIXME

	fpc->supplies[0].supply = "vdd";
	fpc->supplies[1].supply = "vddio";

	error = devm_regulator_bulk_get(&spi->dev,
					ARRAY_SIZE(fpc->supplies),
					fpc->supplies);
	if (error) {
		dev_err(&spi->dev, "couldn't get regulators: %d\n", error);
		return error;
	}

	fpc->reset_gpio = devm_gpiod_get_optional(&spi->dev,
						  "reset", GPIOD_OUT_LOW);
	if (IS_ERR(fpc->reset_gpio)) {
		error = PTR_ERR(fpc->reset_gpio);
		dev_err(&spi->dev, "Failed to acquire reset gpio: %d\n", error);
		return error;
	}

	error = fpc1000_power_on(fpc);
	if (error) {
		dev_err(&spi->dev, "failed to power on chip: %d\n", error);
		return error;
	}

	fpc1000_get_hwid(spi);

	error = devm_request_irq(&spi->dev, spi->irq, fpc1000_irq_handler,
				 0, "fpc1000", fpc);
	if (error) {
		dev_err(&spi->dev, "failed to request irq %d: %d",
			spi->irq, error);
		return error;
	}

	disable_irq(spi->irq);

#if 0
	result = fpc1000_setup_irq(spi);
	if(result == 0) {
		result = request_gpio_reset(spi);
		if(result == 0) {
			fpc1000_hw_reset();
		}
	}
#endif
	return 0;
}

static int fpc1000_spi_remove(struct spi_device *spi)
{
	kfree(spi_get_drvdata(spi));
	if(reset_gpio != -1) {
		gpio_free(reset_gpio);
		reset_gpio = -1;
	}

	if(irq_number != -1) {
		free_irq(irq_number, NULL);
		irq_number = -1;
	}

	if(irq_gpio != -1) {
		gpio_free(irq_gpio);
		irq_gpio = -1;
	}

	spi_device = NULL;
	return 0;
}

static int fpc1000_spi_writeread(uint8_t *buf, int len) {
	if(spi_device == NULL) {
		printk(KERN_ERR "f:%s, l:%d\n", __FUNCTION__, __LINE__);
		return -1;
	} else {
		struct spi_transfer transfer = {
			.rx_buf = buf,
			.tx_buf = buf,
			.len = len,
		};
		spi_sync_transfer(spi_device, &transfer,1);
	}
	return 0;
}

static fpc_result_t fpc1000_ioctl_spi_writeread (fpc_ioctl_buffer_t* buffer) {
	fpc_result_t result = FPC_ERROR;
	int missing = 0;
	uint8_t* accessbytes = kmalloc(sizeof(uint8_t)*buffer->len, GFP_KERNEL);
	if(accessbytes != NULL) {
		missing = copy_from_user(accessbytes, buffer->data, buffer->len);
		if (missing == 0) {
			if(fpc1000_spi_writeread(accessbytes, buffer->len) == 0) {
				missing = copy_to_user(buffer->data, accessbytes, buffer->len);
				if (missing == 0) {
					result = FPC_OK;
				} else {
					result = FPC_COPY_TO_USER_FAILED;
				}
			} else {
				result = FPC_SPI_ERROR;
			}
		} else {
			result = FPC_COPY_FROM_USER_FAILED;
		}
		kfree(accessbytes);
	} else {
		result = FPC_OUT_OF_MEM;
	}
	return result;
}

static fpc_result_t fpc1000_ioctl_set_irq_handler (fpc_user_info_t* fpc_user_info) {
	fpc_result_t result = FPC_SET_EVENT_HANDLER_FAILED;
	if(setup_event_fd(fpc_user_info->eventfd, fpc_user_info->pid) == 0) {
		enable_irq(irq_number);
		result = FPC_OK;
	}
	return result;
}

static void fpc1000_ioctl_remove_irq_handler (void) {
	disable_irq(irq_number);
	if(eventfd_context != NULL) {
		eventfd_ctx_put(eventfd_context);
		eventfd_context = NULL;
	}
	userspace_task = NULL;
	eventfd_file = NULL;
}


static long fpc1000_ioctl(struct file *filp, unsigned int ioctl_num, unsigned long ioctl_param) {
	fpc_result_t result = FPC_ERROR;
	if(ioctl_num == IOCTL_FPC_SPI_WRITEREAD) {
		result = fpc1000_ioctl_spi_writeread ((fpc_ioctl_buffer_t*)ioctl_param);
	} else if(ioctl_num == IOCTL_FPC_SET_IRQ_HANDLER) {
		result = fpc1000_ioctl_set_irq_handler ((fpc_user_info_t*)ioctl_param);
	} else if (ioctl_num == IOCTL_FPC_REMOVE_IRQ_HANDLER) {
		fpc1000_ioctl_remove_irq_handler();
		result = FPC_OK;
	} else if(ioctl_num == IOCTL_FPC_SLEEP) {
		//@TODO handle sensor power here
	} else {
		result = FPC_UNKOWN_IOCTL_NBR;
	}
	return result;
}

static int fpc1000_create_chardev(void) {
	int version = register_chrdev(0, DEVICE_NAME, &fpc_device_file_operations);
	if (version >= 0) {
		class = class_create(THIS_MODULE, DEVICE_CLASS);
		if (class == NULL) {
			unregister_chrdev(version, DEVICE_NAME);
			printk(KERN_ERR "f:%s, l:%d\n", __FUNCTION__, __LINE__);
		} else {
			device = device_create(class, NULL, MKDEV(version, 0), NULL, DEVICE_NAME);
			if (device == NULL) {
				class_destroy(class);
				unregister_chrdev(version, DEVICE_NAME);
				printk(KERN_ERR "f:%s, l:%d\n", __FUNCTION__, __LINE__);
			}
		}
	}
	return version;
}

int fpc1000_init(void) {
	int result = -1;
	major_version = fpc1000_create_chardev();
	if (major_version < 0) {
		printk(KERN_ERR "f:%s, l:%d\n",__FUNCTION__, __LINE__);
		return -1;
	}
	result = spi_register_driver(&fpc1000_spi_driver);
	if(result != 0) {
		device_destroy(class, MKDEV(major_version, 0));
		class_destroy(class);
		unregister_chrdev(major_version, DEVICE_NAME);
		printk(KERN_ERR "f:%s, l:%d\n",__FUNCTION__, __LINE__);
	}

	return result;
}

void fpc1000_exit(void) {
	if(eventfd_context != NULL) {
		eventfd_ctx_put(eventfd_context);
		eventfd_context = NULL;
		userspace_task = NULL;
		eventfd_file = NULL;
	}
	spi_unregister_driver(&fpc1000_spi_driver);
	device_destroy(class, MKDEV(major_version, 0));
	class_destroy(class);
	unregister_chrdev(major_version, DEVICE_NAME);
	major_version = 0;
	device = NULL;
	class = NULL;
}

module_init(fpc1000_init);
module_exit(fpc1000_exit);
