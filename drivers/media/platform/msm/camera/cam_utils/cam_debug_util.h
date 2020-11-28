/* SPDX-License-Identifier: GPL-2.0-only */
/* Copyright (c) 2017-2020, The Linux Foundation. All rights reserved.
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

#ifndef _CAM_DEBUG_UTIL_H_
#define _CAM_DEBUG_UTIL_H_

#define CAM_GROUPS_ID_BASE	(0)
/* Camera(SW) Core Group, Debug mask (0x3F, 6 bits << 0) */
#define CAM_SYNC_ID	(CAM_GROUPS_ID_BASE + 0)
#define CAM_CORE_ID		(CAM_SYNC_ID + 1)
#define CAM_CRM_ID		(CAM_SYNC_ID + 2)
#define CAM_CMM_ID		(CAM_SYNC_ID + 3)
#define CAM_SMMU_ID		(CAM_SYNC_ID + 4)
#define CAM_UTIL_ID		(CAM_SYNC_ID + 5)

/* ISP Group, Debug mask (0xFC0, 6 bits << 6) */
#define CAM_ISP_IF_ID	(CAM_UTIL_ID + 1)
#define CAM_CSIPHY_ID		(CAM_ISP_IF_ID + 1)
#define CAM_CSID_ID		(CAM_ISP_IF_ID + 2)
#define CAM_PPI_ID		(CAM_ISP_IF_ID + 3)
#define CAM_IFE_ID		(CAM_ISP_IF_ID + 4)
#define CAM_VFE_ID		(CAM_ISP_IF_ID + 5)

/* ICP Group, Debug mask (0x1F000, 5 bits << 12) */
#define CAM_ICP_ID	(CAM_VFE_ID + 1)
#define CAM_A5_ID		(CAM_ICP_ID + 1)
#define CAM_BPS_ID		(CAM_ICP_ID + 2)
#define CAM_IPE_ID		(CAM_ICP_ID + 3)
#define CAM_HFI_ID		(CAM_ICP_ID + 3)

/* CPAS Group, Debug mask (0x60000, 2 bits << 17) */
#define CAM_CPAS_ID	(CAM_HFI_ID + 1)
#define CAM_CDM_ID		(CAM_CPAS_ID + 1)

/* JPEG Group, Debug mask (0x1C0000, 3 bit << 18) */
#define CAM_JPEG_IF_ID	(CAM_CDM_ID + 1)
#define CAM_JDMA_ID		(CAM_JPEG_IF_ID + 2)
#define CAM_JENC_ID		(CAM_JPEG_IF_ID + 3)

/* LRME Group, Debug mask (0x100000, 1 bit << 21) */
#define CAM_LRME_ID	(CAM_JENC_ID + 1)

/* FD Group, Debug mask (0x200000, 1 bit << 22) */
#define CAM_FD_ID	(CAM_LRME_ID + 1)

/* Serial bus Group, Debug mask (0x7800000, 4 bits << 23) */
#define CAM_SIO_ID	(CAM_FD_ID + 1)
#define CAM_CCI_ID		(CAM_SIO_ID + 1)
#define CAM_I2C_ID		(CAM_SIO_ID + 2)
#define CAM_SPI_ID		(CAM_SIO_ID + 3)

/* Sensor Group, Debug mask (0x3F8000000, 7 bits << 27) */
#define CAM_RES_ID	(CAM_SPI_ID + 1)
#define CAM_SENSOR_ID		(CAM_RES_ID + 1)
#define CAM_EEPROM_ID		(CAM_RES_ID + 2)
#define CAM_ACTUATOR_ID		(CAM_RES_ID + 3)
#define CAM_FLASH_ID		(CAM_RES_ID + 4)
#define CAM_IR_LED_ID		(CAM_RES_ID + 5)
#define CAM_OIS_ID		(CAM_RES_ID + 6)

/* Interrupt Group, Debug mask (0x400000000, 1 bits << 34 ) */
#define CAM_IRQ_CTRL_ID	(CAM_OIS_ID + 1)

/* Performance Group, Debug mask (0x800000000, 1 bit << 35) */
#define CAM_PERF_ID	(CAM_IRQ_CTRL_ID + 1)

