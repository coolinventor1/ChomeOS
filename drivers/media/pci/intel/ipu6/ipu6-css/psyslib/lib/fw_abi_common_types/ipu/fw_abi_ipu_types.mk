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

# MODULE is FW ABI IPU INTERFACE


FW_ABI_INTERFACE_DIRS = -I$${MODULES_DIR}/fw_abi_common_types
FW_ABI_INTERFACE_DIRS += -I$${MODULES_DIR}/fw_abi_common_types/ipu
FW_ABI_INTERFACE_DIRS += -I$${MODULES_DIR}/fw_abi_common_types/ipu/$(FW_ABI_IPU_TYPES_VERSION)
FW_ABI_INTERFACE_DIRS += -I$${MODULES_DIR}/vied_parameters/interface
FW_ABI_INTERFACE_DIRS += -I$${MODULES_DIR}/fw_abi_common_types/cpu

FW_ABI_INTERFACE_SOURCE_FILES = ${MODULES_DIR}/fw_abi_common_types/ipu/ipu_sequencer_info_descriptor.c

FW_ABI_IPU_INTERFACE_CPPFLAGS = $(FW_ABI_INTERFACE_DIRS)
