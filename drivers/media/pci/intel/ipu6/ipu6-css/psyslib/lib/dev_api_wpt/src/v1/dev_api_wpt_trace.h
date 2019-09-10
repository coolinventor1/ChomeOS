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

#ifndef __DEV_API_WPT_TRACE_H
#define __DEV_API_WPT_TRACE_H

#include "ia_css_trace.h"

#define DEV_API_WPT_TRACE_LEVEL_DEFAULT	1
#define DEV_API_WPT_TRACE_LEVEL_DEBUG	2

/* Set to default level if no level is defined */
#ifndef DEV_API_WPT_TRACE_LEVEL
#define DEV_API_WPT_TRACE_LEVEL	DEV_API_WPT_TRACE_LEVEL_DEBUG
#endif /* DEV_API_WPT_TRACE_LEVEL */

/* DEV_API_WPT Module tracing backend is mapped to TUNIT tracing for target platforms */
#ifdef __HIVECC
#	ifndef HRT_CSIM
#		define DEV_API_WPT_TRACE_METHOD IA_CSS_TRACE_METHOD_TRACE
#	else
#		define DEV_API_WPT_TRACE_METHOD IA_CSS_TRACE_METHOD_NATIVE
#	endif
#else
#	define DEV_API_WPT_TRACE_METHOD IA_CSS_TRACE_METHOD_NATIVE
#endif

#define DEV_API_WPT_TRACE_LEVEL_INFO	IA_CSS_TRACE_LEVEL_ENABLED
#define DEV_API_WPT_TRACE_LEVEL_WARNING	IA_CSS_TRACE_LEVEL_ENABLED
#define DEV_API_WPT_TRACE_LEVEL_ERROR	IA_CSS_TRACE_LEVEL_ENABLED

#if (DEV_API_WPT_TRACE_LEVEL == DEV_API_WPT_TRACE_LEVEL_DEFAULT)
#	define DEV_API_WPT_TRACE_LEVEL_VERBOSE		IA_CSS_TRACE_LEVEL_DISABLED
#elif (DEV_API_WPT_TRACE_LEVEL == DEV_API_WPT_TRACE_LEVEL_DEBUG)
#	define DEV_API_WPT_TRACE_LEVEL_VERBOSE		IA_CSS_TRACE_LEVEL_ENABLED
#else
#	error "WPT trace level not defined!"
#endif /* DEV_API_WPT_TRACE_LEVEL */

#endif /* __DEV_API_WPT_TRACE_H */

