/*
 * Support for Intel Camera Imaging ISP subsystem.
 * Copyright (c) 2010 - 2016, Intel Corporation.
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

#ifndef __IA_CSS_CPD_COMPONENT_TYPES_DEP_H
#define __IA_CSS_CPD_COMPONENT_TYPES_DEP_H

/** @file
 * This file contains datastructure related to generation of CPD file
 */

#include "type_support.h"

/** Module Data Directory  = Directory Header + Directory Entry (0..n)
 * CSE Layout Version: 1.7 - 7.3.2 Sub-Partition Directory Header
 */
typedef struct {
	/**< Must be 0x44504324 ("$CPD") for this version */
	uint32_t	header_marker;
	uint32_t	number_of_entries;
	/**< Version 2: 0x2 (2) CSE Layout 1.7 */
	uint8_t		header_version;
	/**< Must be 1 for this version */
	uint8_t		entry_version;
	/**< Version 2: 0x14 (20) CSE Layout 1.7 */
	uint8_t		header_length;
	/**< Version 2: was checksum */
	uint8_t		rsvd;
	/**< Version 2: ascii short name for the sub-partition */
	uint32_t	sub_partition_name;
	/**< Version 2: CRC32 checksum of entire CPD structure (Header and Entries ) */
	uint32_t	crc32_checksum;
} ia_css_directory_header_component_t;

#endif /* __IA_CSS_CPD_COMPONENT_TYPES_DEP_H */
