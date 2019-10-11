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

############################################################################
# This file is used to specify versions and properties of ISYS firmware
# components. Please note that these are subsystem specific. System specific
# properties should go to system_$IPU_SYSVER.mk. Also the device versions
# should be defined under "devices" or should be taken from the SDK.
############################################################################

############################################################################
# FIRMWARE RELATED VARIABLES
############################################################################

# It does not work in HSS due to unknown reasons.
ISYS_USE_ISA_DMA                 = 0
# Used in ISA module
ISYS_ISL_DPC_DPC_V2              = 0

# Use DMA for FW load
FW_LOAD_DMA = 1

# Support dual command context for VTIO - concurrent secure and non-secure streams
ISYS_HAS_DUAL_CMD_CTX_SUPPORT	= 0

# Specification for Isys server's fixed globals' locations
REGMEM_OFFSET				= 0	# Starting from 0
REGMEM_SECURE_OFFSET			= 4096
REGMEM_SIZE				= 66
REGMEM_WORD_BYTES			= 4
FW_LOAD_NO_OF_REQUEST_OFFSET		= 264	# Taken from REGMEM_OFFSET + REGMEM_SIZE*REGMEM_WORD_BYTES
FW_LOAD_NO_OF_REQUEST_SIZE_BYTES	= 4
OTF_SUPPORT_OFFSET			= 268	# Taken from FW_LOAD_NO_OF_REQUEST_OFFSET + FW_LOAD_NO_OF_REQUEST_SIZE_BYTES
# The size is determined by sizeof(otf_communication_t)*2.
OTF_SUPPORT_SIZE_BYTES			= 48
ERR_HANDLING_SUPPORT_OFFSET		= 316	# Taken from OTF_SUPPORT_OFFSET + OTF_SUPPORT_SIZE_BYTES
# The size is determined by sizeof(err_handling_communication_t)*3.
# We need structs as the number of parallel proc_grp_ctxs available in PSYS, meaning size of disp_local_ctx[]: 3
ERR_HANDLING_SUPPORT_SIZE_BYTES		= 36

HAS_STR2MMIO_DATA_DUPLICATION_SUPPORT	= 1

HAS_SOCPF_YUV422_MODE_SUPPORT		= 1

# Syscom FW context sizing
MAX_INPUT_QUEUES			= 28
MAX_OUTPUT_QUEUES			= 4

HAS_SPC					= 1

# Workarounds:

# Larger than specified frames that complete mid-line
WA_HSD1209062354		 = 0

############################################################################
# TESTING RELATED VARIABLES
############################################################################

ISYS_TPG_GENERATES_SOF_EOF	= 1

# TODO: This define should be entirely removed once it is also set to 0 for glvA0
# Used in mipi_capture
ISYS_DISABLE_VERIFY_RECEIVED_SOF_EOF     = 0
HOST_ACCESS_TO_MIPI_PIXEL_BUFFER         = 0

ISYS_ACCESS_BLOCKER_VERSION      = v3
ISYS_ERR_HANDLING_VERSION        = v1

AB_CONFIG_ARRAY_SIZE = 25

CELL_PROGRAM_CREATE_ENABLED = 1
HAS_EQC = 1
HAS_IBUF = 1
HAS_ISYS_TRAFFIC_CTRL = 1
HAS_DMA = 1
HAS_S2M = 1
HAS_ISL_DEVICES = 1
HAS_MIPIBE = 1
HAS_SOCPF = 1
HAS_CIO2STREAM = 1
HAS_SIG2CIO = 1
HAS_PMA_IF = 1
HAS_OTF = 1
HAS_MIPIGEN = 1
HAS_CSI_RX = 1
HAS_CSI2PORT_CLOCK = 1
HAS_PPI2CSI = 1
