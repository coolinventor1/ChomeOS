/*
 *  chromeos_laptop.c - Driver to instantiate Chromebook platform devices.
 *
 *  Copyright (C) 2011 The Chromium OS Authors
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
 */
#include <linux/i2c.h>
#include <linux/i2c/cyapa.h>
#include <linux/module.h>


/**************************************************************************/
/**                    Setup for LUMPY EVT board                         **/
/**************************************************************************/
#undef USE_ACPI_GPIO
#define LUMPY_TOUCHPAD_IRQ         15   /* MADT override 15 to IOAPIC IRQ23 */
#define LUMPY_TOUCHPAD_I2C_ADDR    0x67 /* I2C address */

static struct i2c_client *lumpy_i2c_client;
/**************************************************************************/


static int bus = -1;
module_param(bus, int, S_IRUGO);
MODULE_PARM_DESC(bus, "i2c bus number for peripheral bus");
static struct i2c_board_info __initdata cyapa_device = {
	I2C_BOARD_INFO(CYAPA_I2C_NAME, LUMPY_TOUCHPAD_I2C_ADDR),
	.irq		= LUMPY_TOUCHPAD_IRQ,
};

static int __init chromeos_laptop_init(void)
{
	struct i2c_adapter *adapter;

	adapter = i2c_get_adapter(bus);
	if (adapter) {
		lumpy_i2c_client = i2c_new_device(adapter, &cyapa_device);
		i2c_put_adapter(adapter);
	}

	if (lumpy_i2c_client == NULL) {
		printk(KERN_ERR "%s: device not found at %d-%02x\n", __func__,
		       bus, LUMPY_TOUCHPAD_I2C_ADDR);
		return -ENODEV;
	}

	return 0;
}

static void __exit chromeos_laptop_exit(void)
{
	if (lumpy_i2c_client) {
		i2c_unregister_device(lumpy_i2c_client);
		lumpy_i2c_client = NULL;
	}
}

module_init(chromeos_laptop_init);
module_exit(chromeos_laptop_exit);

MODULE_DESCRIPTION("Chrome OS Laptop");
MODULE_AUTHOR("bleung@chromium.org");
MODULE_LICENSE("GPL");
