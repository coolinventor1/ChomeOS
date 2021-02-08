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

#ifndef MTK_CMDQ_DEBUG_H
#define MTK_CMDQ_DEBUG_H

void mtk_cmdq_dbg_init(struct platform_device *pdev);

#define mtk_cmdq_dbg(fmt, ...) pr_info("[cmdq] " fmt, ##__VA_ARGS__)

#define mtk_cmdq_err(fmt, ...) pr_err("[cmdq] error " fmt, ##__VA_ARGS__)

#endif /* MTK_CMDQ_DEBUG_H */
