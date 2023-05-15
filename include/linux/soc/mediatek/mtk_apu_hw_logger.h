/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef __HW_LOGGER_H__
#define __HW_LOGGER_H__

#include <linux/remoteproc/mtk_apu.h>
#include <linux/remoteproc/mtk_apu_config.h>

int mtk_apu_hw_logger_config_init(struct mtk_apu *apu);
int mtk_apu_hw_logger_ipi_init(struct mtk_apu *apu);
int mtk_apu_hw_logger_deep_idle_enter_pre(struct mtk_apu *apu);
int mtk_apu_hw_logger_deep_idle_enter_post(struct mtk_apu *apu);
int mtk_apu_hw_logger_deep_idle_leave(struct mtk_apu *apu);
void mtk_apu_hw_log_level_ipi_handler(void *data, unsigned int len, void *priv);
void mtk_apu_hw_register_apu_ipi_send(struct mtk_apu *apu,
	int (*func)(struct mtk_apu*, u32, void*, u32, u32));

#endif /* __HW_LOGGER_H__ */
