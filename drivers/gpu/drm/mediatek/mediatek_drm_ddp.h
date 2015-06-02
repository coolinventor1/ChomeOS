/*
 * Copyright (c) 2015 MediaTek Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef _MEDIATEK_DRM_DDP_H_
#define _MEDIATEK_DRM_DDP_H_

void mediatek_ddp_main_path_setup(struct device *dev);
void ext_disp_path_setup(struct device *dev);

void mediatek_ddp_clock_on(struct device *dev);


#endif

