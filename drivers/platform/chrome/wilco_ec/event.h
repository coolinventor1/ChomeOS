/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Wilco EC event notification ioctl() command
 *
 * Copyright 2019 Google LLC
 *
 * This is a separate header from event.c so that the user of the ioctl system
 * call has access to the command code WILCO_EVENT_IOCTL_CMD.
 */

/* Chosen from ioctl-number.txt, this major number looks fairly unused */
#define WILCO_EVENT_MAJOR_NUM	0xD5
#define WILCO_EVENT_IOCTL_CMD	_IOR(WILCO_EVENT_MAJOR_NUM, 0, char *)
