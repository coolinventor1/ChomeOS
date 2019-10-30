##
# # #
# Support for Intel Camera Imaging ISP subsystem.
# Copyright (c) 2010 - 2016, Intel Corporation.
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
##

ifndef BUTTRESS_VERSION
foo = $(error buttress.mk: BUTTRESS_VERSION is not set)
endif

BUTTRESS_DIR=$(MODULES_DIR)/buttress
BUTTRESS_INTERFACE=$(BUTTRESS_DIR)/interface
BUTTRESS_SOURCES=$(BUTTRESS_DIR)/src

BUTTRESS_HOST_FILES =
BUTTRESS_FW_FILES =

BUTTRESS_HOST_CPPFLAGS = \
-I$(BUTTRESS_INTERFACE) \
-I$(BUTTRESS_SOURCES) \
-I$(BUTTRESS_SOURCES)/$(BUTTRESS_VERSION)

BUTTRESS_FW_CPPFLAGS = \
-I$(BUTTRESS_INTERFACE) \
-I$(BUTTRESS_SOURCES)	\
-I$(BUTTRESS_SOURCES)/$(BUTTRESS_VERSION)
