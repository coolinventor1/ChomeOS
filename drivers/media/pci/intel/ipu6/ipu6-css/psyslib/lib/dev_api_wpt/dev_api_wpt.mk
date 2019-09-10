#
# # #
# Support for Intel Camera Imaging ISP subsystem.
# Copyright (c) 2010 - 2018, Intel Corporation.
#
# This program is free software; you can redistribute it and/or modify it
# under the terms and conditions of the GNU General Public License,
# version 2, as published by the Free Software Foundation.
#
# This program is distributed in the hope it will be useful, but WITHOUT
# ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
# FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
# more details
#

# MODULE is DEV API WPT

DEV_API_WPT_DIR=$(MODULES_DIR)/dev_api_wpt
DEV_API_WPT_INTERFACE = $(DEV_API_WPT_DIR)/interface
DEV_API_WPT_SOURCES=$(DEV_API_WPT_DIR)/src/$(DEV_API_WPT_VERSION)

DEV_API_WPT_FILES = $(DEV_API_WPT_SOURCES)/dev_api_wpt.c
DEV_API_WPT_CREATE_FILES = $(DEV_API_WPT_SOURCES)/dev_api_wpt_create.c
DEV_API_WPT_PRINT_FILES = $(DEV_API_WPT_SOURCES)/dev_api_wpt_print.c

DEV_API_WPT_CPPFLAGS += -I$(DEV_API_WPT_INTERFACE)
DEV_API_WPT_CPPFLAGS += -I$(DEV_API_WPT_INTERFACE)/$(DEV_API_WPT_VERSION)

