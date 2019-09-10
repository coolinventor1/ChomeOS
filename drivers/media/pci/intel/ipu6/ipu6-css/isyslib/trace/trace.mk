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
# MODULE Trace

# Dependencies
IA_CSS_TRACE_SUPPORT = $${MODULES_DIR}/support

# API
IA_CSS_TRACE = $${MODULES_DIR}/trace


ifdef XTENSA

include $(MODULES_DIR)/devices/interface/$(IPU_SYSVER)/xtensa_version.mk
ifndef XTENSA_POC
USE_XTENSA_TRACE ?= 0
endif
endif

IA_CSS_TRACE_INTERFACE = $(IA_CSS_TRACE)/interface

ifeq ($(USE_XTENSA_TRACE), 1)
###########XTENSA###################################

#FW
IA_CSS_TRACE_FW_CPPFLAGS += -DXTENSA_TRACE_FW=1
IA_CSS_TRACE_FW_CPPFLAGS += -DXTENSA_PRINT_USE_SIMCALL=1
IA_CSS_TRACE_FW_CPPFLAGS += -I$(MODULES_DIR)/xtensa/support
IA_CSS_TRACE_FW_CPPFLAGS += -I$(MODULES_DIR)/xtensa/interface

#HOST
ifneq ($(XTENSA_FW), 1)
IA_CSS_TRACE_HOST_CPPFLAGS += -DXTENSA_TRACE_HOST=1
IA_CSS_TRACE_HOST_CPPFLAGS += -DXTENSA_PRINT_USE_PRINTF=1
IA_CSS_TRACE_HOST_CPPFLAGS += -I$(MODULES_DIR)/xtensa/support
IA_CSS_TRACE_HOST_CPPFLAGS += -I$(MODULES_DIR)/xtensa/interface
endif

else

###########HIVE##################################
IA_CSS_TRACE_HOST_CPPFLAGS += -I$(IA_CSS_TRACE)/trace_modules
IA_CSS_TRACE_FW_CPPFLAGS += -I$(IA_CSS_TRACE)/trace_modules
endif

# Host CPP Flags
IA_CSS_TRACE_HOST_CPPFLAGS += -I$(IA_CSS_TRACE_SUPPORT)
IA_CSS_TRACE_HOST_CPPFLAGS += -I$(IA_CSS_TRACE_INTERFACE)

# Firmware CPP Flags
IA_CSS_TRACE_FW_CPPFLAGS += -I$(IA_CSS_TRACE_SUPPORT)
IA_CSS_TRACE_FW_CPPFLAGS += -I$(IA_CSS_TRACE_INTERFACE)

TRACE_FW_CFLAGS = $(IA_CSS_TRACE_FW_CPPFLAGS)
TRACE_HOST_CFLAGS = $(IA_CSS_TRACE_HOST_CPPFLAGS)
