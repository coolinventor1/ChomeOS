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

DLI_SYSTEM     = ipu6_system

USE_DEVPROXY   = 0
USE_TPROXY     = 0

# Select EQC2EQ version
# Version 1: uniform address space, equal EQ addresses regardless of EQC device
# Version 2: multiple addresses per EQ, depending on location of EQC device
EQC2EQ_VERSION                   = v1

USE_GPREG_DAI  = 1

#Enable DEC400
HAS_DEC400                              = 1
USE_DEC400                              = 1

# Version of DEC400 NCI
NCI_DEC400_VERSION                 = v2

# Version of VSI DEC400 utilities (VSI and proprietary together) that we use for validation
VSI_DEC400_UTIL_VERSION                 = v2

# Compression Toolkit used in HostApp
COMPRESSION_TOOLKIT_VERSION	= v2

# Use the compression toolkit compare mask file to filter
# which bytes should be compared and which skipped.
# See HSD #H1406941203
USE_DEC400_COMPRESSION_MASK_COMPARE = 1

# Select DMA instance for fw_load
FW_LOAD_DMA_INSTANCE		= NCI_DMA_EXT0

MANIFEST_TOOL_VERSION                   = v3
PSYS_SERVER_VERSION                     = v5
PSYS_SERVER_EQ_CONFIGURATION_VERSION = v1
PSYS_DISPATCHER_VERSION                 = v1


ISYS_INIT_DEVICE						= v1
PSYS_CON_MGR_TOOL_VERSION               = v2
PSYS_PROC_CTRL_VERSION                  = v2
PSYS_PROC_CTRL_DFM_VERSION              = v1_dfm
PSYS_SERVER_LOADER_VERSION              = v2
PSYS_SERVER_TERMINAL_LOADER_VERSION     = v1_terminal_loader
PSYS_SERVER_DMA_VERSION     			= v1_dma
PSYS_SERVER_INIT_VERSION     			= v1_init
PSYS_DISPATCHER_DMA_VERSION             = v1_dma
PSYS_DISPATCHER_OTF_VERSION             = v1_otf
IPU_RESOURCES_VERSION                   = v4
DEVICE_ACCESS_VERSION                   = v3
PROCESS_MANAGER_VERSION                 = v1
HAS_DFM                                 = 1
HAS_CIO2STR                             = 1

PSYS_PRIVATE_PG_VERSION                 = v1


HAS_HW_CBM             = 0
HAS_SIS                = 0
HAS_IDS                = 0
HAS_PAF                = 0
HAS_HIVE_DMA		= 1

HAS_ACC_CLUSTER_GBL_PAL                 = 1
HAS_ACC_CLUSTER_SAM_PAL                 = 1

HAS_REG_DUMP = 1
HAS_TUNIT = 1

#for RBM
HAS_GPREG = 1

HAS_BUTTRESS_FW_BOOT_PARAM_SUPPORT = 1

ifeq ($(XTENSA), 1)
# Disable FW DMA loading the fw into xtensa controller
# In IPU6, xtensa poc, dma is not used for the FW load
# because of the complexity to configure the dma
# Region origin from the xtensa
# (Checking HW is not one of the goals of the POC)
#
# TODO: In ipu7, it may be done by the xtensa dma
PSYS_SERVER_ENABLE_FW_LOAD_DMA          = 0
CELL_PROGRAM_CREATE_VERSION = v1_xtensa
else
# Enable FW_DMA for loading firmware
PSYS_SERVER_ENABLE_FW_LOAD_DMA          = 1
CELL_PROGRAM_CREATE_VERSION = v1
endif

RESOURCE_MANAGER_VERSION                = v4

DFM_NCI_VERSION      = v2
DFM_DEV_API_VERSION  = v2

USE_DFM_DAI = 1

LOGICAL_FW_INPUT_SYSTEM           = ipu_system
LOGICAL_FW_PROCESSING_SYSTEM      = ipu_system
LOGICAL_FW_IPU_SYSTEM             = ipu_system
LOGICAL_FW_ISP_SYSTEM             = idsp_system
SP_CONTROL_CELL                   = sp_control
SP_CONTROL_PS_CELL                = sp_control_ps
SP_PROXY_CELL                     = sp_proxy
ISP_CELL                          = idsp
# The non-capital define isp2601 is used in the sdk, in order to distinguish
# between different isp versions the ISP_CELL_IDENTIFIER define is added.
ISP_CELL_IDENTIFIER               = IDSP

PARAMBINTOOL_ISA_INIT_VERSION	= ipu6v1

PSYS_SERVER_ENABLE_TPROXY   = 1
PSYS_SERVER_ENABLE_DEVPROXY = 0


# Select Simulator Measurements version
MEASUREMENTS_DDR_VERSION                = v2
MEASUREMENTS_API_VERSION                = v1

# Select Tunit version for GPC defs
TUNIT_GPC_VERSION                = v2

# Enable LLVM/Volcano for SP server builds.
#TODO: Fix
VOLCANO_SP_IPU5                         = 1

