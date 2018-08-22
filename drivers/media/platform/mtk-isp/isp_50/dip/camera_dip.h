// SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note
/*
 * Copyright (C) 2015 MediaTek Inc.
 * Author: Holmes Chiou <holmes.chiou@mediatek.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#ifndef __CAMERA_DIP_H
#define __CAMERA_DIP_H

#include "mtk-img-ipi.h"

enum frame_state {
	FRAME_STATE_INIT	= 0,
	FRAME_STATE_COMPOSING,
	FRAME_STATE_RUNNING,
	FRAME_STATE_DONE,
	FRAME_STATE_STREAMOFF,
	FRAME_STATE_ERROR
};


/**
 * mtk_dip_enqueue - enqueue to dip driver
 *
 * @pdev:	DIP platform device
 * @img_ipi_frameparam:	frame parameters
 *
 * Enqueue a frame to dip driver.
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int	mtk_dip_enqueue(struct platform_device *pdev,
			struct img_ipi_frameparam *frameparams);

/**
 * mtk_dip_register_cb -
 *
 * @pdev:	DIP platform device
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int mtk_dip_register_cb(struct platform_device *pdev,
			struct platform_device *v4l2_pdev,
			void (*func)(void*, struct platform_device*));


/**
 * mtk_dip_open -
 *
 * @pdev:	DIP platform device
 * @img_ipi_frameparam:	frame parameters
 *
 * Enqueue a frame to dip driver.
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int mtk_dip_open(struct platform_device *pdev);


/**
 * mtk_dip_release -
 *
 * @pdev:	DIP platform device
 * @img_ipi_frameparam:	frame parameters
 *
 * Enqueue a frame to dip driver.
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int mtk_dip_release(struct platform_device *pdev);


/**
 * mtk_dip_streamon -
 *
 * @pdev:	DIP platform device
 * @img_ipi_frameparam:	frame parameters
 *
 * Enqueue a frame to dip driver.
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int mtk_dip_streamon(struct platform_device *pdev, u16 id);


/**
 * mtk_dip_streamoff -
 *
 * @pdev:	DIP platform device
 * @img_ipi_frameparam:	frame parameters
 *
 * Enqueue a frame to dip driver.
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int mtk_dip_streamoff(struct platform_device *pdev, u16 id);


#endif /* __CAMERA_DIP_H */

