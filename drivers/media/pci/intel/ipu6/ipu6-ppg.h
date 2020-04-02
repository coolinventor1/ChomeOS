/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (C) 2018 Intel Corporation
 */

#ifndef IPU6_PPG_H
#define IPU6_PPG_H

#include "ipu-psys.h"

/*
 * Starting from '2' so that if someone passes true or false we will
 * see it.
 */
enum IPU_SCHED_LIST {
	IPU_SCHED_START_LIST	= 2,
	IPU_SCHED_STOP_LIST
};

int ipu_psys_ppg_get_bufset(struct ipu_psys_kcmd *kcmd,
			    struct ipu_psys_ppg *kppg);
struct ipu_psys_kcmd *ipu_psys_ppg_get_stop_kcmd(struct ipu_psys_ppg *kppg);

void ipu_psys_scheduler_remove_kppg(struct ipu_psys_ppg *kppg,
				    enum IPU_SCHED_LIST type);
void ipu_psys_scheduler_add_kppg(struct ipu_psys_ppg *kppg,
				 enum IPU_SCHED_LIST type);

int ipu_psys_ppg_start(struct ipu_psys_ppg *kppg);
int ipu_psys_ppg_resume(struct ipu_psys_ppg *kppg);
int ipu_psys_ppg_stop(struct ipu_psys_ppg *kppg);
int ipu_psys_ppg_suspend(struct ipu_psys_ppg *kppg);
void ipu_psys_ppg_complete(struct ipu_psys *psys, struct ipu_psys_ppg *kppg);
bool ipu_psys_ppg_enqueue_bufsets(struct ipu_psys_ppg *kppg);

#endif /* IPU6_PPG_H */
