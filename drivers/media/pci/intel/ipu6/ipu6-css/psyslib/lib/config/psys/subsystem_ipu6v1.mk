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
# This file is used to specify versions and properties of PSYS firmware
# components. Please note that these are subsystem specific. System specific
# properties should go to system_$IPU_SYSVER.mk. Also the device versions
# should be defined under "devices" or should be taken from the SDK.
############################################################################

# TODO  use version naming scheme "v#" to decouple
# IPU_SYSVER from version.
PSYS_SERVER_MANIFEST_VERSION     = ipu6v1
PSYS_RESOURCE_MODEL_VERSION      = ipu6v1

# Use the DMA for terminal loading in Psys server
PSYS_SERVER_ENABLE_TERMINAL_LOAD_DMA = 1

# Define if psys server should use FW_LOAD component or not
# for remote object access
PSYS_SERVER_USE_FW_LOAD_FOR_REMOTE_OBJECTS_ACCESS = 0

# Enable tproxy offload, use tproxy_server for DNA/manual transfers of psys_server, disabled in CRUN models
PSYS_SERVER_USE_TPROXY_OFFLOAD = 1
# Activate loading params and storing stats DDR<->REGs with DMA, it does not work in HSS due to unknown reasons.
PSYS_USE_ISA_DMA                 = 1

# Used in ISA module
PSYS_ISL_DPC_DPC_V2              = 0

#use auto generated DFM map file
USE_PSYS_SERVER_PREPARE_DFM_MAP_FILE = 1

#use optimize process search
USE_ACK_TOKEN_FOR_SAVE_PROC_AND_PG_IDX = 1

#enable clock gating at psys server
ENABLE_CLOCK_GATING_AT_PSYS_SERVER = 1

# define for VCA_VCR2_FF
HAS_VCA_VCR2_FF	= 1

HAS_PROG_CTRL_INIT_DMA_WORKAROUND	= 0

HAS_LB_VMEM						= 1
HAS_ISL_VMEM						= 1
HAS_TRANSFER_VMEM					= 1
HAS_TRANSFER_VMEM1					= 1
# use DMA NCI for OFS Service to reduce load in tproxy
DMA_NCI_IN_OFS_SERVICE = 1

HAS_SPC				= 1
HAS_SPP0			= 1
HAS_SPP1			= 0
HAS_ISP0			= 0

NUM_OF_VP_CELLS			= 0

# Support dual command context for VTIO - concurrent secure and non-secure streams
PSYS_HAS_DUAL_CMD_CTX_SUPPORT	= 0

# Specification for Psys server's fixed globals' locations
# Note: Take care all section offsets are stacked behind each other
# REGMEM
REGMEM_OFFSET				= 0	# Starting from 0
REGMEM_SECURE_OFFSET			= 4096
REGMEM_SIZE				= 85
REGMEM_WORD_BYTES			= 4
REGMEM_SIZE_BYTES			= 340

# FW_LOAD
FW_LOAD_NO_OF_REQUEST_OFFSET		= 340	# Taken from REGMEM_OFFSET + REGMEM_SIZE_BYTES
FW_LOAD_NO_OF_REQUEST_SIZE_BYTES	= 4

# GPC_ISP
GPC_ISP_PERF_DATA_OFFSET		= 344	# Taken from FW_LOAD_NO_OF_REQUEST_OFFSET + FW_LOAD_NO_OF_REQUEST_SIZE_BYTES
GPC_ISP_PERF_DATA_SIZE_BYTES		= 152	# Needs to be incremented by 4 for each newly added component

# OTF_PRODUCER
OTF_PRODUCER_INFO_OFFSET		= 496	# Taken from GPC_ISP_PERF_DATA_OFFSET + GPC_ISP_PERF_DATA_SIZE_BYTES
OTF_PRODUCER_INFO_SIZE_BYTES		= 8	# sizeof(otf_producer_info_t) * 2