/* Hypervisor Group, Debug mask (0x1000000000, 1 bit << 36) */
#define CAM_HYP_ID	(CAM_PERF_ID + 1)

/* Context Group, Debug mask (0x2000000000, 1 bit << 37) */
#define CAM_CTXT_ID	(CAM_HYP_ID + 1)

/* Debug ID masks */
#define CAM_SYNC	BIT(CAM_SYNC_ID)
#define CAM_CORE	BIT(CAM_CORE_ID)
#define CAM_CRM 	BIT(CAM_CRM_ID)
#define CAM_CMM 	BIT(CAM_CMM_ID)
#define CAM_SMMU	BIT(CAM_SMMU_ID)
#define CAM_UTIL	BIT(CAM_UTIL_ID)
#define CAM_ISP 	BIT(CAM_ISP_IF_ID)
#define CAM_CSIPHY	BIT(CAM_CSIPHY_ID)
#define CAM_CSID	BIT(CAM_CSID_ID)
#define CAM_PPI 	BIT(CAM_PPI_ID)
#define CAM_IFE 	BIT(CAM_IFE_ID)
#define CAM_VFE 	BIT(CAM_VFE_ID)
#define CAM_ICP 	BIT(CAM_ICP_ID)
#define CAM_A5		BIT(CAM_A5_ID)
#define CAM_BPS		BIT(CAM_BPS_ID)
#define CAM_IPE		BIT(CAM_IPE_ID)
#define CAM_HFI 	BIT(CAM_HFI_ID)
#define CAM_CPAS	BIT(CAM_CPAS_ID)
#define CAM_CDM 	BIT(CAM_CDM_ID)
#define CAM_JPEG	BIT(CAM_JPEG_IF_ID)
#define CAM_JDMA	BIT(CAM_JDMA_ID)
#define CAM_JENC	BIT(CAM_JENC_ID)
#define CAM_LRME	BIT(CAM_LRME_ID)
#define CAM_FD		BIT(CAM_FD_ID)
#define CAM_SIO		BIT(CAM_SIO_ID)
#define CAM_CCI		BIT(CAM_CCI_ID)
#define CAM_I2C		BIT(CAM_I2C_ID)
#define CAM_SPI		BIT(CAM_SPI_ID)
#define CAM_RES 	BIT(CAM_RES_ID)
#define CAM_SENSOR	BIT(CAM_SENSOR_ID)
#define CAM_EEPROM	BIT(CAM_EEPROM_ID)
#define CAM_ACTUATOR	BIT(CAM_ACTUATOR_ID)
#define CAM_FLASH	BIT(CAM_FLASH_ID)
#define CAM_IR_LED	BIT(CAM_IR_LED_ID)
#define CAM_OIS 	BIT(CAM_OIS_ID)
#define CAM_IRQ_CTRL	BIT(CAM_IRQ_CTRL_ID)
#define CAM_PERF	BIT(CAM_PERF_ID)
#define CAM_HYP 	BIT(CAM_HYP_ID)
#define CAM_CTXT 	BIT(CAM_CTXT_ID)

#define STR_BUFFER_MAX_LENGTH  1024

/*
 *  cam_debug_log()
 *
 * @brief     :  Get the Module name from module ID and print
 *               respective debug logs
 *
 * @module_id :  Respective Module ID which is calling this function
 * @func      :  Function which is calling to print logs
 * @line      :  Line number associated with the function which is calling
 *               to print log
 * @fmt       :  Formatted string which needs to be print in the log
 *
 */
void cam_debug_log(u64 module_id, const char *func, const int line,
		   const char *fmt, ...);

/*
 * cam_get_module_name()
 *
 * @brief     :  Get the module name from module ID
 *
 * @module_id :  Module ID which is using this function
 */
const char *cam_get_module_name(u64 module_id);

/*
 * CAM_ERR
 * @brief    :  This Macro will print error logs
 *
 * @__module :  Respective module id which is been calling this Macro
 * @fmt      :  Formatted string which needs to be print in log
 * @args     :  Arguments which needs to be print in log
 */
