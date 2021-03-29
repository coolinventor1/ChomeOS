/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Logging helpers.
 *
 * Copyright (C) 2021 Google, Inc.
 *
 * Author: Abhishek Bhardwaj <abhishekbh@chromium.org>
 */

#ifndef PENSIEVE_LOG_H_
#define PENSIEVE_LOG_H_

#include <linux/kernel.h>

#include "pensieve_common.h"

/*
static void log_info(const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);
	pr_info("%s: ", DRIVER_NAME);
	vprintk(fmt, args);
	va_end(args);
}

static void log_err(const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);
	pr_err("%s: ", DRIVER_NAME);
	vprintk(fmt, args);
	va_end(args);
}

#ifndef pr_info
#define pr_info(fmt, args...) log_info(fmt, ##args)
#endif

#ifndef pr_err
#define pr_err(fmt, args...) log_err(fmt, ##args)
#endif
*/

#endif
