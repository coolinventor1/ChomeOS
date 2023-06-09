# SPDX-License-Identifier: GPL-2.0

ifneq ($(filter y m,$(CONFIG_INTERCONNECT_MTK_EXTENSION)),)
ifeq ($(DEVICE_MODULES_PATH), )
ccflags-y += -I$(srctree)/drivers/misc/mediatek/mtk-interconnect/
else
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mtk-interconnect/
endif
endif

ifneq ($(DEVICE_MODULES_PATH), )
ccflags-y += -I$(DEVICE_MODULES_PATH)/include/uapi
endif

mtk_aie-y += mtk_aie_53.o
mtk_aie-y += mtk_aie_drv.o

obj-$(CONFIG_VIDEO_MTK_AIE) += mtk_aie.o
