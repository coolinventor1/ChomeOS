/*************************************************************************
 * Copyright (C) 2015 Hideep, Inc.
 * anthony.kim@hideep.com
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 *************************************************************************/

#ifndef _LINUX_HIDEEP_DBG_H
#define _LINUX_HIDEEP_DBG_H

/* Device Driver <==> Application */
/* lseek(), write(), read() command */
#define HIDEEP_RELEASE_FLAG				0x8000
#define HIDEEP_VR_ADDR_LEN				0xFFFF
//#define HIDEEP_READ_WRITE_VR			0xF000
#define HIDEEP_I2C_BYPASS	            0x20000000

#define MAX_VR_BUFF  					1024
#define MAX_RAW_SIZE					7369	// max tx * max rx * 2 + 8 + 1, 1 is magin size

#endif /* _LINUX_HIDEEP_DBG_H */
