/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright(C) 2020 Arm Limited. All rights reserved.
 * Author: Daniel Kiss <daniel.kiss@arm.com>
 */

#ifndef _CORESIGHT_ETM_PERF_POLLING_H
#define _CORESIGHT_ETM_PERF_POLLING_H

#include <linux/perf_event.h>
#include "coresight-etm-perf.h"

void etm_perf_polling_init(void);
void etm_perf_polling_exit(void);
void etm_perf_polling_handle_register(struct perf_output_handle *handle);
void etm_perf_polling_handle_deregister(struct perf_output_handle *handle);
void etm_perf_polling_event_start(struct perf_event *event,
				  struct etm_event_data *etm_event_data,
				  struct perf_output_handle *ctx_handle);
void etm_perf_polling_event_stop(struct perf_event *event);

#endif
