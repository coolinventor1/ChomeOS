/*
 * I2C bus GPIO based arbitrator helper functions.
 *
 * Copyright (c) 2012 Simon Glass <sjg@chromium.org>
 *
 * The arbitrator is a general purpose function which uses two GPIOs to
 * communicate with another device to claim/release an I2C bus.
 *
 * This file is licensed under the terms of the GNU General Public
 * License version 2. This program is licensed "as is" without any
 * warranty of any kind, whether express or implied.
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/i2c.h>
#include <linux/i2c-arbitrator.h>
#include <linux/of.h>
#include <linux/of_i2c.h>
#include <linux/gpio.h>

/*
 * If we have enabled arbitration on this bus, claim the i2c bus, using
 * the GPIO-based signalling protocol.
 */
int i2c_bus_claim(struct i2c_gpio_arbit *i2c_arbit)
{
	unsigned long stop_retry, stop_time;
	unsigned int gpio;

	if (!i2c_arbit->arbitrate)
		return 0;

	/* Start a round of trying to claim the bus */
	stop_time = jiffies + usecs_to_jiffies(i2c_arbit->wait_free_us) + 1;
	do {
		/* Indicate that we want to claim the bus */
		gpio_set_value(i2c_arbit->arb_gpios[I2C_ARB_GPIO_AP], 0);
		udelay(i2c_arbit->slew_delay_us);

		/* Wait for the EC to release it */
		stop_retry = jiffies +
			usecs_to_jiffies(i2c_arbit->wait_retry_us) + 1;
		while (time_before(jiffies, stop_retry)) {
			gpio = i2c_arbit->arb_gpios[I2C_ARB_GPIO_EC];
			if (gpio_get_value(gpio)) {
				/* We got it, so return */
				return 0;
			}

			usleep_range(50, 200);
		}

		/* It didn't release, so give up, wait, and try again */
		gpio_set_value(i2c_arbit->arb_gpios[I2C_ARB_GPIO_AP], 1);

		usleep_range(i2c_arbit->wait_retry_us,
					i2c_arbit->wait_retry_us * 2);
	} while (time_before(jiffies, stop_time));

	/* Give up, release our claim */
	gpio_set_value(i2c_arbit->arb_gpios[I2C_ARB_GPIO_AP], 1);
	udelay(i2c_arbit->slew_delay_us);

	return -EBUSY;
}
EXPORT_SYMBOL_GPL(i2c_bus_claim);

/*
 * If we have enabled arbitration on this bus, release the i2c bus, using
 * the GPIO-based signalling protocol.
 */
void i2c_bus_release(struct i2c_gpio_arbit *i2c_arbit)
{
	if (i2c_arbit->arbitrate) {
		/* Release the bus and wait for the EC to notice */
		gpio_set_value(i2c_arbit->arb_gpios[I2C_ARB_GPIO_AP], 1);
		udelay(i2c_arbit->slew_delay_us);
	}
}
EXPORT_SYMBOL_GPL(i2c_bus_release);


MODULE_AUTHOR(" Simon Glass <sjg@chromium.org>");
MODULE_DESCRIPTION("GPIO based arbitrator driver for I2C busses");
MODULE_LICENSE("GPL v2");