# Enable LLVM/Volcano for IDSP builds
idsp_VOLCANO                            = 1
idsp_SCHEDULER                          = llvm
ENABLE_NO_ALIAS_FOR_LLVM                = 1

# The VPs have event queue space checkers in HW
HAS_EQC_IN_VP                           = 1

# The ISL-IS has two data paths - one for handling the main camera which may go
# directly to PS (the nonsoc path).
# The other path can handle up to 8 streams for SoC sensors and additional raw
# sensors (the soc path),
# In IPU6 the nonsoc path has str2mmio devices instead of s2v devices
HAS_S2M_IN_ISYS_ISL_NONSOC_PATH		= 1
HAS_S2V_IN_ISYS_ISL_NONSOC_PATH		= 0
# ISL-IS non-SoC path doesn't have ISA in IPU6-A0
HAS_PAF_IN_ISYS_ISL			= 0
HAS_DPC_PEXT_IN_ISYS_ISL		= 0
HAS_PMA_IF                              = 1

HAS_ISL_PIFCONV				= 1
HAS_OFS_OUT_CONVERTER			= 1

HAS_MIPIBE_IN_PSYS_ISL			= 0

OFS_OUTPUT_TO_TRANSFER_VMEM		= 1
MEM_RESOURCE_VALIDATION_ERROR		= 1
PROGDESC_ACC_SYMBOLS_VERSION		= v3
DEVPROXY_INTERFACE_VERSION		= v2
FW_ABI_IPU_TYPES_VERSION		= v2

# Select DMA instance for fw_load
FW_LOAD_DMA_INSTANCE		= NCI_DMA_EXT0

HAS_DMA_FW			= 0
HAS_DMA_FAST_1D_INT		= 1
# To enable TPROXY to poll DMEM for request bank status instead of DMA register
HAS_DMA_DMEM_POLLING		= 1

HAS_ACK_SUPPORT			= 1

MMU_INTERFACE_VERSION                   = v4
ISYSAPI_INTERFACE_VERSION		= v4
PSYS_HW_VERSION                         = IPU6_A0_HW


# The SPA device itself did not change for IPU6, only the (number of) instances.
# This requires a (partially) different implementation of the NCI
NCI_SPA_VERSION                         = v2

HAS_ACC_CLUSTER_PAF_PAL                 = 1
HAS_ACC_CLUSTER_PEXT_PAL                = 1
HAS_MMU		         = 1
HAS_ACB              = 1
HAS_V2S              = 1
HAS_S2V              = 1
HAS_MBR              = 1
HAS_GDC              = 1
HAS_STR2MMIO         = 1
HAS_PF               = 1
HAS_VP				 = 0
HAS_PMEM			 = 1
ACB_CONTROL_INIT_VER = v2
OFS_VERSION          = v2
NCI_OFS_VERSION      = $(OFS_VERSION)
ADI_OFS_VERSION      = $(OFS_VERSION)
NCI_MBR_VERSION      = v2
HAS_OFS_CONNECT_SECTION  = 1
RESOURCES_VERSION        = v2
HAS_TNR_CONNECT_SECTION  = 1

USE_DAI              = 1

BUTTRESS_VERSION = v2
HAS_POWER_GATED_DOMAINS = 1
POWER_MANAGER_VERSION = v2
###########################################################

IPU_UTILS_VERSION = v1
PSYS_UTILS_VERSION = v1
DEV_API_WPT_VERSION = v1
STREAM_CONTROLLER_VERSION = v1
STREAM_SRC_VERSION = v1
SOCPF_VERSION      = v2
MIPI_BE_VERSION    = v2
HAS_BB = 1
HAS_TRANSFER_VMEM1 = 1
HAS_DMA_INTERNAL = 1
HAS_WPT = 1
HAS_HOST_APP_RESOURCE_MGR_IPU = 1
HAS_HOST_APP_RESOURCE_MGR_ISYS = 1
HAS_HOST_APP_RESOURCE_MGR_PSYS = 1
HAS_DAI = 1
HAS_BUTTRESS = 1
SIM_ENGINE = hivesim
XTENSA_ASSERT_SUPPORTED = 0
HAS_PROGCTRLINIT_DFM_DMA_SECTIONS = 1
CPD_RELEASE_VERSION = v1

# Select CPD Sub-Partition Directory Header Version
# v1: CSE Layout 1.6
# v2: CSE Layout 1.7
CPD_SUB_PARTITION_DIR_HDR_VERSION = v2

PG_CONTROL_INIT_VERSION = v1
CELL_VERSION = v1
CELL_PROGRAM_LOAD_VERSION = v1
HAS_FW_OTF_SUPPORT = 1
HAS_IRQ = 1
STIMULI_EOL_MESSAGE_IN_NEW_LINE = 1
REGMEM_ACCESS_VERSION = v1
HAS_STREAM2GEN_LINK = 1
################## PLATFORM TEST VERSIONS ################
SYSCOM_TEST_VER = v1
REGMEM_TEST_VER = v1
PORT_TEST_VER = v1
BUFFER_TEST_VER = v1
SHARED_MEM_TEST_VER = v1
PKG_DIR_TEST_VER = v1
##########################################################
