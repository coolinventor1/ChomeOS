// SPDX-License-Identifier: GPL-2.0-only
/* Copyright (c) 2017-2019, The Linux Foundataion. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/io.h>
#include <linux/module.h>

#include "cam_debug_util.h"

static uint debug_mdl;
module_param(debug_mdl, uint, 0644);

struct cam_modules_dbg_t {
	u8 index;
	const char *ascii;
};

static const struct cam_modules_dbg_t cam_mod_dbg[] = {
	{ .index = 0,			.ascii = "CAMERA"	},
	{ .index = CAM_SYNC_ID,		.ascii = "SYNC"		},
	{ .index = CAM_CORE_ID,		.ascii = "CORE"		},
	{ .index = CAM_CRM_ID,		.ascii = "REQ"		},
	{ .index = CAM_CMM_ID,		.ascii = "MEM"		},
	{ .index = CAM_SMMU_ID,		.ascii = "SMMU"		},
	{ .index = CAM_UTIL_ID,		.ascii = "UTIL"		},
	{ .index = CAM_ISP_IF_ID,	.ascii = "ISP_IF"	},
	{ .index = CAM_CSIPHY_ID,	.ascii = "CSIPHY"	},
	{ .index = CAM_CSID_ID,		.ascii = "CSID"		},
	{ .index = CAM_PPI_ID,		.ascii = "PPI"		},
	{ .index = CAM_IFE_ID,		.ascii = "IFE"		},
	{ .index = CAM_VFE_ID,		.ascii = "VFE"		},
	{ .index = CAM_ICP_ID,		.ascii = "ICP"		},
	{ .index = CAM_A5_ID,		.ascii = "A5"		},
	{ .index = CAM_BPS_ID,		.ascii = "BPS"		},
	{ .index = CAM_IPE_ID,		.ascii = "IPE"		},
	{ .index = CAM_HFI_ID,		.ascii = "HFI"		},
	{ .index = CAM_CPAS_ID,		.ascii = "CPAS"		},
	{ .index = CAM_CDM_ID,		.ascii = "CDM"		},
	{ .index = CAM_JPEG_IF_ID,	.ascii = "JPEG_IF"	},
	{ .index = CAM_JDMA_ID,		.ascii = "JENC"		},
	{ .index = CAM_JENC_ID,		.ascii = "JDEC"		},
	{ .index = CAM_LRME_ID,		.ascii = "LRME"		},
	{ .index = CAM_FD_ID,		.ascii = "FD"		},
	{ .index = CAM_SIO_ID,		.ascii = "SIO"		},
	{ .index = CAM_CCI_ID,		.ascii = "CCI"		},
	{ .index = CAM_I2C_ID,		.ascii = "I2C"		},
	{ .index = CAM_SPI_ID,		.ascii = "SPI"		},
	{ .index = CAM_RES_ID,		.ascii = "RES"		},
	{ .index = CAM_SENSOR_ID,	.ascii = "SENSOR"	},
	{ .index = CAM_EEPROM_ID,	.ascii = "EEPROM"	},
	{ .index = CAM_ACTUATOR_ID,	.ascii = "ACTUATOR"	},
	{ .index = CAM_FLASH_ID,	.ascii = "FLASH"	},
	{ .index = CAM_IR_LED_ID,	.ascii = "IR_LED"	},
	{ .index = CAM_OIS_ID,		.ascii = "OIS"		},
	{ .index = CAM_IRQ_CTRL_ID,	.ascii = "IRQ_CTRL"	},
	{ .index = CAM_PERF_ID,		.ascii = "PERF"		},
	{ .index = CAM_HYP_ID,		.ascii = "HYP"		},
	{ .index = CAM_CTXT_ID,		.ascii = "CTXT"		},
};

const char *cam_get_module_name(u64 module_id)
{
	u8 offs = 0;

	while (module_id) {
		module_id >>= 1;
		offs++;
	}

	if (offs < ARRAY_SIZE(cam_mod_dbg))
		return cam_mod_dbg[offs].ascii;

	return cam_mod_dbg[0].ascii;
}

void cam_debug_log(u64 module_id, const char *func, const int line,
		   const char *fmt, ...)
{
	char str_buffer[STR_BUFFER_MAX_LENGTH];
	va_list args;

	va_start(args, fmt);

	if (debug_mdl & module_id) {
		vsnprintf(str_buffer, STR_BUFFER_MAX_LENGTH, fmt, args);
		pr_info("CAM_DBG: %s: %s: %d: %s\n",
			cam_get_module_name(module_id),
			func, line, str_buffer);
		va_end(args);
	}
}
