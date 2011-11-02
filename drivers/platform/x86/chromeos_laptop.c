/*
 *  chromeos_laptop.c - Driver to instantiate Chromebook platform devices.
 *
 *  Copyright (C) 2011 The Chromium OS Authors
 *
 *  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
 */
#include <linux/i2c.h>
#include <linux/i2c/cyapa.h>
#include <linux/module.h>
#include <linux/pci.h>


/**************************************************************************/
/**                    Setup for EDISON EVT board                          **/
/**************************************************************************/
#undef USE_ACPI_GPIO
#define EDISON_TOUCHPAD_GPIO        3    /* GPIO pin */
#define EDISON_TOUCHPAD_GPIO_INVERT 1    /* Invert input to GPIO */
#define EDISON_TOUCHPAD_IRQ         15   /* MADT override 15 to IOAPIC IRQ23 */
#define EDISON_TOUCHPAD_I2C_BUS     15   /* I2C bus */
#define EDISON_TOUCHPAD_I2C_ADDR    0x67 /* I2C address */

#define EDISON_PM_BASE   0x400
#define EDISON_GPIO_BASE 0x500

static struct i2c_client *edison_i2c_client;
/**************************************************************************/


static int bus = EDISON_TOUCHPAD_I2C_BUS;
module_param(bus, int, S_IRUGO);
MODULE_PARM_DESC(bus, "i2c bus number for peripheral bus");


/* Hack to setup Intel Tigerpoint GPIO as native function */

static void edison_gpio_setup(int gpio)
{
	struct pci_dev *pcidev = pci_get_bus_and_slot(0, PCI_DEVFN(0x1f, 0x0));
	if (pcidev) {
		u32 gpi_route;
		/* Route to nothing */
		pci_read_config_dword(pcidev, 0xb8, &gpi_route);
		gpi_route &= ~(3 << (gpio * 2));
		pci_write_config_dword(pcidev, 0xb8, gpi_route);
	}

	/* Disable pin as GPIO */
	outl(inl(EDISON_GPIO_BASE) & ~(1 << gpio), EDISON_GPIO_BASE);
}

static struct cyapa_platform_data cyapa_i2c_platform_data = {
	.gen				= CYAPA_GEN3,
	.smbus				= true,
	.irq_gpio			= -1,
};

static struct i2c_board_info __initdata cyapa_device = {
	I2C_BOARD_INFO(CYAPA_I2C_NAME, EDISON_TOUCHPAD_I2C_ADDR),
	.irq		= EDISON_TOUCHPAD_IRQ,
	.platform_data	= &cyapa_i2c_platform_data,
};

static int __init chromeos_laptop_init(void)
{
	struct i2c_adapter *adapter;

	edison_gpio_setup(EDISON_TOUCHPAD_GPIO);

	adapter = i2c_get_adapter(bus);
	if (adapter) {
		edison_i2c_client = i2c_new_device(adapter, &cyapa_device);
		i2c_put_adapter(adapter);
	}

	if (edison_i2c_client == NULL) {
		printk(KERN_ERR "%s: device not found at %d-%02x\n", __func__,
		       EDISON_TOUCHPAD_I2C_BUS, EDISON_TOUCHPAD_I2C_ADDR);
		return -ENODEV;
	}

	return 0;
}

static void __exit chromeos_laptop_exit(void)
{
	if (edison_i2c_client) {
		i2c_unregister_device(edison_i2c_client);
		edison_i2c_client = NULL;
	}
}

module_init(chromeos_laptop_init);
module_exit(chromeos_laptop_exit);

MODULE_DESCRIPTION("Chrome OS Laptop");
MODULE_AUTHOR("chromium.org");
MODULE_LICENSE("GPL");
