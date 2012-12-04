/*
 * i2c-arbitrator.h - functions for the GPIO based i2c-arbitrator support
 *
 * Copyright (c) 2008-2009 Eurotech S.p.A. <info@eurotech.it>
 * Michael Lawnick <michael.lawnick.ext@nsn.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301 USA.
 */

#ifndef _LINUX_I2C_ARBITRATOR_H
#define _LINUX_I2C_ARBITRATOR_H

#ifdef __KERNEL__

enum {
	I2C_ARB_GPIO_AP,		/* AP claims i2c bus */
	I2C_ARB_GPIO_EC,		/* EC claims i2c bus */

	I2C_ARB_GPIO_COUNT,
};

/* I2C bus GPIO based arbitration information */
struct i2c_gpio_arbit {
	int			arb_gpios[I2C_ARB_GPIO_COUNT];

	/* Arbitration parameters */
	unsigned int		arbitrate;
	unsigned int		slew_delay_us;
	unsigned int		wait_retry_us;
	unsigned int		wait_free_us;
};

extern int i2c_bus_claim(struct i2c_gpio_arbit *i2c_arbit);

extern void i2c_bus_release(struct i2c_gpio_arbit *i2c_arbit);

#endif /* __KERNEL__ */

#endif /* _LINUX_I2C_ARBITRATOR_H */