# DMEM OPTIMIZATION SPECIFIC FOR IPU6V1 - check "#H1407133905"for more details
# NOTE - FW SYS QUEUES are hardcoded to be stored in SPC DMEM from decimal 496

SYS_QUEUES_AT_FIXED_OFFSET		= 1
SYS_QUEUES_OFFSET			= 504	# Taken from OTF_PRODUCER_INFO_OFFSET + OTF_PRODUCER_INFO_SIZE_BYTES

# DISPATCHER should always start at REGMEM_SECURE_OFFSET + REGMEM_SIZE_BYTES as VTIO flow will be always ON in production
DISPATCHER_SCRATCH_SPACE_OFFSET		= 4436	# Taken from REGMEM_SECURE_OFFSET + REGMEM_SIZE_BYTES

# End of specification for Psys server's fixed globals' locations

PSYS_ACCESS_BLOCKERS_VERSION      = v2

# Syscom FW context sizing
MAX_INPUT_QUEUES			= 38
MAX_OUTPUT_QUEUES			= 14

# Specify PSYS server context spaces for caching context from DDR
ifeq ($(XTENSA), 1)

PSYS_SERVER_NOF_CACHES				= 1
PSYS_SERVER_MAX_NUM_EXEC_PROC_GRP		= 1
PSYS_SERVER_MAX_PROCESS_PIPELINING_DEPTH	= 1
PSYS_SERVER_MAX_NUMBER_OF_TERMINAL_SECTIONS	= 180
PSYS_SERVER_MAX_PROC_GRP_SIZE			= 5296
PSYS_SERVER_MAX_MANIFEST_SIZE			= 7208
PSYS_SERVER_MAX_CLIENT_PKG_SIZE			= 4596
# Disable tproxy offload in Xtensa model
PSYS_SERVER_USE_TPROXY_OFFLOAD = 0

else #non xtensa

PSYS_SERVER_NOF_CACHES				= 2
PSYS_SERVER_MAX_NUM_EXEC_PROC_GRP		= 3
PSYS_SERVER_MAX_PROCESS_PIPELINING_DEPTH	= 1
PSYS_SERVER_MAX_NUMBER_OF_TERMINAL_SECTIONS	= 180
PSYS_SERVER_MAX_PROC_GRP_SIZE			= 8900
PSYS_SERVER_MAX_MANIFEST_SIZE			= 7636
PSYS_SERVER_MAX_CLIENT_PKG_SIZE			= 4660

endif

PSYS_SERVER_MAX_NUM_PROC_GRP			= $(PSYS_SERVER_NOF_CACHES)
PSYS_SERVER_MAX_NUM_EXEC_PROCESS_PER_PROC_GRP	= 32
PSYS_SERVER_MAX_BUFFER_SET_SIZE			= 188
PSYS_SERVER_MAX_PARAM_BUFFER_SET_SIZE	= $(PSYS_SERVER_MAX_BUFFER_SET_SIZE)
PSYS_SERVER_MAX_NUMBER_OF_TERMINAL_STORE_SECTIONS = 4

