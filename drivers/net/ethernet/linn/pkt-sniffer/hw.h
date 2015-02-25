/*
 * Ethernet Mii packet sniffer driver
 *  - register map
 *
 * Copyright (C) 2015 Linn Products Ltd
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2
 * as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * Written by:
 * Stathis Voukelatos <stathis.voukelatos@linn.co.uk>
 */
#ifndef _ETHER_SNIFFER_HW_H_
#define _ETHER_SNIFFER_HW_H_

#include <linux/bitops.h>

/* Registers */
#define INTERRUPT_ENABLE        0x00
#define SET_INTERRUPT_ENABLE    0x04
#define CLEAR_INTERRUPT_ENABLE  0x08
#define INTERRUPT_STATUS        0x0c
#define TX_FIFO_DAT             0x10
#define RX_FIFO_DAT             0x14
#define TX_FIFO_OCC             0x18
#define RX_FIFO_OCC             0x1c
#define TX_SNIFFER_ENABLE       0x20
#define RX_SNIFFER_ENABLE       0x24

/* IRQ register bits */
#define TX_DATA_IRQ_BIT         BIT(0)
#define RX_DATA_IRQ_BIT         BIT(1)
#define TX_FULL_IRQ_BIT         BIT(2)
#define RX_FULL_IRQ_BIT         BIT(3)

/* Enable register bits */
#define ENABLE_BIT              BIT(0)

#endif

