# SPDX-License-Identifier: GPL-2.0
# Copyright (c) 2017 - 2018, Intel Corporation.

ifneq ($(EXTERNAL_BUILD), 1)
srcpath := $(srctree)
endif

ccflags-y += -DHAS_DUAL_CMD_CTX_SUPPORT=0 -DIPU_TPG_FRAME_SYNC -DIPU_PSYS_GPC \
		-DIPU_ISYS_GPC
ccflags-y += -DIPU_META_DATA_SUPPORT -DI2C_DYNAMIC



intel-ipu6-objs				+= ../ipu.o \
					   ../ipu-bus.o \
					   ../ipu-dma.o \
					   ../ipu-buttress.o \
					   ../ipu-trace.o \
					   ../ipu-cpd.o \
					   ipu6.o \
					   ../ipu-fw-com.o

obj-$(CONFIG_VIDEO_INTEL_IPU)		+= intel-ipu6.o

intel-ipu6-mmu-objs			+= ../ipu-mmu.o
obj-$(CONFIG_VIDEO_INTEL_IPU)		+= intel-ipu6-mmu.o

intel-ipu6-isys-objs			+= ../ipu-isys.o \
					   ../ipu-isys-csi2.o \
					   ipu6-isys.o \
					   ipu6-isys-phy.o \
					   ipu6-isys-csi2.o \
					   ipu6-isys-gpc.o \
					   ../ipu-isys-csi2-be-soc.o \
					   ../ipu-isys-csi2-be.o \
					   ../ipu-fw-isys.o \
					   ../ipu-isys-video.o \
					   ../ipu-isys-queue.o \
					   ../ipu-isys-subdev.o \
					   ../ipu-isys-tpg.o

obj-$(CONFIG_VIDEO_INTEL_IPU)		+= intel-ipu6-isys.o

intel-ipu6-psys-objs			+= ../ipu-psys.o \
					   ipu6-psys.o \
					   ipu6-resources.o \
					   ipu6-psys-gpc.o \
					   ipu6-l-scheduler.o \
					   ipu6-ppg.o

ifndef CONFIG_VIDEO_INTEL_IPU_FW_LIB
intel-ipu6-psys-objs			+= ipu6-fw-resources.o \
					   ../ipu-fw-psys.o
endif

ifeq ($(CONFIG_COMPAT),y)
intel-ipu6-psys-objs			+= ../ipu-psys-compat32.o
endif

obj-$(CONFIG_VIDEO_INTEL_IPU)		+= intel-ipu6-psys.o

ifdef CONFIG_VIDEO_INTEL_IPU_FW_LIB
include $(srcpath)/$(src)/ipu6-css/Makefile.isyslib
include $(srcpath)/$(src)/ipu6-css/Makefile.psyslib
endif

ccflags-y += -I$(srcpath)/$(src)/../../../../../include/
ccflags-y += -I$(srcpath)/$(src)/../
ccflags-y += -I$(srcpath)/$(src)/
ccflags-y += -I$(srcpath)/$(src)/ipu6-css/psyslib/lib/PO_program_group/

