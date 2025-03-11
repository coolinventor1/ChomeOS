/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_REALPATH_H
#define _LINUX_REALPATH_H

char *tomoyo_realpath_from_path(const struct path *path);

#define PR_INFO_DEBUG(fmt,...) \
	do { \
		if (current->debug) { \
			pr_info("pid=%d, " fmt, current->pid, ##__VA_ARGS__); \
		} \
	} while(false); \

#define PR_INFO_FILE(f, fmt,...) \
	do { \
		char *str = NULL; \
		if (f) { \
			str = tomoyo_realpath_from_path(&(f->f_path)); \
			if (str) \
				pr_info("pid=%d, file=%s " fmt, current->pid, str, ##__VA_ARGS__); \
		} \
	} while(false); \

#define PR_INFO_FILE_DEBUG(f, fmt,...) \
	do { \
		if (current->debug) { \
			PR_INFO_FILE(f, fmt, ##__VA_ARGS__); \
		} \
	} while(false); \

#define PR_INFO_FILE_SPECIAL(f, fmt,...) \
	do { \
		if (current->pid == 1 || current->debug) { \
			PR_INFO_FILE(f, fmt, ##__VA_ARGS__); \
		} \
	} while(false); \

#endif /* _LINUX_REALPATH_H */
