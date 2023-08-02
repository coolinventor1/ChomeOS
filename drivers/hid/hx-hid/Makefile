# SPDX-License-Identifier: GPL-2.0-only
#
# Makefile for the SPI input drivers
#

obj-$(CONFIG_HX_HID) += hx_spi_hid.o

hx_spi_hid-objs := \
			hx_plat.o \
			hx_ic_core.o \
			hx_core.o \
			hx_hid.o

hx_spi_hid-objs += hx_of.o

hx_spi_hid-objs += hx_acpi.o

obj-$(CONFIG_HX_HID_IC_83102J)   += hx_ic_83102j.o
