/*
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

#ifndef __NCI_WPT_TYPES_H
#define __NCI_WPT_TYPES_H

#include "type_support.h"

#define WPT_WITH_ADDRESS_IN_PAYLOAD  0
#define WPT_WITH_DATA_IN_PAYLOAD     1

#define WPT_CONFIG_IDX_RD_EN_BIT                 0
#define WPT_CONFIG_IDX_WR_EN_BIT                 1
#define WPT_CONFIG_IDX_WDATA_EN_BIT              2
#define WPT_CONFIG_IDX_TRACE_WDATA_OR_ADDR_N_BIT 3
#define WPT_CONFIG_IDX_RESERVED_BIT              4  /* bits 4:15 are reserved */
#define WPT_CONFIG_IDX_TRACE_MIN_HITS_BIT        16 /* bits 16:31 */

typedef struct nci_wpt_config_options_s {
	uint8_t  rd_enable;             /** Set WP for read request */
	uint8_t  wr_enable;             /** Set WP for write request */
	uint8_t  wdata_enable;          /** Set conditional WP for write request */
	uint8_t  trace_wdata_or_addr_n; /** 0 : trace with Address, or 1 : trace with data in payload field */
	uint16_t min_hit_count;         /** Number of hits to skip */
	uint32_t lower_addr;            /** WP lower address */
	uint32_t upper_addr;            /** WP upper address */
	uint32_t wdata_val;             /** WP data match value, wdata_enable must be enabled */
	uint32_t wdata_mask;            /** WP data mask, wdata_enable must be enabled*/
} nci_wpt_config_options_t;


#endif /* __NCI_WPT_TYPES_H */
