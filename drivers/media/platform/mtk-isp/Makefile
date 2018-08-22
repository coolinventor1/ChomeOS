#
# Copyright (C) 2018 MediaTek Inc.
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#


# Mediatek ISP V4L2 common framework
mtk_isp_common = common

# To Provides alloc context managing memory shared
# between CPU and ISP coprocessor
mtk_isp_smem-objs := $(mtk_isp_common)/mtk_isp-smem-drv.o
obj-$(CONFIG_VIDEO_MEDIATEK_ISP_COMMON) += mtk_isp_smem.o

# Common utilits to provide frame-based streaming model
# with v4l2 user interfaces
mtk_isp_sys-objs := \
mtk_isp-sys-drv.o \
$(mtk_isp_common)/mtk_isp-dev.o \
$(mtk_isp_common)/mtk_isp-v4l2.o \
$(mtk_isp_common)/mtk_isp-dev-ctx-core.o

ccflags-y += -I$(srctree)/drivers/media/platform/mtk-isp/common/

obj-y += isp_50/

ifeq ($(CONFIG_VIDEO_MEDIATEK_ISP_DIP_SUPPORT),y)
mtk_isp_sys-objs += $(mtk_isp_common)/mtk_isp-dev-ctx-dip.o
ccflags-y += -I$(srctree)/drivers/media/platform/mtk-mdp3/
ccflags-y += -I$(srctree)/drivers/media/platform/mtk-isp/isp_50/dip/
endif

ifeq ($(CONFIG_MEDIATEK_ISP_PASS1_SUPPORT),y)
mtk_isp_sys-objs += $(mtk_isp_common)/mtk_isp-dev-ctx-p1.o
endif

obj-$(CONFIG_VIDEO_MEDIATEK_ISP_COMMON) += mtk_isp_sys.o
