/*
 * Copyright (c) 2016 Fuzhou Rockchip Electronics Co., Ltd
 *
 * This file is dual-licensed: you can use it either under the terms
 * of the GPL or the X11 license, at your option. Note that this dual
 * licensing only applies to this file, and not this project as a
 * whole.
 *
 *  a) This library is free software; you can redistribute it and/or
 *     modify it under the terms of the GNU General Public License as
 *     published by the Free Software Foundation; either version 2 of the
 *     License, or (at your option) any later version.
 *
 *     This library is distributed in the hope that it will be useful,
 *     but WITHOUT ANY WARRANTY; without even the implied warranty of
 *     MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *     GNU General Public License for more details.
 *
 * Or, alternatively,
 *
 *  b) Permission is hereby granted, free of charge, to any person
 *     obtaining a copy of this software and associated documentation
 *     files (the "Software"), to deal in the Software without
 *     restriction, including without limitation the rights to use,
 *     copy, modify, merge, publish, distribute, sublicense, and/or
 *     sell copies of the Software, and to permit persons to whom the
 *     Software is furnished to do so, subject to the following
 *     conditions:
 *
 *     The above copyright notice and this permission notice shall be
 *     included in all copies or substantial portions of the Software.
 *
 *     THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 *     EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 *     OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 *     NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 *     HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 *     WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 *     FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 *     OTHER DEALINGS IN THE SOFTWARE.
 */

#ifndef _DT_BINDINGS_DRAM_ROCKCHIP_RK3399_H
#define _DT_BINDINGS_DRAM_ROCKCHIP_RK3399_H

#define DDR3_800D		0
#define DDR3_800E		1
#define DDR3_1066E		2
#define DDR3_1066F		3
#define DDR3_1066G		4
#define DDR3_1333F		5
#define DDR3_1333G		6
#define DDR3_1333H		7
#define DDR3_1333J		8
#define DDR3_1600G		9
#define DDR3_1600H		10
#define DDR3_1600J		11
#define DDR3_1600K		12
#define DDR3_1866J		13
#define DDR3_1866K		14
#define DDR3_1866L		15
#define DDR3_1866M		16
#define DDR3_2133K		17
#define DDR3_2133L		18
#define DDR3_2133M		19
#define DDR3_2133N		20
#define DDR3_DEFAULT		21
#define DDR_DDR2		22
#define DDR_LPDDR		23
#define DDR_LPDDR2		24

#define DDR3_DS_34ohm		(1 << 1)
#define DDR3_DS_40ohm		0x0

#define DDR3_ODT_DIS		0
#define DDR3_ODT_40ohm		((1 << 2) | (1 << 6))
#define DDR3_ODT_60ohm		(1 << 2)
#define DDR3_ODT_120ohm		(1 << 6)

#define LP2_DS_34ohm		0x1
#define LP2_DS_40ohm		0x2
#define LP2_DS_48ohm		0x3
#define LP2_DS_60ohm		0x4
#define LP2_DS_68_6ohm		0x5
#define LP2_DS_80ohm		0x6
#define LP2_DS_120ohm		0x7

#define LP3_DS_34ohm		0x1
#define LP3_DS_40ohm		0x2
#define LP3_DS_48ohm		0x3
#define LP3_DS_60ohm		0x4
#define LP3_DS_80ohm		0x6
#define LP3_DS_34D_40U		0x9
#define LP3_DS_40D_48U		0xa
#define LP3_DS_34D_48U		0xb

#define LP3_ODT_DIS		0
#define LP3_ODT_60ohm		1
#define LP3_ODT_120ohm		2
#define LP3_ODT_240ohm		3

#define LP4_PDDS_40ohm		(0x6 << 3)
#define LP4_PDDS_48ohm		(0x5 << 3)
#define LP4_PDDS_60ohm		(0x4 << 3)
#define LP4_PDDS_80ohm		(0x3 << 3)
#define LP4_PDDS_120ohm		(0x2 << 3)
#define LP4_PDDS_240ohm		(0x1 << 3)

#define LP4_DQ_ODT_40ohm	(0x6 << 0)
#define LP4_DQ_ODT_48ohm	(0x5 << 0)
#define LP4_DQ_ODT_60ohm	(0x4 << 0)
#define LP4_DQ_ODT_80ohm	(0x3 << 0)
#define LP4_DQ_ODT_120ohm	(0x2 << 0)
#define LP4_DQ_ODT_240ohm	(0x1 << 0)
#define LP4_DQ_ODT_DIS		0

#define LP4_CA_ODT_40ohm	(0x6 << 4)
#define LP4_CA_ODT_48ohm	(0x5 << 4)
#define LP4_CA_ODT_60ohm	(0x4 << 4)
#define LP4_CA_ODT_80ohm	(0x3 << 4)
#define LP4_CA_ODT_120ohm	(0x2 << 4)
#define LP4_CA_ODT_240ohm	(0x1 << 4)
#define LP4_CA_ODT_DIS		(0x0 << 4)

#define PHY_DRV_ODT_Hi_Z	0x0
#define PHY_DRV_ODT_240		0x1
#define PHY_DRV_ODT_120		0x8
#define PHY_DRV_ODT_80		0x9
#define PHY_DRV_ODT_60		0xc
#define PHY_DRV_ODT_48		0xd
#define PHY_DRV_ODT_40		0xe
#define PHY_DRV_ODT_34_3	0xf

#endif /* _DT_BINDINGS_DRAM_ROCKCHIP_RK3399_H */