# The caching scheme for this subsystem has yet to be optimized. What is currently known is that since the dual output
# for Still-During-Video is done in the Input System, only one cache will be required for the largest-size structures.
PSYS_SERVER_CACHE_0_PROC_GRP_SIZE		= $(PSYS_SERVER_MAX_PROC_GRP_SIZE)
PSYS_SERVER_CACHE_0_MANIFEST_SIZE		= $(PSYS_SERVER_MAX_MANIFEST_SIZE)
PSYS_SERVER_CACHE_0_CLIENT_PKG_SIZE		= $(PSYS_SERVER_MAX_CLIENT_PKG_SIZE)
PSYS_SERVER_CACHE_0_BUFFER_SET_SIZE		= $(PSYS_SERVER_MAX_BUFFER_SET_SIZE)
PSYS_SERVER_CACHE_0_PARAM_BUFFER_SET_SIZE	= $(PSYS_SERVER_MAX_PARAM_BUFFER_SET_SIZE)
PSYS_SERVER_CACHE_0_NUMBER_OF_TERMINAL_SECTIONS	= $(PSYS_SERVER_MAX_NUMBER_OF_TERMINAL_SECTIONS)
PSYS_SERVER_CACHE_0_NUMBER_OF_TERMINAL_STORE_SECTIONS = $(PSYS_SERVER_MAX_NUMBER_OF_TERMINAL_STORE_SECTIONS)
PSYS_SERVER_CACHE_0_TPROXY_OPERATION_NUMBER_OF_LOAD_OPERATION_ENTRIES = 700
PSYS_SERVER_CACHE_0_TPROXY_OPERATION_NUMBER_OF_STORE_OPERATION_ENTRIES = 10

PSYS_SERVER_CACHE_1_PROC_GRP_SIZE		= 3792
PSYS_SERVER_CACHE_1_MANIFEST_SIZE		= 2300
PSYS_SERVER_CACHE_1_CLIENT_PKG_SIZE		= 768
PSYS_SERVER_CACHE_1_BUFFER_SET_SIZE		= 64
PSYS_SERVER_CACHE_1_NUMBER_OF_TERMINAL_SECTIONS	= $(PSYS_SERVER_MAX_NUMBER_OF_TERMINAL_SECTIONS)
PSYS_SERVER_CACHE_1_NUMBER_OF_TERMINAL_STORE_SECTIONS = $(PSYS_SERVER_MAX_NUMBER_OF_TERMINAL_STORE_SECTIONS)
PSYS_SERVER_CACHE_1_TPROXY_OPERATION_NUMBER_OF_LOAD_OPERATION_ENTRIES = 450
PSYS_SERVER_CACHE_1_TPROXY_OPERATION_NUMBER_OF_STORE_OPERATION_ENTRIES = 10

#############################################################################

ifneq ($(PSYS_SERVER_CACHE_0_NUMBER_OF_TERMINAL_SECTIONS), $(PSYS_SERVER_CACHE_1_NUMBER_OF_TERMINAL_SECTIONS))
$(error All store terminals(terminals for cache out) must be equal)
endif

ifneq ($(PSYS_SERVER_CACHE_0_NUMBER_OF_TERMINAL_STORE_SECTIONS), $(PSYS_SERVER_CACHE_1_NUMBER_OF_TERMINAL_STORE_SECTIONS))
$(error All store terminals(terminals for cache out) must be equal)
endif

ifneq ($(PSYS_SERVER_NOF_CACHES), 1)
ifneq ($(PSYS_SERVER_NOF_CACHES), 2)
$(error Number of caches has changed. Need to change the check of cache sizes in this makefile accordingly)
endif
endif

ifeq ($(PSYS_SERVER_CACHE_0_PROC_GRP_SIZE), $(PSYS_SERVER_CACHE_1_PROC_GRP_SIZE))
$(error Caches are the same size. This might result in a deadlock as all PGs will only use one of the caches. Need to change the fix done for HSD 1504620565)
endif

#DEC400 unsupported shadow registers in IPU5.5
DEC400_PSYS_UNSUPPORTED_SHADOW_REGS		= 0

AB_CONFIG_ARRAY_SIZE = 25

HAS_OTF = 1

PSYS_SERVER_MIN_FREE_DMEM = 28400

# Workarounds
# power manager: force the override of the psys power subdomain mask
WA_HSD2207440524	=1

# When secure mode is enabled, the SPPx will execute the program (ie: tproxy)
# from IMR and not DDR. Configure the icache master (proxy) info bits to skip
# MMU and IOMMU translation.
SECURE_MODE_ICACHE_MASTER_PROXY_INFO_BITS_DEST_IMR = 1

