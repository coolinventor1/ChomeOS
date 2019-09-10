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
#

ifeq ($(IPU_SYSVER), glvA0)
NCI_WPT_VERSION=dpi
else
NCI_WPT_VERSION=dai
endif

NCI_WPT_FW_CPPFLAGS = -D__INLINE_NCI_WPT__

NCI_WPT_CPPFLAGS += -I${MODULES_DIR}/nci_wpt/interface
NCI_WPT_CPPFLAGS += -I${MODULES_DIR}/nci_wpt/src
NCI_WPT_CPPFLAGS += -I${MODULES_DIR}/nci_wpt/src/$(NCI_WPT_VERSION)

NCI_WPT_FILES += ${MODULES_DIR}/nci_wpt/src/nci_wpt.c
