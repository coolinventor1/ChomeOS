// SPDX-License-Identifier: GPL-2.0
// Copyright (C) 2019 Intel Corporation
#include <linux/clk.h>
#include <linux/clkdev.h>
#include <linux/gpio.h>
#include <linux/kernel.h>
#include <linux/pci.h>

#include <media/ipu-isys.h>

#include "ipu.h"

#define OV8856_LANES       4
#define OV8856_I2C_ADDRESS 0x10
#define DW9714_I2C_ADDRESS 0xc

static struct ipu_isys_csi2_config ov8856_csi2_cfg_1 = {
	.nlanes = OV8856_LANES,
	.port = 1,
};

static struct ipu_isys_csi2_config ov8856_csi2_cfg_2 = {
	.nlanes = OV8856_LANES,
	.port = 2,
};

static struct ipu_isys_subdev_info ov8856_sd_1_1 = {
	.csi2 = &ov8856_csi2_cfg_1,
	.i2c = {
	.board_info = {
		I2C_BOARD_INFO("ov8856", OV8856_I2C_ADDRESS),
	},
	.i2c_adapter_id = 13,
	}
};

static struct ipu_isys_subdev_info dw9714_sd_1 = {
	.i2c = {
		.board_info = {
			I2C_BOARD_INFO("dw9714", DW9714_I2C_ADDRESS),
		},
		.i2c_adapter_id = 13,
	}
};

static struct ipu_isys_subdev_info ov8856_sd_1_2 = {
	.csi2 = &ov8856_csi2_cfg_1,
	.i2c = {
	.board_info = {
		I2C_BOARD_INFO("ov8856", OV8856_I2C_ADDRESS),
	},
	.i2c_adapter_id = 14,
	}
};

static struct ipu_isys_subdev_info dw9714_sd_2 = {
	.i2c = {
		.board_info = {
			I2C_BOARD_INFO("dw9714", DW9714_I2C_ADDRESS),
		},
		.i2c_adapter_id = 14,
	}
};

static struct ipu_isys_subdev_info ov8856_sd_2_1 = {
	.csi2 = &ov8856_csi2_cfg_2,
	.i2c = {
	.board_info = {
		I2C_BOARD_INFO("ov8856", OV8856_I2C_ADDRESS),
	},
	.i2c_adapter_id = 15,
	}
};

static struct ipu_isys_subdev_info ov8856_sd_2_2 = {
	.csi2 = &ov8856_csi2_cfg_2,
	.i2c = {
	.board_info = {
		I2C_BOARD_INFO("ov8856", OV8856_I2C_ADDRESS),
	},
	.i2c_adapter_id = 16,
	}
};

static struct ipu_isys_clk_mapping clk_mapping[] = {
	{ CLKDEV_INIT(NULL, NULL, NULL), NULL }
};

static struct ipu_isys_subdev_pdata pdata = {
	.subdevs = (struct ipu_isys_subdev_info *[]) {
		&ov8856_sd_1_1,
		&ov8856_sd_1_2,
		&dw9714_sd_1,
		&dw9714_sd_2,
		&ov8856_sd_2_1,
		&ov8856_sd_2_2,
		NULL,
	},
	.clk_map = clk_mapping,
};

static void ipu6_quirk(struct pci_dev *pci_dev)
{
	pci_dev->dev.platform_data = &pdata;
}
DECLARE_PCI_FIXUP_EARLY(PCI_VENDOR_ID_INTEL, IPU_PCI_ID, ipu6_quirk);
