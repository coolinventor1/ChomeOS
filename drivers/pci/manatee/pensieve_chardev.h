/*
   pensieve_chardev.h
	- Creates and implements the character device and ioctl API for
          user space to send memory to the host.

   Copyright 2021  Abhishek Bhardwaj <abhishekbh@chromium.org>

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef PENSIEVE_CHARDEV_H_
#define PENSIEVE_CHARDEV_H_

#include <linux/fs.h>

int pensieve_open(struct inode *inode, struct file *file);
int pensieve_release(struct inode *inode, struct file *file);
long pensieve_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
ssize_t pensieve_read(struct file *file, char __user *buf, size_t count,
		      loff_t *offset);
ssize_t pensieve_write(struct file *file, const char __user *buf, size_t count,
		       loff_t *offset);
int pensieve_uevent(struct device *dev, struct kobj_uevent_env *env);
char *pensieve_class_devnode(struct device *dev, umode_t *mode);

#endif
