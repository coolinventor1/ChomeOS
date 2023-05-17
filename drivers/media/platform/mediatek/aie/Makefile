# SPDX-License-Identifier: GPL-2.0

ccflags-y += -Wno-attribute-warning

ifneq ($(filter y m,$(CONFIG_INTERCONNECT_MTK_EXTENSION)),)
ifeq ($(DEVICE_MODULES_PATH), )
ccflags-y += -I$(srctree)/drivers/misc/mediatek/mtk-interconnect/
else
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mtk-interconnect/
endif
endif

mtk-aie-y += mtk_aie_53.o
mtk-aie-y += mtk_aie_drv.o

obj-$(CONFIG_VIDEO_MTK_AIE) += mtk-aie.o
