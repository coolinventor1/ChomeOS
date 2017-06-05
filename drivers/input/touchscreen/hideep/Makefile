#
# Makefile for the HiDeep touchscreen drivers.
#

# Each configuration option enables a list of files.

obj-$(CONFIG_TOUCHSCREEN_HIDEEP) += hideep_ts.o

hideep_ts-objs := hideep_core.o hideep_sysfs.o hideep_isp.o hideep_dbg.o hideep_isp_i2c.o
ifdef CONFIG_HIDEEP_AULU_Z
hideep_ts-objs += hideep_iio.o
endif