#define CAM_ERR(__module, fmt, args...)                            \
	pr_err("CAM_ERR: %s: %s: %d " fmt "\n",                     \
		cam_get_module_name(__module), __func__,  __LINE__, ##args)
/*
 * CAM_WARN
 * @brief    :  This Macro will print warning logs
 *
 * @__module :  Respective module id which is been calling this Macro
 * @fmt      :  Formatted string which needs to be print in log
 * @args     :  Arguments which needs to be print in log
 */
#define CAM_WARN(__module, fmt, args...)                           \
	pr_warn("CAM_WARN: %s: %s: %d " fmt "\n",                     \
		cam_get_module_name(__module), __func__,  __LINE__, ##args)
/*
 * CAM_INFO
 * @brief    :  This Macro will print Information logs
 *
 * @__module :  Respective module id which is been calling this Macro
 * @fmt      :  Formatted string which needs to be print in log
 * @args     :  Arguments which needs to be print in log
 */
#define CAM_INFO(__module, fmt, args...)                           \
	pr_info("CAM_INFO: %s: %s: %d " fmt "\n",                     \
		cam_get_module_name(__module), __func__,  __LINE__, ##args)

/*
 * CAM_INFO_RATE_LIMIT
 * @brief    :  This Macro will print info logs with ratelimit
 *
 * @__module :  Respective module id which is been calling this Macro
 * @fmt      :  Formatted string which needs to be print in log
 * @args     :  Arguments which needs to be print in log
 */
#define CAM_INFO_RATE_LIMIT(__module, fmt, args...)                 \
	pr_info_ratelimited("CAM_INFO: %s: %s: %d " fmt "\n",            \
		cam_get_module_name(__module), __func__,  __LINE__, ##args)

/*
 * CAM_INFO_RATE_LIMIT_CUSTOM
 * @brief    :  This Macro will print info logs with custom ratelimit
 *
 * @__module :  Respective module id which is been calling this Macro
 * @interval :  Time interval in seconds
 * @burst    :  No of logs to print in interval time
 * @fmt      :  Formatted string which needs to be print in log
 * @args     :  Arguments which needs to be print in log
 */
#define CAM_INFO_RATE_LIMIT_CUSTOM(__module, interval, burst, fmt, args...) \
	({								\
		static DEFINE_RATELIMIT_STATE(_rs,			\
			(interval * HZ),				\
			burst);						\
		if (__ratelimit(&_rs))					\
			pr_info("CAM_INFO: %s: %s: %d " fmt "\n",	\
				cam_get_module_name(__module), __func__,\
				__LINE__, ##args);			\
	})

/*
 * CAM_DBG
 * @brief    :  This Macro will print debug logs when enabled using GROUP
 *
 * @__module :  Respective module id which is been calling this Macro
 * @fmt      :  Formatted string which needs to be print in log
 * @args     :  Arguments which needs to be print in log
 */
#define CAM_DBG(__module, fmt, args...)                            \
	cam_debug_log(__module, __func__, __LINE__, fmt, ##args)

/*
 * CAM_ERR_RATE_LIMIT
 * @brief    :  This Macro will print error print logs with ratelimit
 */
#define CAM_ERR_RATE_LIMIT(__module, fmt, args...)                 \
	pr_err_ratelimited("CAM_ERR: %s: %s: %d " fmt "\n",            \
		cam_get_module_name(__module), __func__,  __LINE__, ##args)

/*
 * CAM_ERR_RATE_LIMIT_CUSTOM
 * @brief    :  This Macro will print error logs with custom ratelimit
 *
 * @__module :  Respective module id which is been calling this Macro
 * @interval :  Time interval in seconds
 * @burst    :  No of logs to print in interval time
 * @fmt      :  Formatted string which needs to be print in log
 * @args     :  Arguments which needs to be print in log
 */
#define CAM_ERR_RATE_LIMIT_CUSTOM(__module, interval, burst, fmt, args...) \
	({								\
		static DEFINE_RATELIMIT_STATE(_rs,			\
			(interval * HZ),				\
			burst);						\
		if (__ratelimit(&_rs))					\
			pr_err("CAM_ERR: %s: %s: %d " fmt "\n",		\
				cam_get_module_name(__module), __func__,\
				__LINE__, ##args);			\
	})

#endif /* _CAM_DEBUG_UTIL_H_ */
