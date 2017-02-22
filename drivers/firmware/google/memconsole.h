/*
 * memconsole.h
 *
 * Internal headers of the memory based BIOS console.
 *
 * Copyright 2014 Google Inc.
 */

#ifndef __FIRMWARE_GOOGLE_MEMCONSOLE_H
#define __FIRMWARE_GOOGLE_MEMCONSOLE_H

/*
 * memconsole_setup
 *
 * Initialize the memory console from raw (virtual) base
 * address and length.
 */
void memconsole_setup(void *baseaddr, size_t length);

/*
 * memconsole_sysfs_init
 *
 * Update memory console length and create binary file
 * for firmware object.
 */
int memconsole_sysfs_init(void);

/* memconsole_exit
 *
 * Unmap the console buffer.
 */
void memconsole_exit(void);

#endif /* __FIRMWARE_GOOGLE_MEMCONSOLE_H */
