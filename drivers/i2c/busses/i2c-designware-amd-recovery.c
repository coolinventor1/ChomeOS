// SPDX-License-Identifier: GPL-2.0

#include <linux/delay.h>
#include <linux/io.h>
#include <linux/kernel.h>

#include "i2c-designware-core.h"

#define ACPIMMIO_AOAC_I2C_BASE			0xfed81e4a
#define ACPIMMIO_AOAC_I2C_SIZE			0x08

/* AOAC I2C Control register offsets */
#define ACPIMMIO_AOAC_I2C0_CONTROL		0x00
#define ACPIMMIO_AOAC_I2C1_CONTROL		0x02
#define ACPIMMIO_AOAC_I2C2_CONTROL		0x04
#define ACPIMMIO_AOAC_I2C3_CONTROL		0x06

/* AOAC I2C State register offsets */
#define ACPIMMIO_AOAC_I2C0_STATE		0x01
#define ACPIMMIO_AOAC_I2C1_STATE		0x03
#define ACPIMMIO_AOAC_I2C2_STATE		0x05
#define ACPIMMIO_AOAC_I2C3_STATE		0x07

/* AOAC I2C Control register PwrOnDev bit */
#define ACPIMMIO_AOAC_CONTROL_PWR_ON_DEV_BIT	BIT(3)

/* AOAC I2C State register PwrRstBState and RefClkOkState bits */
#define ACPIMMIO_AOAC_STATE_PWR_RST_STATE	BIT(0)
#define ACPIMMIO_AOAC_STATE_RST_CLK_OK_STATE	BIT(1)

static const struct aoac_i2c_offsets {
	uint8_t control;
	uint8_t state;
} aoac_i2c_offsets[] = {
	{ ACPIMMIO_AOAC_I2C0_CONTROL, ACPIMMIO_AOAC_I2C0_STATE },
	{ ACPIMMIO_AOAC_I2C1_CONTROL, ACPIMMIO_AOAC_I2C1_STATE },
	{ ACPIMMIO_AOAC_I2C2_CONTROL, ACPIMMIO_AOAC_I2C2_STATE },
	{ ACPIMMIO_AOAC_I2C3_CONTROL, ACPIMMIO_AOAC_I2C3_STATE },
};

static bool is_aoac_i2c_power_on(const void __iomem *addr)
{
	uint8_t byte;
	uint8_t msk;

	byte = ioread8(addr);
	msk = ACPIMMIO_AOAC_STATE_PWR_RST_STATE |
		ACPIMMIO_AOAC_STATE_RST_CLK_OK_STATE;

	return (byte & msk) == msk;
}

static void aoac_i2c_power_on(void __iomem *addr, bool on)
{
	uint8_t byte;

	byte = ioread8(addr);
	if (on)
		byte |= ACPIMMIO_AOAC_CONTROL_PWR_ON_DEV_BIT;
	else
		byte &= ~ACPIMMIO_AOAC_CONTROL_PWR_ON_DEV_BIT;

	iowrite8(byte, addr);
}

static void wait_for_aoac_i2c_power(void __iomem *base_addr, bool expected)
{
	bool actual;
	bool done;

	do {
		udelay(100);
		done = true;
		for (int i = 0; i < ARRAY_SIZE(aoac_i2c_offsets); i++) {
			actual = is_aoac_i2c_power_on(
				base_addr + aoac_i2c_offsets[i].state);
			done &= (actual == expected);
		}
	} while (!done);
}

int i2c_dw_amd_recover_bus_quirk(struct i2c_adapter *adap)
{
	void __iomem *aoac_i2c_mmio_addr =
		ioremap(ACPIMMIO_AOAC_I2C_BASE, ACPIMMIO_AOAC_I2C_SIZE);
	if (!aoac_i2c_mmio_addr)
		return -ENOMEM;

	for (int i = 0; i < ARRAY_SIZE(aoac_i2c_offsets); i++) {
		aoac_i2c_power_on(
			aoac_i2c_mmio_addr + aoac_i2c_offsets[i].control, false);
	}
	wait_for_aoac_i2c_power(aoac_i2c_mmio_addr, false);

	for (int i = 0; i < ARRAY_SIZE(aoac_i2c_offsets); i++) {
		aoac_i2c_power_on(
			aoac_i2c_mmio_addr + aoac_i2c_offsets[i].control, true);
	}
	wait_for_aoac_i2c_power(aoac_i2c_mmio_addr, true);

	iounmap(aoac_i2c_mmio_addr);

	return 0;
}
