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

#ifndef __DEV_API_WPT_TYPES_H
#define __DEV_API_WPT_TYPES_H

#include "nci_wpt_types.h"
#include "type_support.h"

struct dev_api_wpt_wp_config {
		uint32_t dev_id;
		uint32_t wp_id;
		nci_wpt_config_options_t config;
};

#define WPT_SUCCESS 0
#define WPT_ERROR -1

#endif /* __DEV_API_WPT_TYPES_H */
