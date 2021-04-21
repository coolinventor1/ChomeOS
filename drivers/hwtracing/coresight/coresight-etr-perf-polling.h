/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright(C) 2021 Arm Limited. All rights reserved.
 * Author: Daniel Kiss <daniel.kiss at arm.com>
 */

#ifndef _CORESIGHT_ETM_PERF_POLLING_H
#define _CORESIGHT_ETM_PERF_POLLING_H

#include <linux/coresight.h>
#include <linux/perf_event.h>
#include "coresight-etm-perf.h"
#include "coresight-tmc.h"

#if defined(CONFIG_CORESIGHT_LINK_AND_SINK_TMC) || \
    defined(CONFIG_CORESIGHT_LINK_AND_SINK_TMC_MODULE)

void etr_perf_polling_init(void);
void etr_perf_polling_exit(void);
void etr_perf_polling_handle_register(struct perf_output_handle *handle,
				      void (*tmc_etr_reset_hw)(struct tmc_drvdata *drvdata));
void etr_perf_polling_handle_deregister(struct perf_output_handle *handle);
void etr_perf_polling_event_start(struct perf_event *event,
				  struct etm_event_data *etm_event_data,
				  struct perf_output_handle *ctx_handle);
void etr_perf_polling_event_stop(struct perf_event *event,
				 struct etm_event_data *etm_event_data);

extern const struct attribute_group coresight_tmc_polling_group;
#define CORESIGHT_TMP_POLLING_GROUP &coresight_tmc_polling_group,

#else /* !CONFIG_CORESIGHT_LINK_AND_SINK_TMC */
#define etr_perf_polling_init()
#define etr_perf_polling_exit()
#define etr_perf_polling_handle_register(...)
#define etr_perf_polling_handle_deregister(...)
#define etr_perf_polling_event_start(...)
#define etr_perf_polling_event_stop(...)
#define CORESIGHT_TMP_POLLING_GROUP
#endif

#endif
