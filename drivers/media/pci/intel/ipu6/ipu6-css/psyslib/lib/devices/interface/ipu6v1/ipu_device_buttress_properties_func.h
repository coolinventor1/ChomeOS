/**
* Support for Intel Camera Imaging ISP subsystem.
 * Copyright (c) 2010 - 2018, Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
*/

#ifndef __IPU_DEVICE_BUTTRESS_PROPERTIES_FUNC_H
#define __IPU_DEVICE_BUTTRESS_PROPERTIES_FUNC_H


#include "storage_class.h"
#include "type_support.h"
#include "assert_support.h"
#include "ipu_device_buttress_properties_struct.h"

#define IPU_DEVICE_BUTTRESS_STREAM2GEN_NUMBER_OF_SETS 4
#define IPU_DEVICE_BUTTRESS_REG_SIZE 4 /* Bytes */

STORAGE_CLASS_INLINE unsigned int
ipu_device_buttress_stream2gen_hptr_reg_addr(const unsigned int set_number)
{
	assert(set_number < IPU_DEVICE_BUTTRESS_STREAM2GEN_NUMBER_OF_SETS);

	return IPU_DEVICE_BUTTRESS_STREAM2GEN_HPTR_SET0 +
			(set_number * IPU_DEVICE_BUTTRESS_REG_SIZE);
}

STORAGE_CLASS_INLINE unsigned int
ipu_device_buttress_stream2gen_tptr_reg_addr(const unsigned int set_number)
{
	assert(set_number < IPU_DEVICE_BUTTRESS_STREAM2GEN_NUMBER_OF_SETS);

	return IPU_DEVICE_BUTTRESS_STREAM2GEN_TPTR_SET0 +
			(set_number * IPU_DEVICE_BUTTRESS_REG_SIZE);
}

STORAGE_CLASS_INLINE unsigned int
ipu_device_buttress_stream2gen_sync_reg_addr(const unsigned int set_number)
{
	assert(set_number < IPU_DEVICE_BUTTRESS_STREAM2GEN_NUMBER_OF_SETS);

	return IPU_DEVICE_BUTTRESS_STREAM2GEN_SYNC_SET0 +
			(set_number * IPU_DEVICE_BUTTRESS_REG_SIZE);
}

STORAGE_CLASS_INLINE unsigned int
ipu_device_buttress_stream2gen_consumer_sync_addr_reg_addr(const unsigned int set_number)
{
	assert(set_number < IPU_DEVICE_BUTTRESS_STREAM2GEN_NUMBER_OF_SETS);

	return IPU_DEVICE_BUTTRESS_STREAM2GEN_CONSUMER_SYNC_ADDR_SET0 +
			(set_number * IPU_DEVICE_BUTTRESS_REG_SIZE);
}

STORAGE_CLASS_INLINE unsigned int
ipu_device_buttress_stream2gen_consumer_tptr_addr_reg_addr(const unsigned int set_number)
{
	assert(set_number < IPU_DEVICE_BUTTRESS_STREAM2GEN_NUMBER_OF_SETS);

	return IPU_DEVICE_BUTTRESS_STREAM2GEN_CONSUMER_TPTR_ADDR_SET0 +
			(set_number * IPU_DEVICE_BUTTRESS_REG_SIZE);
}

STORAGE_CLASS_INLINE unsigned int
ipu_device_buttress_stream2gen_producer_hptr_addr_reg_addr(const unsigned int set_number)
{
	assert(set_number < IPU_DEVICE_BUTTRESS_STREAM2GEN_NUMBER_OF_SETS);

	return IPU_DEVICE_BUTTRESS_STREAM2GEN_PRODUCER_HPTR_ADDR_SET0 +
			(set_number * IPU_DEVICE_BUTTRESS_REG_SIZE);
}

STORAGE_CLASS_INLINE unsigned int
ipu_device_buttress_stream2gen_str_ifc_cfg_reg_addr(void)
{
	return IPU_DEVICE_BUTTRESS_STREAM2GEN_STR_IFC_CFG;
}


#endif /* __IPU_DEVICE_BUTTRESS_PROPERTIES_FUNC_H */
