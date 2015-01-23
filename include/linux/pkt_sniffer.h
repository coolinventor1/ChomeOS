/*
 * Linn packet sniffer driver interface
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
#ifndef __PKT_SNIFFER_H
#define __PKT_SNIFFER_H

/* Commands for the pattern string */
#define PTN_CMD_DONTCARE    0
#define PTN_CMD_MATCH       1
#define PTN_CMD_COPY        2
#define PTN_CMD_MATCHSTAMP  3
#define PTN_CMD_COPYDONE    4

/* Creates an entry for the pattern string.
 * An entry consists of a command byte and a data byte
*/
#define MAKE_PTN_ENTRY(cmd, data) (((((int)cmd) & 0xff) << 8) | (data & 0xff))
/* Gets the cmd and data portion of a pattern string entry */
#define PTNENTRY_CMD(val)        (((val) >> 8) & 0xff)
#define PTNENTRY_DATA(val)       ((val) & 0xff)

/* Generic Netlink commands */
enum {
	SNF_CMD_UNSPEC,
	SNF_CMD_START,          /* start the sniffer */
	SNF_CMD_STOP,           /* stop the sniffer */
	SNF_CMD_SETPATTERN,     /* set the command pattern */
	SNF_CMD_NUMRECAVAIL,    /* number of pending match events */
	SNF_CMD_MATCHEVENT,     /* match event notification */
	SNF_CMD_PTNMAXCMDS,     /* max number of commands supported */
	SNF_CMD_MAXMATCHBYTES,  /* max number of bytes in match event */
	__SNF_CMD_MAX
};
#define SNF_CMD_MAX (__SNF_CMD_MAX - 1)

/* Generic Netlink attributes */
enum {
	SNF_ATTR_UNSPEC,
	SNF_ATTR_PTNMAXCMDS,    /* max number of commands supported */
	SNF_ATTR_PATTERN,       /* nested attribute containing commands */
	SNF_ATTR_NUMRECAVAIL,   /* number of pending match events */
	SNF_ATTR_MATCHEVENT,    /* nested attribute for a match event */
	SNF_ATTR_MAXMATCHBYTES, /* max bytes in a match event */
	__SNF_ATTR_MAX
};
#define SNF_ATTR_MAX (__SNF_ATTR_MAX - 1)

/* Attributes that are included in the nested attribute
 * for the command string
 */
enum {
	SNF_ATTR_PTN_UNSPEC,
	SNF_ATTR_PTN_ENTRY,    /* command entry containing a command id */
	__SNF_ATTR_PTN_MAX     /* and data byte */
};
#define SNF_ATTR_PTN_MAX (__SNF_ATTR_PTN_MAX - 1)

/* Attributes included in the nested attribute
 * of a match event notification
 */
enum {
	SNF_ATTR_MATCH_UNSPEC,
	SNF_ATTR_MATCH_TS,      /* timestamp (returned with a match event) */
	SNF_ATTR_MATCH_PKTBYTE, /* packet data (returned with a match event) */
	__SNF_ATTR_MATCH_MAX
};
#define SNF_ATTR_MATCH_MAX (__SNF_ATTR_MATCH_MAX - 1)

/* Family version */
#define SNF_GNL_VERSION 1

/* Multicast group name */
#define SNF_EVENT_GRP    "snf_evt_grp"

#endif
