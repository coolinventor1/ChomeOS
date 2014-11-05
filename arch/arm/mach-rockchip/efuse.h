/* mach-rockchip/efuse.c
 *
 * Copyright (c) 2014 Rockchip Electronics Co. Ltd.
 * Author: Jianqun Xu<jay.xu@rock-chips.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * modify it under the terms of the GNU General Public License version 2 as
 */

#ifndef _EFUSE_H_
#define _EFUSE_H_

/* eFuse controller register */
#define EFUSE_A_SHIFT		(6)
#define EFUSE_A_MASK		(0x3FF)
#define EFUSE_PGENB		(1 << 3)
#define EFUSE_LOAD		(1 << 2)
#define EFUSE_STROBE		(1 << 1)
#define EFUSE_CSB		(1 << 0)

#define REG_EFUSE_CTRL		(0x0000)
#define REG_EFUSE_DOUT		(0x0004)

#endif
